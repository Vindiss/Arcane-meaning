// Signal lumineux près du parchemin : s'allume à chaque nouveau déblocage, s'éteint quand le joueur entre en boutique.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SFShopUnlockSignal.generated.h"

class UBoxComponent;
class UPointLightComponent;
class UPrimitiveComponent;
class UStaticMeshComponent;
struct FHitResult;

UCLASS()
class SPELLFORGE_API ASFShopUnlockSignal : public AActor
{
	GENERATED_BODY()

public:
	/** Crée le support (mesh à renseigner), la lumière et la zone d'acquittement. */
	ASFShopUnlockSignal();

	/** Intensité de la lumière quand le signal est allumé. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Signal")
	float LitIntensity = 2500.f;

	/** Vrai tant qu'un nouvel article attend la visite du joueur. */
	UFUNCTION(BlueprintPure, Category = "Signal")
	bool IsLit() const { return bLit; }

protected:
	/** Event : écoute les déblocages d'emplacements. */
	virtual void BeginPlay() override;

	/** Event : se désabonne des déblocages. */
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/** Event : un emplacement vient d'être débloqué ; allume le signal. */
	UFUNCTION()
	void OnSlotUnlocked(FName SlotId);

	/** Event : le joueur entre dans la zone d'acquittement (porte de la boutique) ; éteint le signal. */
	UFUNCTION()
	void OnAckBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	/** Allume ou éteint la lumière. */
	void SetLit(bool bInLit);

	/** Support du signal. */
	UPROPERTY(VisibleAnywhere, Category = "Signal")
	TObjectPtr<UStaticMeshComponent> Body;

	/** Lumière du signal. */
	UPROPERTY(VisibleAnywhere, Category = "Signal")
	TObjectPtr<UPointLightComponent> Light;

	/** Zone à placer sur l'entrée de la boutique. */
	UPROPERTY(VisibleAnywhere, Category = "Signal")
	TObjectPtr<UBoxComponent> AckVolume;

	/** État du signal. */
	bool bLit = false;
};
