// Étage de la mine : n'affiche son décor que lorsque le joueur peut le voir.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SFMineFloor.generated.h"

class UBoxComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSFOnFloorShownChanged, bool, bShown);

/**
 * Bounds contient le décor de l'étage. ViewZone et ShaftViewZone sont les endroits d'où on le voit :
 * tant que le joueur est dans l'une d'elles, il reste affiché. Là où les zones de deux étages se
 * chevauchent (milieu de la spirale), les deux sont affichés.
 * Seul l'affichage change : les collisions, les objets et les machines continuent de fonctionner.
 */
UCLASS()
class SPELLFORGE_API ASFMineFloor : public AActor
{
	GENERATED_BODY()

public:
	ASFMineFloor();

	/** Numéro de l'étage (0 = le plus haut). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Floor")
	int32 FloorIndex = 0;

	/** Distance sous laquelle un portail ouvert vers cet étage le garde affiché. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Floor", meta = (ClampMin = "0"))
	float PortalViewDistance = 2500.f;

	UPROPERTY(BlueprintAssignable, Category = "Floor")
	FSFOnFloorShownChanged OnShownChanged;

	UFUNCTION(BlueprintPure, Category = "Floor")
	bool IsShown() const { return bShown; }

	UFUNCTION(BlueprintPure, Category = "Floor")
	bool ContainsLocation(const FVector& Location) const;

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

private:
	bool ShouldBeShown() const;
	void SetShown(bool bNewShown);

	UPROPERTY(VisibleAnywhere, Category = "Floor")
	TObjectPtr<UBoxComponent> Bounds;

	UPROPERTY(VisibleAnywhere, Category = "Floor")
	TObjectPtr<UBoxComponent> ViewZone;

	UPROPERTY(VisibleAnywhere, Category = "Floor")
	TObjectPtr<UBoxComponent> ShaftViewZone;

	/** Décor trouvé dans Bounds au début de la partie. */
	TArray<TWeakObjectPtr<AActor>> Scenery;

	bool bShown = true;
};
