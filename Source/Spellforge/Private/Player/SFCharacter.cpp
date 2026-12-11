// SpellForge - personnage joueur à la première personne (sf-02).

#include "Player/SFCharacter.h"

#include "Camera/CameraComponent.h"
#include "Camera/CameraShakeBase.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Player/SFGrabComponent.h"
#include "Player/SFInteractionComponent.h"
#include "Player/SFPickaxe.h"
#include "Player/SFPlayerStatics.h"

ASFCharacter::ASFCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	// Noms préfixés « SF » : ils ne doivent pas entrer en collision avec les composants du Blueprint reparenté.
	GrabComponent = CreateDefaultSubobject<USFGrabComponent>(TEXT("SFGrab"));
	InteractionComponent = CreateDefaultSubobject<USFInteractionComponent>(TEXT("SFInteraction"));
}

void ASFCharacter::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	if (GrabComponent)
	{
		GrabComponent->OnObjectGrabbed.AddUniqueDynamic(this, &ASFCharacter::HandleObjectGrabbed);
		GrabComponent->OnObjectReleased.AddUniqueDynamic(this, &ASFCharacter::HandleObjectReleased);
	}
}

void ASFCharacter::BeginPlay()
{
	Super::BeginPlay();
	GetCharacterMovement()->MaxWalkSpeed = NormalWalkSpeed;
}

void ASFCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UpdateChargeShake();
}

void ASFCharacter::MoveInput(const FVector2D& Value)
{
	AddMovementInput(GetActorForwardVector(), Value.Y);
	AddMovementInput(GetActorRightVector(), Value.X);
}

void ASFCharacter::LookInput(const FVector2D& Value)
{
	if (bRotatingHeld)
	{
		RotateMouseTravel += Value.Size();
		GrabComponent->AddRotationInput(Value);
		return;
	}
	AddControllerYawInput(Value.X);
	AddControllerPitchInput(Value.Y);
}

void ASFCharacter::SetSprinting(bool bSprinting)
{
	GetCharacterMovement()->MaxWalkSpeed = bSprinting ? SprintingWalkSpeed : NormalWalkSpeed;
}

void ASFCharacter::PrimaryUse()
{
	if (ASFPickaxe* Held = GetPickaxe())
	{
		Held->Swing();
	}
}

void ASFCharacter::StartGrabInput()
{
	if (GrabComponent->IsCarryingObject() && !GrabComponent->IsCarryingTool())
	{
		bRotatingHeld = true;
		RotateStartTime = GetWorld()->GetTimeSeconds();
		RotateMouseTravel = 0.f;
		return;
	}

	// Avec la pioche en main, TryGrab refuse : un seul objet à la fois.
	FHitResult Hit;
	if (InteractionComponent->TraceTarget(Hit) && !InteractionComponent->InteractWithHit(Hit))
	{
		GrabComponent->TryGrab(Hit.GetComponent());
	}
}

void ASFCharacter::StopGrabInput()
{
	if (!bRotatingHeld)
	{
		return;
	}
	bRotatingHeld = false;

	if (GetWorld()->GetTimeSeconds() - RotateStartTime <= InteractTapDuration && RotateMouseTravel <= InteractTapMaxMouseTravel)
	{
		InteractionComponent->TryInteract();
	}
}

void ASFCharacter::CancelGrabInput()
{
	bRotatingHeld = false;
}

void ASFCharacter::StartReleaseInput()
{
	GrabComponent->StartThrowCharge();
}

void ASFCharacter::StopReleaseInput()
{
	GrabComponent->FinishThrowCharge();
}

void ASFCharacter::CancelReleaseInput()
{
	GrabComponent->CancelThrowCharge();
}

ASFPickaxe* ASFCharacter::GetPickaxe() const
{
	return Cast<ASFPickaxe>(GrabComponent->GetHeldActor());
}

USceneComponent* ASFCharacter::FindToolAttachment(FName& OutSocketName) const
{
	TInlineComponentArray<USceneComponent*> SceneComponents(this);
	for (USceneComponent* Component : SceneComponents)
	{
		if (Component->GetFName() == ToolAttachComponentName && Component->DoesSocketExist(ToolSocketName))
		{
			OutSocketName = ToolSocketName;
			return Component;
		}
	}

	OutSocketName = NAME_None;
	return GetViewCamera() ? static_cast<USceneComponent*>(GetViewCamera()) : GetRootComponent();
}

UCameraComponent* ASFCharacter::GetViewCamera() const
{
	return FindComponentByClass<UCameraComponent>();
}

void ASFCharacter::HandleObjectGrabbed(AActor* GrabbedActor)
{
	if (ASFPickaxe* NewPickaxe = Cast<ASFPickaxe>(GrabbedActor))
	{
		bHoldingPickaxe = true;
		OnPickaxeChanged(NewPickaxe);
	}
}

void ASFCharacter::HandleObjectReleased(AActor* ReleasedActor, FVector Velocity)
{
	bRotatingHeld = false;
	if (bHoldingPickaxe)
	{
		bHoldingPickaxe = false;
		OnPickaxeChanged(nullptr);
	}
}

void ASFCharacter::UpdateChargeShake()
{
	const APlayerController* PlayerController = Cast<APlayerController>(GetController());
	APlayerCameraManager* CameraManager = PlayerController ? PlayerController->PlayerCameraManager.Get() : nullptr;
	if (!CameraManager)
	{
		return;
	}

	if (!GrabComponent->IsChargingThrow())
	{
		if (ActiveChargeShake)
		{
			CameraManager->StopCameraShake(ActiveChargeShake, /*bImmediately*/ true);
			ActiveChargeShake = nullptr;
		}
		return;
	}

	// Un tremblement à durée finie est relancé tant que la charge dure.
	if (ChargeShakeClass && (!ActiveChargeShake || ActiveChargeShake->IsFinished()))
	{
		ActiveChargeShake = CameraManager->StartCameraShake(ChargeShakeClass, ChargeShakeMinScale);
	}
	if (ActiveChargeShake)
	{
		ActiveChargeShake->ShakeScale = FMath::Lerp(ChargeShakeMinScale, ChargeShakeMaxScale, GrabComponent->GetThrowChargeRatio());
	}
}
