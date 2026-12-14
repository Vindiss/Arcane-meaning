#include "SFPortal.h"
#include "SFComponentUtils.h"
#include "Components/ShapeComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

/** Event : initialise les effets et branche la zone d'ondes. */
void ASFPortal::BeginPlay()
{
	Super::BeginPlay();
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
	if (Light && bIsActive != Light->IsVisible())
	{
		UpdatePortalEffects();
	}
}

/** Affiche ou cache la surface et la lumière du portail. */
void ASFPortal::UpdatePortalEffects()
{
	if (USceneComponent* Surface = SFFindComponent<USceneComponent>(this, TEXT("PortalSurface")))
	{
		Surface->SetVisibility(bIsActive);
	}
	if (USceneComponent* Light = SFFindComponent<USceneComponent>(this, TEXT("PortalLight")))
	{
		Light->SetVisibility(bIsActive);
	}
}

/** Ajoute une onde à l'endroit du composant qui traverse. */
void ASFPortal::AddRipple(const USceneComponent* Comp)
{
	UPrimitiveComponent* Surface = SFFindComponent<UPrimitiveComponent>(this, TEXT("PortalSurface"));
	if (!bIsActive || !Surface || !Comp)
	{
		return;
	}
	UMaterialInstanceDynamic* Material = Surface->CreateDynamicMaterialInstance(0);
	if (!Material)
	{
		return;
	}
	const FVector Local = Surface->GetComponentTransform().InverseTransformPosition(Comp->GetComponentLocation());
	const FName Parameter(*FString::Printf(TEXT("Ripple%d"), RippleIndex));
	Material->SetVectorParameterValue(Parameter, FLinearColor(
		FMath::Clamp(Local.X / 50.f, -0.75f, 0.75f),
		FMath::Clamp(Local.Y / 50.f, -0.82f, 0.82f),
		GetWorld()->GetTimeSeconds(), 1.f));
	RippleIndex = (RippleIndex + 1) % 4;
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
