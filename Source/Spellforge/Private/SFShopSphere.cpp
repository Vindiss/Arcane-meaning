#include "SFShopSphere.h"
#include "Engine/GameInstance.h"
#include "SFCharacter.h"
#include "SFShopSubsystem.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "UObject/ConstructorHelpers.h"

/** Crée le mesh physique (sphère), ses chaînes et le mesh miniature qu'elle contient. */
ASFShopSphere::ASFShopSphere()
{
	// Le composant s'appelle « StaticMesh » comme dans les autres objets (contour, aspiration du néant).
	UStaticMeshComponent* Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StaticMesh"));
	RootComponent = Body;
	BodyMesh = Body;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereMesh.Succeeded())
	{
		Body->SetStaticMesh(SphereMesh.Object);
	}
	Body->SetWorldScale3D(FVector(0.4f));
	Body->SetCollisionProfileName(TEXT("PhysicsActor"));
	Body->SetSimulatePhysics(true);
	Body->SetNotifyRigidBodyCollision(true);
	Body->SetGenerateOverlapEvents(true);

	ChainMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Chains"));
	ChainMesh->SetupAttachment(Body);
	ChainMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	MiniatureComp = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Miniature"));
	MiniatureComp->SetupAttachment(Body);
	MiniatureComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	MiniatureComp->SetRelativeScale3D(FVector(0.5f));
	MiniatureComp->SetCastShadow(false);
}

/** Event : branche la détection d'impact et affiche l'état non payé. */
void ASFShopSphere::BeginPlay()
{
	Super::BeginPlay();
	if (UStaticMeshComponent* Body = GetItemMeshComponent())
	{
		Body->OnComponentHit.AddUniqueDynamic(this, &ASFShopSphere::OnSphereHit);
	}
	RefreshVisuals();
	FitMiniature();
}

/** Renseigne l'article contenu : objet libéré, prix, potion, miniature. */
void ASFShopSphere::InitSphere(TSubclassOf<AActor> InItemClass, int32 InPrice, bool bInPotion, FName InUpgradeId,
	UStaticMesh* InMiniature)
{
	ItemClass = InItemClass;
	Price = InPrice;
	bPotion = bInPotion;
	UpgradeId = InUpgradeId;
	if (MiniatureComp)
	{
		MiniatureComp->SetStaticMesh(InMiniature);
		FitMiniature();
	}
}

/** Centre la miniature dans la sphère d'après ses dimensions et réduit les objets trop grands. */
void ASFShopSphere::FitMiniature()
{
	const UStaticMesh* Mesh = MiniatureComp ? MiniatureComp->GetStaticMesh() : nullptr;
	const USceneComponent* Template = MiniatureComp ? Cast<USceneComponent>(MiniatureComp->GetArchetype()) : nullptr;
	if (!Mesh || !Template)
	{
		return;
	}
	// L'échelle repart toujours de celle réglée dans le Blueprint : un second appel ne réduit pas davantage.
	FVector Scale = Template->GetRelativeScale3D();
	const FBox Box = Mesh->GetBoundingBox();
	const float Largest = (Box.GetSize() * Scale).GetAbsMax();
	if (MiniatureMaxSize > 0.f && Largest > MiniatureMaxSize)
	{
		Scale *= MiniatureMaxSize / Largest;
	}
	MiniatureComp->SetRelativeScale3D(Scale);
	// Le point d'origine du mesh n'est pas forcément son centre (la pioche l'a près du bas du manche).
	MiniatureComp->SetRelativeLocation(MiniatureCenter
		- MiniatureComp->GetRelativeRotation().RotateVector(Box.GetCenter() * Scale));
}

/** Épingle la sphère sur l'étagère : pas de gravité, vitesses annulées, position mémorisée. */
void ASFShopSphere::PinToShelf(const FTransform& Home)
{
	ShelfHome = Home;
	bPinnedOnShelf = true;
	if (UStaticMeshComponent* Body = GetItemMeshComponent())
	{
		Body->SetEnableGravity(false);
		// Sans contact avec le décor : l'étagère ne la repousse plus (pas de tremblement).
		// Le tracé de visée (canal Visibility) reste actif : le joueur peut toujours la viser.
		Body->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Ignore);
		Body->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Ignore);
		Body->SetPhysicsLinearVelocity(FVector::ZeroVector);
		Body->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
	}
}

/** Fin de l'épinglage : la sphère retrouve la gravité et obéit de nouveau à la physique. */
void ASFShopSphere::UnpinFromShelf()
{
	bPinnedOnShelf = false;
	if (UStaticMeshComponent* Body = GetItemMeshComponent())
	{
		Body->SetEnableGravity(true);
		Body->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
		Body->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Block);
		Body->WakeAllRigidBodies();
	}
}

/** Met à jour le verre et les chaînes selon l'état payé ou non. */
void ASFShopSphere::RefreshVisuals()
{
	if (ChainMesh)
	{
		ChainMesh->SetVisibility(!bPaid);
	}
	UMaterialInterface* Material = bPaid ? PaidMaterial.Get() : UnpaidMaterial.Get();
	if (Material)
	{
		if (UStaticMeshComponent* Body = GetItemMeshComponent())
		{
			Body->SetMaterial(0, Material);
		}
	}
}

/** Vrai si le joueur tient cette sphère. */
bool ASFShopSphere::IsHeldByPlayer() const
{
	const ASFCharacter* Player = Cast<ASFCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	return Player && Player->GrabbedActor == this;
}

