// SpellForge - fonctions utilitaires partagées par les classes joueur (sf-02).

#include "Player/SFPlayerStatics.h"

#include "Core/SFProgressionSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

float SFPlayer::ValueForLevel(const TArray<float>& ValuesByLevel, int32 Level, float Fallback)
{
	if (ValuesByLevel.IsEmpty())
	{
		return Fallback;
	}
	return ValuesByLevel[FMath::Clamp(Level, 0, ValuesByLevel.Num() - 1)];
}

int32 SFPlayer::GetUpgradeLevel(const UObject* Context, const FGameplayTag& UpgradeTag)
{
	const UWorld* World = Context ? Context->GetWorld() : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	const USFProgressionSubsystem* Progression = GameInstance ? GameInstance->GetSubsystem<USFProgressionSubsystem>() : nullptr;
	return Progression ? Progression->GetUpgradeLevel(UpgradeTag) : 0;
}

void SFPlayer::GetViewPoint(const APawn* Pawn, FVector& OutLocation, FRotator& OutRotation)
{
	if (const APlayerController* PlayerController = Cast<APlayerController>(Pawn->GetController()))
	{
		PlayerController->GetPlayerViewPoint(OutLocation, OutRotation);
		return;
	}
	Pawn->GetActorEyesViewPoint(OutLocation, OutRotation);
}

bool SFPlayer::TraceFromView(const APawn* Pawn, float Range, ECollisionChannel Channel, const AActor* IgnoredActor, FHitResult& OutHit)
{
	OutHit = FHitResult();
	if (!Pawn || !Pawn->GetWorld())
	{
		return false;
	}

	FVector Start;
	FRotator Rotation;
	GetViewPoint(Pawn, Start, Rotation);

	FCollisionQueryParams Params(SCENE_QUERY_STAT(SFPlayerTrace), /*bTraceComplex*/ false, Pawn);
	if (IgnoredActor)
	{
		Params.AddIgnoredActor(IgnoredActor);
	}
	return Pawn->GetWorld()->LineTraceSingleByChannel(OutHit, Start, Start + Rotation.Vector() * Range, Channel, Params);
}
