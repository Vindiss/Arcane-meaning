#include "SFBuildBase.h"
#include "SFComponentUtils.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Sound/SoundBase.h"

/** Event : retrouve la zone de détection du sol posée dans le Blueprint. */
void ASFBuildBase::BeginPlay()
{
	Super::BeginPlay();
	GroundCheckBox = SFFindComponent<UBoxComponent>(this, TEXT("GroundCheck"));
	if (!GroundCheckBox)
	{
		// Les constructions enfants la portent encore sous son ancien nom.
		GroundCheckBox = SFFindComponent<UBoxComponent>(this, TEXT("Box"));
	}
}

/** Event : couleur du contour selon le contact avec le sol. */
void ASFBuildBase::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	bIsTouchingGround = DetectGround();
	if (UStaticMeshComponent* Mesh = GetItemMeshComponent())
	{
		Mesh->SetCustomDepthStencilValue(bIsTouchingGround ? 2 : 1);
	}
}

/** Vrai si la zone touche un static mesh qui n'appartient pas à un objet. */
bool ASFBuildBase::DetectGround() const
{
	if (!GroundCheckBox)
	{
		return false;
	}
	// Requête directe : les meshes du décor n'émettent pas d'événements de chevauchement.
	// Marge : un objet posé peut rester une fraction d'unité au-dessus du sol.
	constexpr float Tolerance = 2.f;
	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(SFGroundCheck), false, this);
	GetWorld()->OverlapMultiByObjectType(Overlaps, GroundCheckBox->GetComponentLocation(), GroundCheckBox->GetComponentQuat(),
		FCollisionObjectQueryParams(FCollisionObjectQueryParams::AllObjects),
		FCollisionShape::MakeBox(GroundCheckBox->GetScaledBoxExtent() + FVector(Tolerance)), Params);
	for (const FOverlapResult& Overlap : Overlaps)
	{
		const UStaticMeshComponent* Other = Cast<UStaticMeshComponent>(Overlap.GetComponent());
		if (Other && !Cast<ASFItemBase>(Other->GetOwner()))
		{
			return true;
		}
	}
	return false;
}

/** Event : fige ou défige la construction si elle touche le sol. */
void ASFBuildBase::ToggleFreeze()
{
	bIsTouchingGround = DetectGround();
	if (bIsTouchingGround)
	{
		UnFreeze();
		UGameplayStatics::PlaySoundAtLocation(this, FreezeSound, LocationOffset);
	}
}

/** Active ou coupe la physique selon l'état figé. */
void ASFBuildBase::UnFreeze()
{
	static const FName FreezeName(TEXT("Object.Freeze"));
	const FGameplayTag FreezeTag = FGameplayTag::RequestGameplayTag(FreezeName, false);
	UStaticMeshComponent* Mesh = GetItemMeshComponent();
	if (ObjectState.HasTag(FreezeTag))
	{
		if (Mesh)
		{
			Mesh->SetSimulatePhysics(true);
		}
		ObjectState.RemoveTag(FreezeTag);
	}
	else
	{
		ObjectState.AddTag(FreezeTag);
		if (Mesh)
		{
			Mesh->SetSimulatePhysics(false);
		}
	}
}

/** Event : allume ou éteint la construction. */
void ASFBuildBase::ToggleOnOff()
{
	bIsActive = !bIsActive;
	UKismetSystemLibrary::PrintString(this, bIsActive ? TEXT(" ON") : TEXT(" OFF"));
}
