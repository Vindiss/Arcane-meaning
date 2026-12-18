#include "SFVoidTrashCan.h"
#include "SFCharacter.h"
#include "SFComponentUtils.h"
#include "Components/MeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	/** Taille du trou noir au premier instant, en fraction de la taille finale. */
	constexpr float SFVoidStartSize = 0.04f;
}

/** Event : mémorise la taille finale du trou noir et initialise ses effets. */
void ASFVoidTrashCan::BeginPlay()
{
	Super::BeginPlay();
	Hole = SFFindComponent<UStaticMeshComponent>(this, TEXT("BlackHole"));
	if (Hole.IsValid())
	{
		HoleScale = Hole->GetRelativeScale3D();
	}
	if (const UPointLightComponent* Light = SFFindComponent<UPointLightComponent>(this, TEXT("VoidLight")))
	{
		LightIntensity = Light->Intensity;
	}
	UpdateVoidEffects();
}

/** Event : fait grandir le trou noir, capture et aspire les objets. */
void ASFVoidTrashCan::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Previous = Growth;
	// Éteint, le trou disparaît d'un coup ; rallumé, il repart de zéro.
	Growth = bIsActive ? FMath::Min(Growth + DeltaSeconds / GrowDuration, 1.f) : 0.f;
	if (Growth != Previous)
	{
		UpdateVoidEffects();
	}
	if (bIsActive)
	{
		CaptureTouchingObjects();
	}
	// Un objet déjà capturé est détruit même si le trou est éteint entre-temps.
	UpdateVictims(DeltaSeconds);
}

/** Affiche le trou noir et sa lumière à la taille correspondant à la croissance. */
void ASFVoidTrashCan::UpdateVoidEffects()
{
	const float Size = FMath::Lerp(SFVoidStartSize, 1.f, FMath::SmoothStep(0.f, 1.f, Growth));
	if (Hole.IsValid())
	{
		Hole->SetRelativeScale3D(HoleScale * Size);
		Hole->SetVisibility(Growth > 0.f);
	}
	if (UPointLightComponent* Light = SFFindComponent<UPointLightComponent>(this, TEXT("VoidLight")))
	{
		Light->SetIntensity(LightIntensity * Size);
		Light->SetVisibility(Growth > 0.f);
	}
}

/** Cherche les objets qui touchent le trou noir. */
void ASFVoidTrashCan::CaptureTouchingObjects()
{
	if (!Hole.IsValid() || Growth <= 0.f)
	{
		return;
	}
	TArray<FOverlapResult> Overlaps;
	const FCollisionQueryParams Query(SCENE_QUERY_STAT(SFVoidHole), false, this);
	GetWorld()->OverlapMultiByObjectType(Overlaps, Hole->Bounds.Origin, FQuat::Identity,
		FCollisionObjectQueryParams(FCollisionObjectQueryParams::AllObjects),
		FCollisionShape::MakeSphere(Hole->Bounds.BoxExtent.X), Query);

	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Actor = Overlap.GetActor();
		UPrimitiveComponent* Touched = Overlap.GetComponent();
		// Seuls les meshes comptent (pas les zones de détection), et jamais le joueur.
		if (!IsValid(Actor) || !Touched || !Touched->IsA<UMeshComponent>() || !Touched->IsVisible()
			|| Actor->IsA<APawn>() || Actor->IsHidden())
		{
			continue;
		}
		// Une construction figée par le joueur est à l'abri.
		const ASFBuildBase* Build = Cast<ASFBuildBase>(Actor);
		if (Build && Build->ObjectState.HasTag(FGameplayTag::RequestGameplayTag(TEXT("Object.Freeze"), false)))
		{
			continue;
		}
		// Les objets ramassables et tout ce qui est soumis à la physique.
		if (!Actor->IsA<ASFItemBase>() && !Touched->IsSimulatingPhysics())
		{
			continue;
		}
		if (!Victims.ContainsByPredicate([Actor](const FVictim& Victim) { return Victim.Actor == Actor; }))
		{
			Capture(Actor, Touched);
		}
	}
}

