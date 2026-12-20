// Ligne de l'écran du chaudron : un article à débloquer, son minerai et la progression de livraison.
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SFShopOreScreenWidget.h"
#include "SFShopOreEntryWidget.generated.h"

class UProgressBar;
class UTextBlock;

UCLASS(Abstract)
class SPELLFORGE_API USFShopOreEntryWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Remplit la ligne : nom de l'article, minerai, progression « livré / requis » et barre. */
	UFUNCTION(BlueprintCallable, Category = "Shop")
	void SetEntry(const FSFShopObjectiveEntry& Entry);

	/** Couleur de la barre tant que l'objectif n'est pas atteint. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop|Style")
	FLinearColor PendingColor = FLinearColor(0.55f, 0.35f, 1.f, 1.f);

	/** Couleur de la barre quand l'objectif est atteint. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop|Style")
	FLinearColor CompleteColor = FLinearColor(0.25f, 0.85f, 0.5f, 1.f);

	/** Effet d'affichage : la ligne vient d'être remplie ; bComplete vaut vrai si l'objectif est atteint (aucune logique ici). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Shop")
	void OnEntryApplied(bool bComplete);

protected:
	/** Nom de l'article à débloquer (widget TextBlock nommé ItemNameText). */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ItemNameText;

	/** Nom du minerai demandé (TextBlock nommé OreNameText). */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> OreNameText;

	/** Pureté minimale demandée (TextBlock nommé PurityText ; masqué si aucune pureté n'est exigée). */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> PurityText;

	/** Texte « livré / requis » (TextBlock nommé ProgressText). */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ProgressText;

	/** Barre de progression (ProgressBar nommée ProgressBar). */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> ProgressBar;
};