/** Lâche la sphère si le joueur la tient en main. */
void ASFShopSphere::ReleaseFromPlayer()
{
	ASFCharacter* Player = Cast<ASFCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (Player && Player->GrabbedActor == this)
	{
		Player->ReleaseObject(false);
	}
}

/** Signale que la sphère est (ou n'est plus) dans le cercle magique : elle ne s'évapore pas tant qu'elle y est. */
void ASFShopSphere::SetInPurchaseZone(bool bInZone)
{
	bInPurchaseZone = bInZone;
	if (bInZone)
	{
		UnpaidElapsed = 0.f;
	}
}

/** Valide le paiement : les chaînes disparaissent (ou la potion applique son amélioration et disparaît). */
void ASFShopSphere::MarkPaid()
{
	if (bPaid || bConsumed)
	{
		return;
	}
	bPaid = true;
	UnpaidElapsed = 0.f;

	if (bPotion)
	{
		// Une potion s'applique tout de suite au paiement, sans bris, puis elle est consommée.
		if (USFShopSubsystem* Shop = GetGameInstance()->GetSubsystem<USFShopSubsystem>())
		{
			Shop->MarkUpgradeBought(UpgradeId);
		}
		bConsumed = true;
		ReleaseFromPlayer();
		if (BreakEffect)
		{
			UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, BreakEffect, GetActorLocation());
		}
		UGameplayStatics::PlaySoundAtLocation(this, BreakSound, GetActorLocation());
		Destroy();
		return;
	}
	RefreshVisuals();
}

/** Event : lancée par le joueur ; arme le bris si la force atteint le seuil. */
void ASFShopSphere::ThrowObject(float ThrowForce)
{
	Super::ThrowObject(ThrowForce);
	const ASFCharacter* Player = Cast<ASFCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	// Seuil commun à toutes les sphères : une part (75 %) de la force de jet maximale du joueur.
	if (Player && !bPotion && ThrowForce >= Player->MaxThrowForce * BreakThresholdRatio)
	{
		bBreakArmed = true;
		ArmTimeLeft = ArmDuration;
	}
}

/** Event : impact de la sphère ; la brise si un jet puissant l'a armée. */
void ASFShopSphere::OnSphereHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	FVector NormalImpulse, const FHitResult& Hit)
{
	// Le joueur et l'acteur lui-même ne comptent pas comme un impact.
	if (!bBreakArmed || bConsumed || !OtherActor || OtherActor == this || OtherActor->IsA<APawn>())
	{
		return;
	}
	BreakSphere();
}

/** Brise la sphère : libère l'objet si elle est payée, sinon rien n'en sort. */
void ASFShopSphere::BreakSphere()
{
	if (bConsumed)
	{
		return;
	}
	bConsumed = true;
	ReleaseFromPlayer();
	const FVector Location = GetActorLocation();
	const FRotator Rotation = GetActorRotation();

	// Seule une sphère payée libère l'objet réel ; non payée, elle se brise à vide.
	if (bPaid && ItemClass)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		GetWorld()->SpawnActor<AActor>(ItemClass, Location, Rotation, Params);
	}
	if (BreakEffect)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, BreakEffect, Location);
	}
	UGameplayStatics::PlaySoundAtLocation(this, BreakSound, Location);
	Destroy();
}

/** Fait disparaître la sphère non payée, avec un éclair (sortie de boutique) ou de la fumée (temps écoulé). */
void ASFShopSphere::VanishUnpaid(bool bWithLightning)
{
	// Une sphère payée ne disparaît jamais.
	if (bPaid || bConsumed)
	{
		return;
	}
	bConsumed = true;
	ReleaseFromPlayer();
	const FVector Location = GetActorLocation();
	UNiagaraSystem* Effect = bWithLightning ? LightningEffect.Get() : VanishEffect.Get();
	if (Effect)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, Effect, Location);
	}
	if (bWithLightning)
	{
		UGameplayStatics::PlaySoundAtLocation(this, LightningSound, Location);
	}
	Destroy();
}

/** Event : décompte la disparition d'une sphère non payée laissée à terre et le délai d'armement. */
void ASFShopSphere::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// Sphère sur l'étagère : elle reste en place tant que le joueur ne l'a pas saisie
	// (sans cela elle roule, est vue comme « prise » par l'emplacement et une autre apparaît).
	if (bPinnedOnShelf)
	{
		if (IsHeldByPlayer())
		{
			UnpinFromShelf();
		}
		else
		{
			if (UStaticMeshComponent* Body = GetItemMeshComponent())
			{
				Body->SetPhysicsLinearVelocity(FVector::ZeroVector);
				Body->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
				if (!Body->GetComponentLocation().Equals(ShelfHome.GetLocation(), 0.5f))
				{
					Body->SetWorldLocationAndRotation(ShelfHome.GetLocation(), ShelfHome.GetRotation(), false, nullptr,
						ETeleportType::TeleportPhysics);
				}
			}
			UnpaidElapsed = 0.f; // Une sphère d'étagère ne s'évapore jamais.
			return;
		}
	}

	if (bBreakArmed)
	{
		ArmTimeLeft -= DeltaSeconds;
		if (ArmTimeLeft <= 0.f)
		{
			bBreakArmed = false;
		}
	}

	// Une sphère non payée laissée à terre, hors du cercle et hors des mains, finit par disparaître.
	if (!bPaid && !bConsumed && !bInPurchaseZone && !IsHeldByPlayer())
	{
		UnpaidElapsed += DeltaSeconds;
		if (UnpaidElapsed >= UnpaidLifetime)
		{
			VanishUnpaid(false);
		}
	}
	else
	{
		UnpaidElapsed = 0.f;
	}
}
