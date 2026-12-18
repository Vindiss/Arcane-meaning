// Ligne de sortie de la boutique : une sphère non payée qui la franchit disparaît dans un éclair.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SFShopBoundary.generated.h"

class UBoxComponent;
class UPrimitiveComponent;
struct FHitResult;

UCLASS()
class SPELLFORGE_API ASFShopBoundary : public AActor
{
	GENERATED_BODY()

public:
	/** Crée le volume de la ligne rouge (à étirer sur la largeur de la sortie). */
	ASFShopBoundary();

protected:
	/** Event : branche la détection des sphères. */
	virtual void BeginPlay() override;

private:
	/** Event : une sphère franchit la ligne ; si elle n'est pas payée, elle disparaît avec un éclair. */
	UFUNCTION()
	void OnLineBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	/** Volume de la ligne de sortie. */
	UPROPERTY(VisibleAnywhere, Category = "Shop")
	TObjectPtr<UBoxComponent> Line;
};
