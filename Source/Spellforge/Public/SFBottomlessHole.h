// Trou sans fond : détruit les minerais et lingots, renvoie les autres objets à un point choisi dans l'éditeur.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SFBottomlessHole.generated.h"

class UArrowComponent;
class UPrimitiveComponent;
class USoundBase;

/**
 * Parent du Blueprint Bottomless_hole. Le composant « Cube » du Blueprint sert de zone de détection.
 * Un minerai ou un lingot qui y tombe est détruit ; tout autre objet (ou le joueur) est téléporté
 * au composant TeleportTarget, que l'on déplace à la main dans l'éditeur.
 */
UCLASS()
class SPELLFORGE_API ASFBottomlessHole : public AActor
{
	GENERATED_BODY()

public:
	ASFBottomlessHole();

	/** Point où les objets sont renvoyés : à déplacer dans la vue de l'éditeur. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bottomless Hole")
	TObjectPtr<UArrowComponent> TeleportTarget;

	/** Son joué quand un minerai ou un lingot est détruit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bottomless Hole")
	TObjectPtr<USoundBase> DestroySound;

	/** Nom du composant du Blueprint qui détecte les objets qui tombent. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bottomless Hole")
	FName DetectorName = TEXT("Cube");

protected:
	/** Event : branche la détection sur le composant du Blueprint. */
	virtual void BeginPlay() override;

private:
	/** Event : un acteur entre dans la zone. */
	UFUNCTION()
	void OnDetectorOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);
};
