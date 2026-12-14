// Fenêtre de la boutique (ancienne logique de WBP_Shop).
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Templates/SubclassOf.h"
#include "SFShopWidget.generated.h"

class UUserWidget;

UCLASS()
class SPELLFORGE_API USFShopWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Widget de la liste des artéfacts. */
	UPROPERTY(EditAnywhere, Category = "Shop")
	TSubclassOf<UUserWidget> ArtefactListClass;

	/** Widget de la liste des améliorations. */
	UPROPERTY(EditAnywhere, Category = "Shop")
	TSubclassOf<UUserWidget> UpgradeListClass;

protected:
	/** Event : affiche la souris, crée les listes et branche les boutons. */
	virtual void NativeConstruct() override;

private:
	/** Event : onglet artéfacts. */
	UFUNCTION()
	void OnArtefactClicked();

	/** Event : onglet améliorations. */
	UFUNCTION()
	void OnUpgradeClicked();

	/** Event : quitte la boutique. */
	UFUNCTION()
	void OnQuitClicked();

	/** Retire une liste de l'écran et vide ses lignes. */
	void CloseList(UUserWidget* List, const TCHAR* BoxName) const;

	/** Liste des artéfacts. */
	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> ArtefactList;

	/** Liste des améliorations. */
	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> UpgradeList;
};
