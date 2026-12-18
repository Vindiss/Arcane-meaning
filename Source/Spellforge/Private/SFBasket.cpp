#include "SFBasket.h"
#include "SFCharacter.h"
#include "SFBuildBase.h"
#include "SFItemBase.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"

namespace
{
	bool IsCargo(const AActor* Actor)
	{
		// Tout objet libre : ni construction, ni autre seau.
		return Actor && Actor->IsA<ASFItemBase>() && !Actor->IsA<ASFBuildBase>() && !Actor->IsA<ASFBasket>();
	}

	ASFCharacter* GetPlayer(const UObject* Context)
	{
		return Cast<ASFCharacter>(UGameplayStatics::GetPlayerPawn(Context, 0));
	}
}

ASFBasket::ASFBasket()
{
	// Une recharge nulle ne se terminerait jamais (voir ASFToolBase).
	Cooldown = 0.2f;
	Cooldown2 = 0.2f;
}

void ASFBasket::BeginPlay()
{
	Super::BeginPlay();
	// Le panier suit le joueur une fois celui-ci déplacé, sans retard d'une frame.
	if (ASFCharacter* Player = GetPlayer(this))
	{
		AddTickPrerequisiteActor(Player);
		AddTickPrerequisiteComponent(Player->GetCharacterMovement());
	}
	if (UStaticMeshComponent* Mesh = GetItemMeshComponent())
	{
		PreviousTransform = Mesh->GetComponentTransform();
		const int32 Slot = Mesh->GetMaterialIndex(TEXT("Marks"));
		if (Slot != INDEX_NONE)
		{
			Marks = Mesh->CreateDynamicMaterialInstance(Slot);
		}
		Light = NewObject<UPointLightComponent>(this);
		Light->SetupAttachment(Mesh);
		Light->SetRelativeLocation(FVector(0.f, 0.f, RimHeight * 0.7f));
		Light->SetLightColor(FLinearColor(0.45f, 0.1f, 1.f));
		Light->SetAttenuationRadius(220.f);
		Light->SetCastShadows(false);
		Light->SetIntensityUnits(ELightUnits::Candelas);
		Light->SetIntensity(0.f);
		Light->SetVisibility(false);
		Light->RegisterComponent();
	}
}

void ASFBasket::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ReleaseAll();
	Super::EndPlay(EndPlayReason);
}

void ASFBasket::SetActorHiddenInGame(bool bNewHidden)
{
	if (bNewHidden)
	{
		ReleaseAll();
	}
	Super::SetActorHiddenInGame(bNewHidden);
}

void ASFBasket::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	ASFCharacter* Player = GetPlayer(this);
	UStaticMeshComponent* Mesh = GetItemMeshComponent();
	if (!Mesh || IsHidden() || DeltaSeconds <= 0.f)
	{
		return;
	}
	UpdateCarry(DeltaSeconds, Player, Mesh);
	UpdateContents(DeltaSeconds, Player, Mesh);
	UpdateMagic(DeltaSeconds);
	PreviousTransform = Mesh->GetComponentTransform();
}

