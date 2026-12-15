#include "SFPortal.h"
#include "SFComponentUtils.h"
#include "Components/ShapeComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

/** Le portail se met à jour après la caméra pour que l'image vue à travers colle à l'écran. */
ASFPortal::ASFPortal()
{
	PrimaryActorTick.TickGroup = TG_PostUpdateWork;
}

/** Event : initialise les effets, relie la paire et branche la zone d'ondes. */
void ASFPortal::BeginPlay()
{
	Super::BeginPlay();
	if (LinkedPortal && LinkedPortal->LinkedPortal != this)
	{
		LinkedPortal->LinkedPortal = this;
		LinkedPortal->PortalRole = (PortalRole == ESFPortalRole::Input) ? ESFPortalRole::Output : ESFPortalRole::Input;
		LinkedPortal->UpdatePortalEffects();
	}
	if (UShapeComponent* Trigger = SFFindComponent<UShapeComponent>(this, TEXT("RippleTrigger")))
	{
		Trigger->OnComponentBeginOverlap.AddUniqueDynamic(this, &ASFPortal::OnRippleBeginOverlap);
		Trigger->OnComponentEndOverlap.AddUniqueDynamic(this, &ASFPortal::OnRippleEndOverlap);
	}
	UpdatePortalEffects();
}

/** Event : met à jour les effets quand l'état change. */
void ASFPortal::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const USceneComponent* Light = SFFindComponent<USceneComponent>(this, TEXT("PortalLight"));
	UpdateSurfaceOpacity();
	if (Light && bIsActive != Light->IsVisible())
	{
		UpdatePortalEffects();
	}
}

/** Relie deux portails : ce portail devient l'entrée et l'autre la sortie. */
void ASFPortal::LinkPortals(ASFPortal* OutputPortal)
{
	if (!OutputPortal || OutputPortal == this)
	{
		return;
	}
	PortalRole = ESFPortalRole::Input;
	LinkedPortal = OutputPortal;
	OutputPortal->PortalRole = ESFPortalRole::Output;
	OutputPortal->LinkedPortal = this;
	UpdatePortalEffects();
	OutputPortal->UpdatePortalEffects();
}

/** Portail où l'on ressort, ou nullptr si ce portail n'est pas une entrée liée. */
ASFPortal* ASFPortal::GetDestination() const
{
	return (bBidirectional || PortalRole == ESFPortalRole::Input) ? LinkedPortal.Get() : nullptr;
}

/** Vrai si ce portail est une entrée, allumée, dont la sortie est allumée elle aussi. */
bool ASFPortal::IsPortalOpen() const
{
	const ASFPortal* Destination = GetDestination();
	return bIsActive && Destination && Destination->bIsActive;
}

/** Normale de la face avant du portail (le côté d'où l'on entre). */
FVector ASFPortal::GetPortalNormal() const
{
	return GetActorRightVector();
}

/** Rotation qui envoie une orientation de ce portail vers la sortie (demi-tour autour de Z). */
FQuat ASFPortal::GetRotationToDestination() const
{
	const ASFPortal* Destination = GetDestination();
	if (!Destination)
	{
		return FQuat::Identity;
	}
	const FQuat Flip(FVector::UpVector, UE_PI);
	return Destination->GetActorQuat() * Flip * GetActorQuat().Inverse();
}

/** Transforme une position et une rotation du monde en son équivalent de l'autre côté. */
FTransform ASFPortal::ConvertTransformToDestination(const FTransform& WorldTransform) const
{
	const ASFPortal* Destination = GetDestination();
	if (!Destination)
	{
		return WorldTransform;
	}
	const FTransform Source(GetActorQuat(), GetActorLocation());
	const FTransform Target(Destination->GetActorQuat(), Destination->GetActorLocation());
	const FTransform Flip(FQuat(FVector::UpVector, UE_PI));
	return WorldTransform.GetRelativeTransform(Source) * Flip * Target;
}

/** Ajoute une onde sur la surface à cet endroit du monde. */
void ASFPortal::AddRippleAtLocation(const FVector& WorldLocation)
{
	UPrimitiveComponent* Surface = SFFindComponent<UPrimitiveComponent>(this, TEXT("PortalSurface"));
	if (!bIsActive || !Surface)
	{
		return;
	}
	UMaterialInstanceDynamic* Material = Surface->CreateDynamicMaterialInstance(0);
	if (!Material)
	{
		return;
	}
	const FVector Local = Surface->GetComponentTransform().InverseTransformPosition(WorldLocation);
	const FName Parameter(*FString::Printf(TEXT("Ripple%d"), RippleIndex));
	Material->SetVectorParameterValue(Parameter, FLinearColor(
		FMath::Clamp(Local.X / 50.f, -0.75f, 0.75f),
		FMath::Clamp(Local.Y / 50.f, -0.82f, 0.82f),
		GetWorld()->GetTimeSeconds(), 1.f));
	RippleIndex = (RippleIndex + 1) % 4;
}

/** Affiche ou cache la surface et la lumière du portail. */
void ASFPortal::UpdatePortalEffects()
{
	if (USceneComponent* Surface = SFFindComponent<USceneComponent>(this, TEXT("PortalSurface")))
	{
		Surface->SetVisibility(bIsActive);
		if (PortalRole == ESFPortalRole::Output && OutputSurfaceMaterial)
		{
			if (UPrimitiveComponent* Primitive = Cast<UPrimitiveComponent>(Surface))
			{
				if (Primitive->GetMaterial(0) != OutputSurfaceMaterial)
				{
					Primitive->SetMaterial(0, OutputSurfaceMaterial);
				}
			}
		}
	}
	if (USceneComponent* Light = SFFindComponent<USceneComponent>(this, TEXT("PortalLight")))
	{
		Light->SetVisibility(bIsActive);
	}
}

/** Ajoute une onde à l'endroit du composant qui traverse. */
void ASFPortal::AddRipple(const USceneComponent* Comp)
{
	if (Comp)
	{
		AddRippleAtLocation(Comp->GetComponentLocation());
	}
}

/** Event : quelque chose entre dans le portail. */
void ASFPortal::OnRippleBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	AddRipple(OtherComp);
}

/** Event : quelque chose sort du portail. */
void ASFPortal::OnRippleEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	AddRipple(OtherComp);
}

/** Règle l'opacité du tourbillon : transparent quand le portail laisse voir l'autre côté. */
void ASFPortal::UpdateSurfaceOpacity()
{
	const float Wanted = IsPortalOpen() ? SeeThroughOpacity : 0.95f;
	if (FMath::IsNearlyEqual(Wanted, AppliedOpacity))
	{
		return;
	}
	UPrimitiveComponent* Surface = SFFindComponent<UPrimitiveComponent>(this, TEXT("PortalSurface"));
	if (UMaterialInstanceDynamic* Material = Surface ? Surface->CreateDynamicMaterialInstance(0) : nullptr)
	{
		Material->SetScalarParameterValue(TEXT("InsideOpacity"), Wanted);
		AppliedOpacity = Wanted;
	}
}
