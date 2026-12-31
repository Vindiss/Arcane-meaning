// Prototype : rune de rebond, projette tout ce qui la touche dans son axe.
#pragma once

#include "CoreMinimal.h"
#include "SFBuildBase.h"
#include "SFBounceRune.generated.h"

class UPrimitiveComponent;
class USoundAttenuation;
class USoundBase;

UCLASS()
class SPELLFORGE_API ASFBounceRune : public ASFBuildBase
{
	GENERATED_BODY()

public:
	ASFBounceRune();

	/** Vitesse donnée dans l'axe de la rune (cm/s). 700 fait monter à 2,5 m. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rune", meta = (ClampMin = "0"))
	float BounceSpeed = 750.f;

	/** Part de la vitesse gardée le long de la rune : l'élan de l'objet continue. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rune", meta = (ClampMin = "0", ClampMax = "1"))
	float KeptSpeed = 0.9f;

	/** Son du rebond. */
	UPROPERTY(EditAnywhere, Category = "Rune|Audio")
	TObjectPtr<USoundBase> BounceSound;

	/** Atténuation du son. */
	UPROPERTY(EditAnywhere, Category = "Rune|Audio")
	TObjectPtr<USoundAttenuation> SoundAttenuation;

	/** Event : fait rebondir ce qui touche la zone « BounceZone ». */
	virtual void Tick(float DeltaSeconds) override;

protected:
	/** Event : retrouve la zone de rebond. */
	virtual void BeginPlay() override;

private:
	/** Zone de rebond, composant « BounceZone » du Blueprint. */
	UPROPERTY(Transient)
	TObjectPtr<UPrimitiveComponent> Trigger;
};
