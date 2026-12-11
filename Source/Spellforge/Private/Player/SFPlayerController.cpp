// SpellForge - contrôleur du joueur : entrées et réglages de caméra (sf-02).

#include "Player/SFPlayerController.h"

#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Player/SFCharacter.h"

void ASFPlayerController::SetFieldOfView(float NewFieldOfView)
{
	FieldOfView = FMath::Clamp(NewFieldOfView, MinFieldOfView, MaxFieldOfView);
	ApplyFieldOfView();
}

void ASFPlayerController::SetMouseSensitivity(float NewSensitivity)
{
	MouseSensitivity = FMath::Clamp(NewSensitivity, MinMouseSensitivity, MaxMouseSensitivity);
}

void ASFPlayerController::RequestBuildModeCycle()
{
	OnBuildModeCycleRequested.Broadcast();
	ReceiveBuildModeCycleRequested();
}

void ASFPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	ApplyFieldOfView();
}

void ASFPlayerController::ApplyFieldOfView()
{
	const ASFCharacter* SFCharacter = GetSFCharacter();
	if (UCameraComponent* Camera = SFCharacter ? SFCharacter->GetViewCamera() : nullptr)
	{
		Camera->SetFieldOfView(FieldOfView);
	}
	else if (PlayerCameraManager)
	{
		PlayerCameraManager->SetFOV(FieldOfView);
	}
}

ASFCharacter* ASFPlayerController::GetSFCharacter() const
{
	return Cast<ASFCharacter>(GetPawn());
}

void ASFPlayerController::CreateDefaultInputs()
{
	auto MakeAction = [this](TObjectPtr<UInputAction>& Action, const TCHAR* Name, EInputActionValueType ValueType)
	{
		if (!Action)
		{
			Action = NewObject<UInputAction>(this, Name);
			Action->ValueType = ValueType;
		}
	};

	MakeAction(MoveAction, TEXT("IA_SF_Move"), EInputActionValueType::Axis2D);
	MakeAction(LookAction, TEXT("IA_SF_Look"), EInputActionValueType::Axis2D);
	MakeAction(JumpAction, TEXT("IA_SF_Jump"), EInputActionValueType::Boolean);
	MakeAction(SprintAction, TEXT("IA_SF_Sprint"), EInputActionValueType::Boolean);
	MakeAction(UseAction, TEXT("IA_SF_Use"), EInputActionValueType::Boolean);
	MakeAction(GrabAction, TEXT("IA_SF_Grab"), EInputActionValueType::Boolean);
	MakeAction(ReleaseAction, TEXT("IA_SF_Release"), EInputActionValueType::Boolean);
	MakeAction(BuildModeAction, TEXT("IA_SF_BuildMode"), EInputActionValueType::Boolean);

	if (PlayerMappingContext)
	{
		return;
	}
	PlayerMappingContext = NewObject<UInputMappingContext>(this, TEXT("IMC_SF_Player"));

	// ZQSD. Un axe 1D alimente X : « Swizzle » l'envoie sur Y (avant/arrière), « Negate » inverse le sens.
	auto MapMove = [this](const FKey& Key, bool bForwardAxis, bool bNegate)
	{
		FEnhancedActionKeyMapping& Mapping = PlayerMappingContext->MapKey(MoveAction, Key);
		if (bForwardAxis)
		{
			Mapping.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(PlayerMappingContext));
		}
		if (bNegate)
		{
			Mapping.Modifiers.Add(NewObject<UInputModifierNegate>(PlayerMappingContext));
		}
	};
	MapMove(EKeys::Z, true, false);
	MapMove(EKeys::S, true, true);
	MapMove(EKeys::D, false, false);
	MapMove(EKeys::Q, false, true);

	// Souris : seul l'axe vertical est inversé.
	FEnhancedActionKeyMapping& Look = PlayerMappingContext->MapKey(LookAction, EKeys::Mouse2D);
	UInputModifierNegate* InvertY = NewObject<UInputModifierNegate>(PlayerMappingContext);
	InvertY->bX = false;
	InvertY->bZ = false;
	Look.Modifiers.Add(InvertY);

	PlayerMappingContext->MapKey(JumpAction, EKeys::SpaceBar);
	PlayerMappingContext->MapKey(SprintAction, EKeys::LeftShift);
	PlayerMappingContext->MapKey(UseAction, EKeys::LeftMouseButton);
	PlayerMappingContext->MapKey(GrabAction, EKeys::RightMouseButton);
	PlayerMappingContext->MapKey(ReleaseAction, EKeys::A);
	PlayerMappingContext->MapKey(BuildModeAction, EKeys::B);
}

void ASFPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	CreateDefaultInputs();

	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		Subsystem->AddMappingContext(PlayerMappingContext, MappingPriority);
	}

	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(InputComponent);
	if (!Input)
	{
		return;
	}

	Input->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ASFPlayerController::HandleMove);
	Input->BindAction(LookAction, ETriggerEvent::Triggered, this, &ASFPlayerController::HandleLook);

	Input->BindAction(JumpAction, ETriggerEvent::Started, this, &ASFPlayerController::HandleJumpStarted);
	Input->BindAction(JumpAction, ETriggerEvent::Completed, this, &ASFPlayerController::HandleJumpStopped);
	Input->BindAction(JumpAction, ETriggerEvent::Canceled, this, &ASFPlayerController::HandleJumpStopped);

	Input->BindAction(SprintAction, ETriggerEvent::Started, this, &ASFPlayerController::HandleSprintStarted);
	Input->BindAction(SprintAction, ETriggerEvent::Completed, this, &ASFPlayerController::HandleSprintStopped);
	Input->BindAction(SprintAction, ETriggerEvent::Canceled, this, &ASFPlayerController::HandleSprintStopped);

	Input->BindAction(UseAction, ETriggerEvent::Started, this, &ASFPlayerController::HandleUse);

	Input->BindAction(GrabAction, ETriggerEvent::Started, this, &ASFPlayerController::HandleGrabStarted);
	Input->BindAction(GrabAction, ETriggerEvent::Completed, this, &ASFPlayerController::HandleGrabCompleted);
	Input->BindAction(GrabAction, ETriggerEvent::Canceled, this, &ASFPlayerController::HandleGrabCanceled);

	Input->BindAction(ReleaseAction, ETriggerEvent::Started, this, &ASFPlayerController::HandleReleaseStarted);
	Input->BindAction(ReleaseAction, ETriggerEvent::Completed, this, &ASFPlayerController::HandleReleaseCompleted);
	Input->BindAction(ReleaseAction, ETriggerEvent::Canceled, this, &ASFPlayerController::HandleReleaseCanceled);

	Input->BindAction(BuildModeAction, ETriggerEvent::Started, this, &ASFPlayerController::RequestBuildModeCycle);
}

void ASFPlayerController::HandleMove(const FInputActionValue& Value)
{
	if (ASFCharacter* SFCharacter = GetSFCharacter())
	{
		SFCharacter->MoveInput(Value.Get<FVector2D>());
	}
}

void ASFPlayerController::HandleLook(const FInputActionValue& Value)
{
	if (ASFCharacter* SFCharacter = GetSFCharacter())
	{
		SFCharacter->LookInput(Value.Get<FVector2D>() * MouseSensitivity);
	}
}

void ASFPlayerController::HandleJumpStarted()
{
	if (ASFCharacter* SFCharacter = GetSFCharacter())
	{
		SFCharacter->Jump();
	}
}

void ASFPlayerController::HandleJumpStopped()
{
	if (ASFCharacter* SFCharacter = GetSFCharacter())
	{
		SFCharacter->StopJumping();
	}
}

void ASFPlayerController::HandleSprintStarted()
{
	if (ASFCharacter* SFCharacter = GetSFCharacter())
	{
		SFCharacter->SetSprinting(true);
	}
}

void ASFPlayerController::HandleSprintStopped()
{
	if (ASFCharacter* SFCharacter = GetSFCharacter())
	{
		SFCharacter->SetSprinting(false);
	}
}

void ASFPlayerController::HandleUse()
{
	if (ASFCharacter* SFCharacter = GetSFCharacter())
	{
		SFCharacter->PrimaryUse();
	}
}

void ASFPlayerController::HandleGrabStarted()
{
	if (ASFCharacter* SFCharacter = GetSFCharacter())
	{
		SFCharacter->StartGrabInput();
	}
}

void ASFPlayerController::HandleGrabCompleted()
{
	if (ASFCharacter* SFCharacter = GetSFCharacter())
	{
		SFCharacter->StopGrabInput();
	}
}

void ASFPlayerController::HandleGrabCanceled()
{
	if (ASFCharacter* SFCharacter = GetSFCharacter())
	{
		SFCharacter->CancelGrabInput();
	}
}

void ASFPlayerController::HandleReleaseStarted()
{
	if (ASFCharacter* SFCharacter = GetSFCharacter())
	{
		SFCharacter->StartReleaseInput();
	}
}

void ASFPlayerController::HandleReleaseCompleted()
{
	if (ASFCharacter* SFCharacter = GetSFCharacter())
	{
		SFCharacter->StopReleaseInput();
	}
}

void ASFPlayerController::HandleReleaseCanceled()
{
	if (ASFCharacter* SFCharacter = GetSFCharacter())
	{
		SFCharacter->CancelReleaseInput();
	}
}
