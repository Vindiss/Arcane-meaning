// Écran de la trémie (chaudron) : affiche l'objectif en cours (ses exigences et leur progression), rempli par le C++.
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SFShopObjectiveTypes.h"
#include "SFShopOreScreenWidget.generated.h"

class ASFShopOreHopper;
class UScrollBox;
class UTextBlock;
class USFShopOreEntryWidget;

UCLASS(Abstract)
class SPELLFORGE_API USFShopOreScreenWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Classe de la ligne à créer pour chaque exigence (WBP_ShopOreEntry, à choisir dans les Class Defaults). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	TSubclassOf<USFShopOreEntryWidget> EntryWidgetClass;

	/** Texte affiché à la place du nom d'article quand tous les objectifs sont terminés. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	FText AllDoneText = NSLOCTEXT("SFShop", "AllDone", "Tout est débloqué");

	/** Espace vertical entre deux lignes (pixels du widget). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	float RowSpacing = 14.f;

	/** Relie l'écran au chaudron qui l'affiche ; appelé par le chaudron (affiche aussitôt l'objectif en cours). */
	UFUNCTION(BlueprintCallable, Category = "Shop")
	void SetHopper(ASFShopOreHopper* InHopper);

	/** Fait défiler la liste (pixels, positif vers le bas) ; appelé par l'interaction du joueur. */
	UFUNCTION(BlueprintCallable, Category = "Shop")
	void ScrollList(float Delta);

	/** Effet d'affichage : la liste vient de changer, le widget peut se redessiner (aucune logique ici). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Shop")
	void OnEntriesRefreshed(const TArray<FSFShopObjectiveEntry>& Entries);

protected:
	/** Liste défilante qui reçoit les lignes (ScrollBox nommée EntryList dans le widget). */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UScrollBox> EntryList;

	/** Nom de l'article en cours de déblocage (TextBlock nommé CurrentItemText). */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> CurrentItemText;

	/** Event : se désabonne du chaudron. */
	virtual void NativeDestruct() override;

private:
	/** Event : l'objectif ou sa progression a changé. */
	UFUNCTION()
	void HandleObjectiveChanged();

	/** Recrée les lignes dans la ScrollBox et prévient le Blueprint. */
	void Refresh();

	/** Chaudron qui affiche cet écran. */
	TWeakObjectPtr<ASFShopOreHopper> Hopper;
};