/** Retire l'objet au joueur et à la physique, puis lance son aspiration. */
void ASFVoidTrashCan::Capture(AActor* Actor, UPrimitiveComponent* Touched)
{
	ASFCharacter* Player = Cast<ASFCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (Player && Player->GrabbedActor == Actor)
	{
		// Un outil équipé reste en main ; un objet porté est lâché dans le trou.
		if (Player->IsEquipped())
		{
			return;
		}
		Player->ReleaseObject(false);
	}

	// Un composant physique détaché de la racine bouge seul : c'est lui qu'il faut animer.
	USceneComponent* Moved = Touched->IsSimulatingPhysics() ? static_cast<USceneComponent*>(Touched)
		: Actor->GetRootComponent();
	if (!Moved)
	{
		return;
	}
	const FBoxSphereBounds Bounds = Touched->Bounds;

	if (ASFItemBase* Item = Cast<ASFItemBase>(Actor))
	{
		Item->OutlineEnd();
	}
	Actor->SetActorTickEnabled(false);
	TInlineComponentArray<UPrimitiveComponent*> Primitives(Actor);
	for (UPrimitiveComponent* Primitive : Primitives)
	{
		Primitive->SetSimulatePhysics(false);
	}
	Actor->SetActorEnableCollision(false);
	Moved->SetMobility(EComponentMobility::Movable);

	FVictim Victim;
	Victim.Actor = Actor;
	Victim.Component = Moved;
	Victim.Start = Moved->GetComponentTransform();
	Victim.StartCenter = Bounds.Origin;
	Victim.LocalCenter = Victim.Start.InverseTransformPosition(Bounds.Origin);

	// Aligne sur la direction du trou l'axe de l'objet qui en est le plus proche.
	FVector Direction = (Hole->Bounds.Origin - Bounds.Origin).GetSafeNormal();
	if (Direction.IsZero())
	{
		Direction = FVector::DownVector;
	}
	const FQuat Rotation = Victim.Start.GetRotation();
	FVector Best = Direction;
	float BestDot = 0.f;
	for (int32 Axis = 0; Axis < 3; ++Axis)
	{
		FVector Local = FVector::ZeroVector;
		Local[Axis] = 1.f;
		const FVector World = Rotation.RotateVector(Local);
		const float Dot = FVector::DotProduct(World, Direction);
		if (FMath::Abs(Dot) > FMath::Abs(BestDot))
		{
			BestDot = Dot;
			Best = Dot < 0.f ? -World : World;
			Victim.StretchAxis = Axis;
		}
	}
	Victim.Aligned = FQuat::FindBetweenNormals(Best, Direction) * Rotation;
	// Un grand objet s'étire moins, pour que le filament reste près du trou.
	const float Length = FMath::Max(2.f * Bounds.SphereRadius, 1.f);
	Victim.Stretch = FMath::Clamp(MaxStrandLength / Length, 1.f, SpaghettiStretch);
	Victims.Add(Victim);
}

/** Étire, attire et détruit les objets capturés. */
void ASFVoidTrashCan::UpdateVictims(float DeltaSeconds)
{
	if (Victims.IsEmpty() || !Hole.IsValid())
	{
		return;
	}
	const FVector Center = Hole->Bounds.Origin;
	for (int32 Index = Victims.Num() - 1; Index >= 0; --Index)
	{
		FVictim& Victim = Victims[Index];
		Victim.Time += DeltaSeconds;
		const float Alpha = Victim.Time / SuckDuration;
		if (Alpha >= 1.f || !Victim.Actor.IsValid() || !Victim.Component.IsValid())
		{
			if (Victim.Actor.IsValid())
			{
				Victim.Actor->Destroy();
			}
			Victims.RemoveAtSwap(Index);
			continue;
		}

		// L'objet s'aligne, s'étire en filament, puis se résorbe en tombant dans le trou.
		const float Stretch = FMath::SmoothStep(0.f, 0.55f, Alpha);
		const float Shrink = FMath::Max(1.f - FMath::SmoothStep(0.45f, 1.f, Alpha), 0.001f);
		FVector Factor(FMath::Lerp(1.f, 0.25f, Stretch));
		Factor[Victim.StretchAxis] = FMath::Lerp(1.f, Victim.Stretch, Stretch);

		const FQuat Rotation = FQuat::Slerp(Victim.Start.GetRotation(), Victim.Aligned,
			FMath::SmoothStep(0.f, 0.35f, Alpha));
		const FVector Scale = Victim.Start.GetScale3D() * Factor * Shrink;
		const FVector Position = FMath::Lerp(Victim.StartCenter, Center, Alpha * Alpha)
			- Rotation.RotateVector(Victim.LocalCenter * Scale);
		Victim.Component->SetWorldTransform(FTransform(Rotation, Position, Scale), false, nullptr,
			ETeleportType::TeleportPhysics);
	}
}