/** Porté, le panier reste à niveau devant le joueur au lieu de suivre la caméra. */
void ASFBasket::UpdateCarry(float DeltaSeconds, ASFCharacter* Player, UStaticMeshComponent* Mesh)
{
	const bool bHeld = Player && Player->IsEquipped() && Player->GrabbedActor == this;
	if (!bHeld)
	{
		if (bCarried)
		{
			bCarried = false;
			Mesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
			Mesh->SetCollisionResponseToChannel(ECC_Camera, ECR_Block);
			// Ajoutée : un lancer vient de donner son élan, à ne pas écraser.
			Mesh->SetPhysicsLinearVelocity(CarryVelocity, true);
			const FVector Launch = Mesh->GetPhysicsLinearVelocity();
			for (const FContent& Content : Contents)
			{
				if (UPrimitiveComponent* Body = Content.Body.Get())
				{
					Body->SetPhysicsLinearVelocity(Launch, true);
				}
			}
		}
		return;
	}

	FVector Eyes;
	FRotator View;
	Player->GetActorEyesViewPoint(Eyes, View);
	const bool bJustTaken = !bCarried;
	// Prise en main ou téléportation du joueur (portail) : le contenu doit suivre le panier.
	const bool bJump = bJustTaken || FVector::DistSquared(Eyes, LastEyes) > FMath::Square(150.f);
	LastEyes = Eyes;
	CarryYaw = bJump ? View.Yaw
		: FMath::RInterpTo(FRotator(0.f, CarryYaw, 0.f), FRotator(0.f, View.Yaw, 0.f), DeltaSeconds, TurnFollowSpeed).Yaw;
	const FRotator Facing(0.f, CarryYaw, 0.f);
	FVector Target = Eyes + Facing.RotateVector(CarryOffset);

	// Contre un mur, le panier se rapproche pour ne pas le traverser.
	const FVector From(Player->GetActorLocation().X, Player->GetActorLocation().Y, Target.Z + RimHeight * 0.5f);
	const FVector To(Target.X, Target.Y, From.Z);
	const float Reach = FVector::Dist(From, To);
	FHitResult Wall;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(SFBasketWall), false, this);
	Params.AddIgnoredActor(Player);
	if (Reach > 1.f && GetWorld()->LineTraceSingleByObjectType(Wall, From, To + (To - From) / Reach * InnerRadius,
		FCollisionObjectQueryParams(ECC_WorldStatic), Params))
	{
		const float Allowed = FMath::Clamp(Wall.Distance - InnerRadius - 8.f, 40.f, Reach);
		const FVector Pulled = From + (To - From) / Reach * Allowed;
		Target.X = Pulled.X;
		Target.Y = Pulled.Y;
	}

	if (bJustTaken)
	{
		bCarried = true;
		Mesh->SetSimulatePhysics(false);
		Mesh->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
		// Rendu dans le monde, pour que les minerais restent visuellement dedans.
		Mesh->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::None);
		Mesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		Mesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
		// Le regard passe à travers : sinon le panier masquerait les minerais visés.
		Mesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
		Mesh->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	}

	const FTransform Before = Mesh->GetComponentTransform();
	// Parois déplacées sans vitesse : le contenu est emmené à part, quelle que soit la fréquence d'images.
	Mesh->SetWorldLocationAndRotation(Target, Facing, false, nullptr, ETeleportType::TeleportPhysics);

	// Accélération ressentie par le contenu (aucune à la prise en main ni après une téléportation).
	const FVector Velocity = bJump ? FVector::ZeroVector
		: FMath::VInterpTo(CarryVelocity, (Target - Before.GetLocation()) / DeltaSeconds, DeltaSeconds, 15.f);
	const FVector Change = bJump ? FVector::ZeroVector : Velocity - CarryVelocity;
	CarryVelocity = Velocity;
	CarryContents(Before, Mesh->GetComponentTransform(), Change, bJustTaken);
}

/** Emmène le contenu avec le panier et lui applique les secousses. */
void ASFBasket::CarryContents(const FTransform& Before, const FTransform& After, const FVector& Change, bool bFromPose)
{
	const bool bStill = !bFromPose && After.Equals(Before, 0.01f) && Change.IsNearlyZero(1.f);
	if (bStill)
	{
		return;
	}
	const FQuat Turn = After.GetRotation() * Before.GetRotation().Inverse();
	for (const FContent& Content : Contents)
	{
		UPrimitiveComponent* Body = Content.Body.Get();
		if (!Body)
		{
			continue;
		}
		// À la prise en main, le panier a déjà bougé : on reprend la dernière place connue.
		const FTransform Local = bFromPose ? Content.LocalPose : Body->GetComponentTransform().GetRelativeTransform(Before);
		const FTransform Pose = Local * After;
		Body->SetWorldLocationAndRotation(Pose.GetLocation(), Pose.GetRotation(), false, nullptr,
			ETeleportType::TeleportPhysics);
		FVector Speed = bFromPose ? FVector::ZeroVector : Turn.RotateVector(Body->GetPhysicsLinearVelocity());
		// L'inertie pousse à l'opposé, et une forte secousse fait sauter.
		Speed -= Change * Inertia;
		Speed.Z += Change.Size() * JoltHop;
		Body->SetPhysicsLinearVelocity(Speed);
	}
}

