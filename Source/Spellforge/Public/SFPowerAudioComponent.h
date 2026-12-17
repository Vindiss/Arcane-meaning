// Sons d'une construction qu'on allume : allumage, extinction et boucle tant qu'elle reste allumée.
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "SFPowerAudioComponent.generated.h"

class UAudioComponent;
class USoundAttenuation;
class USoundBase;

UCLASS(ClassGroup = (Audio), meta = (BlueprintSpawnableComponent))
class SPELLFORGE_API USFPowerAudioComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USFPowerAudioComponent();

	/** Son joué à l'allumage. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio")
	TObjectPtr<USoundBase> OnSound;

	/** Son joué à l'extinction. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio")
	TObjectPtr<USoundBase> OffSound;

	/** Son en boucle tant que la construction est allumée. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio")
	TObjectPtr<USoundBase> LoopSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio")
	TObjectPtr<USoundAttenuation> Attenuation;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio", meta = (ClampMin = "0"))
	float Volume = 0.7f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio", meta = (ClampMin = "0"))
	float LoopVolume = 0.5f;

	/** Event : suit l'état de la construction. */
	virtual void TickComponent(float DeltaTime, ELevelTick TickType,
		FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> Loop;

	bool bStarted = false;
	bool bWasActive = false;
};
