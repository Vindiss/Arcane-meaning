// Parchemin-boutique (ancienne logique de BP_MagicShop).
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Engine/HitResult.h"
#include "SFMagicShop.generated.h"

class AActor;
class UAnimationAsset;
class UPrimitiveComponent;

class ASFCharacter;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FSFOnFirstInteract);

UCLASS()
class SPELLFORGE_API ASFMagicShop : public AActor
{
	GENERATED_BODY()

public:
	/** Active le Tick. */
	ASFMagicShop();

	/** Vrai quand le parchemin est ouvert. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Shop")
	bool bOpen = false;

	/** Vrai après la première interaction (touche F). */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Shop")
	bool bUnlocked = false;

	/** Animation d'ouverture du parchemin. */
	UPROPERTY(EditAnywhere, Category = "Shop")
	TObjectPtr<UAnimationAsset> ScrollAnimation;

	/** Première interaction du joueur avec le parchemin. */
	UPROPERTY(BlueprintAssignable)
	FSFOnFirstInteract OnFirstInteract;

	/** Event : referme le parchemin après l'ouverture de la porte. */
	UFUNCTION(BlueprintCallable, Category = "Shop")
	void CloseScrollAfterDoor();

	/** Event : interaction F et orientation vers le joueur. */
	virtual void Tick(float DeltaSeconds) override;

protected:
	/** Event : fige le parchemin fermé et branche la zone. */
	virtual void BeginPlay() override;

private:
	/** Event : joue la fermeture du parchemin. */
	void CloseScroll();

	/** Event : joue l'ouverture du parchemin. */
	void RevealScroll();

	/** Event : le joueur approche. */
	UFUNCTION()
	void OnSphereBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	/** Event : le joueur s'éloigne. */
	UFUNCTION()
	void OnSphereEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex);

	/** Joueur présent dans la zone. */
	UPROPERTY(Transient)
	TObjectPtr<ASFCharacter> Player;

	/** Vrai quand le joueur peut déclencher la première interaction. */
	bool bPlayerInRange = false;

	/** Vrai tant que le parchemin reste ouvert en permanence. */
	bool bKeepOpen = false;
};