void ASFBasket::UpdateContents(float DeltaSeconds, const ASFCharacter* Player, UStaticMeshComponent* Mesh)
{
	const FTransform Now = Mesh->GetComponentTransform();
	// Porté, le contenu est déjà dans le repère du panier ; sinon on amortit par rapport à son mouvement.
	const bool bMoved = !Now.Equals(PreviousTransform, 0.05f);

	for (FContent& Content : Contents)
	{
		Content.bSeen = false;
	}

	TArray<FOverlapResult> Overlaps;
	GetWorld()->OverlapMultiByObjectType(Overlaps, Now.TransformPosition(FVector(0.f, 0.f, RimHeight * 0.5f)),
		FQuat::Identity, FCollisionObjectQueryParams(ECC_PhysicsBody), FCollisionShape::MakeSphere(InnerRadius + 25.f),
		FCollisionQueryParams(SCENE_QUERY_STAT(SFBasketContents), false, this));
	for (const FOverlapResult& Overlap : Overlaps)
	{
		UStaticMeshComponent* Body = Cast<UStaticMeshComponent>(Overlap.GetComponent());
		ASFItemBase* Item = Body ? Cast<ASFItemBase>(Body->GetOwner()) : nullptr;
		if (!IsCargo(Item) || Body != Item->GetItemMeshComponent() || !Body->IsSimulatingPhysics()
			|| (Player && Player->GrabbedActor == Item))
		{
			continue;
		}
		const FVector Local = Now.InverseTransformPosition(Body->Bounds.Origin);
		FContent* Content = Contents.FindByPredicate([Body](const FContent& C) { return C.Body == Body; });
		// Marge pour ce qui est déjà dedans : grandir et rétrécir en boucle au bord secouerait l'objet.
		const float Margin = Content ? 8.f : 0.f;
		if (Local.Size2D() > InnerRadius + Margin || Local.Z < -Margin || Local.Z > RimHeight + 20.f + Margin)
		{
			continue;
		}
		if (!Content)
		{
			Content = &Contents.AddDefaulted_GetRef();
			Content->Body = Body;
			Content->AngularDamping = Body->GetAngularDamping();
			Body->SetAngularDamping(ContentAngularDamping);
			Body->SetUseCCD(true);
		}
		Content->bSeen = true;
		Content->LocalPose = Body->GetComponentTransform().GetRelativeTransform(Now);
		Body->SetCollisionResponseToChannel(ECC_Pawn, bCarried ? ECR_Ignore : ECR_Block);
		if (bMoved)
		{
			Body->WakeRigidBody();
		}
		if (!Body->RigidBodyIsAwake())
		{
			continue;
		}
		// Amortissement relatif : le minerai suit le panier sans rebondir autant, mais garde son inertie
		// lors d'un mouvement brusque.
		const FVector Position = Body->GetCenterOfMass();
		const FVector BasketVelocity = bCarried ? FVector::ZeroVector
			: ((Now.TransformPosition(PreviousTransform.InverseTransformPosition(Position))
			- Position) / DeltaSeconds).GetClampedToMaxSize(1500.f);
		const FVector Relative = Body->GetPhysicsLinearVelocity() - BasketVelocity;
		Body->SetPhysicsLinearVelocity(BasketVelocity + Relative * FMath::Exp(-ContentDamping * DeltaSeconds));
	}

	for (int32 Index = Contents.Num() - 1; Index >= 0; --Index)
	{
		if (!Contents[Index].bSeen)
		{
			ReleaseContent(Contents[Index]);
			Contents.RemoveAtSwap(Index);
		}
	}
}

void ASFBasket::ReleaseContent(FContent& Content) const
{
	if (UPrimitiveComponent* Body = Content.Body.Get())
	{
		Body->SetAngularDamping(Content.AngularDamping);
		Body->SetUseCCD(false);
		SetContentScale(Content, 1.f);
		// Un objet tenu par le joueur gère lui-même sa collision avec lui.
		const ASFCharacter* Player = GetPlayer(this);
		if (!Player || Player->GrabbedComponent != Body)
		{
			Body->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
		}
	}
}

