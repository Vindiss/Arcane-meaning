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
 * Un étage masqué ne coûte plus rien à l'affichage : décor, lumières, cœurs, machines et objets posés disparaissent,
 * et les cœurs cessent leur animation. Les collisions et le travail des machines continuent.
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

	/** Masque ce qui est entré dans l'étage masqué et réaffiche ce qui en est sorti. */
	void HideContents();

	/** Réaffiche les objets, cœurs et machines de l'étage. */
	void ShowContents();

	UPROPERTY(VisibleAnywhere, Category = "Floor")
	TObjectPtr<UBoxComponent> Bounds;

	UPROPERTY(VisibleAnywhere, Category = "Floor")
	TObjectPtr<UBoxComponent> ViewZone;

	UPROPERTY(VisibleAnywhere, Category = "Floor")
	TObjectPtr<UBoxComponent> ShaftViewZone;

	/** Décor trouvé dans Bounds au début de la partie. */
	TArray<TWeakObjectPtr<AActor>> Scenery;

	/** Objets, cœurs et machines masqués avec l'étage ; ils reviennent avec lui, ou seuls s'ils en sortent. */
	TArray<TWeakObjectPtr<AActor>> HiddenContents;

	/** Temps avant la prochaine recherche d'objets arrivés dans l'étage masqué. */
	float UntilContentsCheck = 0.f;

	bool bShown = true;
};
