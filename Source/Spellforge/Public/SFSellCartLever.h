// Fill out your copyright notice in the Description page of Project Settings.
#pragma once

#include "CoreMinimal.h"
#include "SFBuildBase.h"
#include "SFSellCartLever.generated.h"

class ASFSellCart;
class USoundAttenuation;
class USoundBase;

UCLASS()
class SPELLFORGE_API ASFSellCartLever : public ASFBuildBase
{
	GENERATED_BODY()

public:
	/** Décalage vertical entre ce levier et la hauteur où le chariot de vente s'arrête quand on l'appelle. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lever")
	float CallPositionOffset = 0.f;

	/**
	 * Chariot de vente commandé. Si le chariot de vente est à l'étage du levier, le levier l'envoie vendre son chargement ;
	 * sinon il l'appelle à cet étage.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lever")
	TObjectPtr<ASFSellCart> SellCart;

	/** Inclinaison du manche au repos (pitch). */
	UPROPERTY(EditAnywhere, Category = "Lever")
	float RestPitch = 32.f;

	/** Inclinaison du manche une fois tiré. */
	UPROPERTY(EditAnywhere, Category = "Lever")
	float PulledPitch = -32.f;

	/** Durée pour tirer le levier. */
	UPROPERTY(EditAnywhere, Category = "Lever", meta = (ClampMin = "0.05"))
	float PullTime = 0.45f;

	/** Temps passé en butée avant le retour. */
	UPROPERTY(EditAnywhere, Category = "Lever", meta = (ClampMin = "0.0"))
	float HoldTime = 0.4f;

	/** Durée du retour lent au repos. */
	UPROPERTY(EditAnywhere, Category = "Lever", meta = (ClampMin = "0.05"))
	float ReturnTime = 3.5f;

	/** Son joué quand on tire le levier. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lever|Audio")
	TObjectPtr<USoundBase> PullSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lever|Audio")
	TObjectPtr<USoundAttenuation> SoundAttenuation;

	virtual void Tick(float DeltaSeconds) override;
	virtual void ToggleOnOff() override;

protected:
	virtual void BeginPlay() override;

private:
	/** Manche animé, composant « LeverHandle » du Blueprint. */
	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> LeverArm;

	/** Temps écoulé depuis que le levier a été tiré, négatif au repos. */
	float PullElapsed = -1.f;
};
