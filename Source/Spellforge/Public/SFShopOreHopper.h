// Trémie magique : reçoit les minerais des objectifs de livraison qui débloquent les articles de la boutique.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SFShopOreHopper.generated.h"

class UBoxComponent;
class UNiagaraSystem;
class UPrimitiveComponent;
class USoundBase;
class UStaticMeshComponent;
struct FHitResult;

UCLASS()
class SPELLFORGE_API ASFShopOreHopper : public AActor
{
	GENERATED_BODY()

public:
	/** Crée le meuble (mesh à renseigner) et le volume de livraison de l'entonnoir. */
	ASFShopOreHopper();

	/** Effet joué quand un minerai est avalé. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hopper")
	TObjectPtr<UNiagaraSystem> SwallowEffect;

	/** Son joué quand un minerai est avalé. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hopper")
	TObjectPtr<USoundBase> SwallowSound;

protected:
	/** Event : branche la détection des minerais dans l'entonnoir. */
	virtual void BeginPlay() override;

private:
	/** Event : un objet entre dans l'entonnoir ; un minerai est compté puis avalé. */
	UFUNCTION()
	void OnDeliveryBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	/** Meuble de la trémie. */
	UPROPERTY(VisibleAnywhere, Category = "Hopper")
	TObjectPtr<UStaticMeshComponent> Body;

	/** Volume de livraison, placé dans l'entonnoir. */
	UPROPERTY(VisibleAnywhere, Category = "Hopper")
	TObjectPtr<UBoxComponent> DeliveryVolume;
};
