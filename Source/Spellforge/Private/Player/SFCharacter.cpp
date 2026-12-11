// SpellForge - personnage joueur à la première personne (sf-02).

#include "Player/SFCharacter.h"

#include "Camera/CameraComponent.h"
#include "Camera/CameraShakeBase.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/PrimitiveComponent.h"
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
	if (Pickaxe && !GrabComponent->IsCarryingObject())
	{
		Pickaxe->Swing();
	}
}

void ASFCharacter::StartGrabInput()
{
	if (GrabComponent->IsCarryingObject())
	{
		bRotatingHeld = true;
		RotateStartTime = GetWorld()->GetTimeSeconds();
		RotateMouseTravel = 0.f;
		return;
	}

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
	if (GrabComponent->IsCarryingObject())
	{
		GrabComponent->StartThrowCharge();
	}
	else
	{
		bPendingPickaxeDrop = Pickaxe != nullptr;
	}
}

void ASFCharacter::StopReleaseInput()
{
	if (bPendingPickaxeDrop)
	{
		bPendingPickaxeDrop = false;
		if (!GrabComponent->IsCarryingObject())
		{
			DropPickaxe();
		}
		return;
	}
	GrabComponent->FinishThrowCharge();
}

void ASFCharacter::CancelReleaseInput()
{
	bPendingPickaxeDrop = false;
	GrabComponent->CancelThrowCharge();
}

bool ASFCharacter::EquipPickaxe(ASFPickaxe* NewPickaxe)
{
	if (!IsValid(NewPickaxe) || NewPickaxe->IsEquipped() || GetPickaxe())
	{
		return false;
	}

	USceneComponent* AttachParent = nullptr;
	FName SocketName = NAME_None;

	TInlineComponentArray<USceneComponent*> SceneComponents(this);
	for (USceneComponent* Component : SceneComponents)
	{
		if (Component->GetFName() == ToolAttachComponentName && Component->DoesSocketExist(ToolSocketName))
		{
			AttachParent = Component;
			SocketName = ToolSocketName;
			break;
		}
	}
	if (!AttachParent)
	{
		AttachParent = GetViewCamera() ? static_cast<USceneComponent*>(GetViewCamera()) : GetRootComponent();
	}

	Pickaxe = NewPickaxe;
	Pickaxe->AttachToCharacter(this, AttachParent, SocketName);
	Pickaxe->SetStowed(GrabComponent->IsCarryingObject());
	OnPickaxeChanged(Pickaxe);
	return true;
}

void ASFCharacter::DropPickaxe()
{
	ASFPickaxe* Dropped = GetPickaxe();
	if (!Dropped)
	{
		return;
	}

	FVector ViewLocation;
	FRotator ViewRotation;
	SFPlayer::GetViewPoint(this, ViewLocation, ViewRotation);
	const FVector Forward = ViewRotation.Vector();

	// La sortie s'arrête avant un mur pour ne pas faire tomber la pioche derrière le décor.
	FVector DropLocation = ViewLocation + Forward * 80.f;
	FHitResult Hit;
	if (SFPlayer::TraceFromView(this, 80.f, ECC_Visibility, Dropped, Hit))
	{
		DropLocation = ViewLocation + Forward * FMath::Max(Hit.Distance - 20.f, 0.f);
	}

	Pickaxe = nullptr;
	Dropped->DetachFromCharacter(DropLocation, Forward * 200.f);
	OnPickaxeChanged(nullptr);
}

ASFPickaxe* ASFCharacter::GetPickaxe() const
{
	return IsValid(Pickaxe) ? Pickaxe.Get() : nullptr;
}

UCameraComponent* ASFCharacter::GetViewCamera() const
{
	return FindComponentByClass<UCameraComponent>();
}

void ASFCharacter::HandleObjectGrabbed(AActor* GrabbedActor)
{
	bPendingPickaxeDrop = false;
	if (ASFPickaxe* Held = GetPickaxe())
	{
		Held->SetStowed(true);
	}
}

void ASFCharacter::HandleObjectReleased(AActor* ReleasedActor, FVector Velocity)
{
	bRotatingHeld = false;
	if (ASFPickaxe* Held = GetPickaxe())
	{
		Held->SetStowed(false);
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