void ASFBasket::ReleaseAll()
{
	for (FContent& Content : Contents)
	{
		ReleaseContent(Content);
	}
	Contents.Reset();
}

void ASFBasket::SecondaryUse()
{
	const ASFCharacter* Player = GetPlayer(this);
	ASFItemBase* Item = Player ? Cast<ASFItemBase>(Player->LookHit.GetActor()) : nullptr;
	UStaticMeshComponent* Mesh = GetItemMeshComponent();
	UStaticMeshComponent* Body = IsCargo(Item) ? Item->GetItemMeshComponent() : nullptr;
	if (!Mesh || !Body || Contents.ContainsByPredicate([Body](const FContent& C) { return C.Body == Body; }))
	{
		return;
	}
	const float Radius = Body->Bounds.BoxExtent.GetMax() * (bShrinking ? 1.f - ShrinkAmount : 1.f);
	if (Radius > InnerRadius)
	{
		UKismetSystemLibrary::PrintString(this, TEXT("Bucket: too big"));
		return;
	}

	// Premier emplacement libre au-dessus du seau, d'où l'objet tombe.
	const FTransform Basket = Mesh->GetComponentTransform();
	FCollisionQueryParams Params(SCENE_QUERY_STAT(SFBasketDrop), false, this);
	Params.AddIgnoredActor(Item);
	for (int32 Step = 0; Step < 3; ++Step)
	{
		const FVector Local(FMath::FRandRange(-10.f, 10.f), FMath::FRandRange(-10.f, 10.f),
			RimHeight + Radius * (0.5f + 1.5f * Step));
		const FVector Spot = Basket.TransformPosition(Local);
		if (GetWorld()->OverlapAnyTestByObjectType(Spot, FQuat::Identity, FCollisionObjectQueryParams(ECC_PhysicsBody),
			FCollisionShape::MakeSphere(Radius * 0.8f), Params))
		{
			continue;
		}
		Body->SetSimulatePhysics(true);
		Body->SetWorldLocation(Spot + (Body->GetComponentLocation() - Body->Bounds.Origin), false, nullptr,
			ETeleportType::TeleportPhysics);
		Body->SetPhysicsLinearVelocity(bCarried ? FVector::ZeroVector : CarryVelocity);
		Body->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
		Body->WakeRigidBody();
		return;
	}
	UKismetSystemLibrary::PrintString(this, TEXT("Bucket is full"));
}

void ASFBasket::PrimaryUse()
{
	bShrinking = !bShrinking;
}

/** Met un objet à un facteur de sa taille d'origine. */
void ASFBasket::SetContentScale(FContent& Content, float NewScale)
{
	UPrimitiveComponent* Body = Content.Body.Get();
	if (Body && !FMath::IsNearlyEqual(Content.Scale, NewScale))
	{
		// Par rapport : la taille propre de l'objet (pureté d'un lingot, etc.) est conservée.
		Body->SetWorldScale3D(Body->GetComponentScale() * (NewScale / Content.Scale));
		Content.Scale = NewScale;
		Body->WakeRigidBody();
	}
}

/** Anime la taille du contenu, les marques et la lueur. */
void ASFBasket::UpdateMagic(float DeltaSeconds)
{
	const float Target = bShrinking ? 1.f - ShrinkAmount : 1.f;
	for (FContent& Content : Contents)
	{
		SetContentScale(Content, FMath::FInterpConstantTo(Content.Scale, Target, DeltaSeconds, 1.2f));
	}
	const float NewGlow = FMath::FInterpConstantTo(Glow, bShrinking ? 1.f : 0.f, DeltaSeconds, 3.f);
	if (NewGlow != Glow)
	{
		Glow = NewGlow;
		if (Marks)
		{
			Marks->SetScalarParameterValue(TEXT("Glow"), Glow);
		}
		if (Light)
		{
			Light->SetIntensity(0.8f * Glow);
			Light->SetVisibility(Glow > 0.f);
		}
	}
}
