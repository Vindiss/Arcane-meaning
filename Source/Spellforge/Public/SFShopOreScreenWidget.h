// Écran de la trémie (chaudron) : fournit la liste des ressources à livrer ; la mise en page est dans le Blueprint enfant.
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SFShopOreScreenWidget.generated.h"

/** Une ligne de la liste : un article à débloquer et la progression de sa livraison. */
USTRUCT(BlueprintType)
struct FSFShopObjectiveEntry
{
	GENERATED_BODY()

	/** Identifiant de l'emplacement de l'article. */
	UPROPERTY(BlueprintReadOnly, Category = "Shop")
	FName SlotId;

	/** Nom de l'article à débloquer. */
	UPROPERTY(BlueprintReadOnly, Category = "Shop")
	FText ItemName;

	/** Type de minerai demandé. */
	UPROPERTY(BlueprintReadOnly, Category = "Shop")
	FName OreType;

	/** Quantité cumulée à livrer. */
	UPROPERTY(BlueprintReadOnly, Category = "Shop")
	int32 Required = 0;

	/** Quantité cumulée déjà livrée pour ce type de minerai. */
	UPROPERTY(BlueprintReadOnly, Category = "Shop")
	int32 Delivered = 0;

	/** Vrai si l'article est déjà débloqué. */
	UPROPERTY(BlueprintReadOnly, Category = "Shop")
	bool bUnlocked = false;
};

UCLASS(Abstract)
class SPELLFORGE_API USFShopOreScreenWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Rassemble les objectifs de tous les emplacements de la boutique, triés par type de minerai puis quantité. */
	UFUNCTION(BlueprintCallable, Category = "Shop")
	TArray<FSFShopObjectiveEntry> GetObjectiveEntries() const;

	/** Effet d'affichage : la liste vient de changer, le widget doit se redessiner (aucune logique ici). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Shop")
	void OnEntriesRefreshed(const TArray<FSFShopObjectiveEntry>& Entries);

protected:
	/** Event : affiche la liste et écoute les livraisons et déblocages. */
	virtual void NativeConstruct() override;

	/** Event : se désabonne des livraisons et déblocages. */
	virtual void NativeDestruct() override;

private:
	/** Event : des minerais viennent d'être livrés. */
	UFUNCTION()
	void HandleOreDelivered(FName OreType, int32 TotalForType);

	/** Event : un article vient d'être débloqué. */
	UFUNCTION()
	void HandleSlotUnlocked(FName SlotId);

	/** Recalcule la liste et prévient le Blueprint. */
	void Refresh();
};
