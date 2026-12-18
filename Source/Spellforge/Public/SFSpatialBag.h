// Sac spatial : range et ressort des objets (ancienne logique de BP_SpatialBag).
#pragma once

#include "CoreMinimal.h"
#include "SFToolBase.h"
#include "SFSpatialBag.generated.h"

class ASFItemBase;

class ASFCharacter;
class UMaterialInterface;

UCLASS()
class SPELLFORGE_API ASFSpatialBag : public ASFToolBase
{
	GENERATED_BODY()

public:
	/** Nombre maximal d'objets rangés. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bag")
	int32 InventorySize = 0;

	/** Matériau de la spirale ouverte au rangement et à la sortie d'un objet. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bag|VFX")
	TObjectPtr<UMaterialInterface> RiftMaterial;

	/** Durée de la spirale (s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bag|VFX", meta = (ClampMin = "0.1"))
	float RiftDuration = 0.9f;

	/** Objets actuellement rangés. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Bag")
	TArray<TObjectPtr<ASFItemBase>> StoredItems;

	/** Objet en cours de sortie. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Bag")
	TObjectPtr<ASFItemBase> ReleasingItem;

protected:
	/** Sort le dernier objet rangé devant le joueur. */
	virtual void PrimaryUse() override;

	/** Range l'objet visé dans le sac. */
	virtual void SecondaryUse() override;

private:
	/** Cherche un emplacement libre devant le joueur pour ReleasingItem. */
	bool FindReleaseSpot(const ASFCharacter* Player, FVector& OutLocation) const;

	/** Ouvre une spirale à l'emplacement de l'objet, à sa taille. */
	void SpawnRift(const ASFItemBase* Item, float SpinDirection) const;
};
