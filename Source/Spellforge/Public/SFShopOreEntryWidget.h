// Ligne de l'écran du chaudron : un article à débloquer, son minerai et la progression de livraison.
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SFShopOreScreenWidget.h"
#include "SFShopOreEntryWidget.generated.h"

class UImage;
class UMaterialInstanceDynamic;
class UProgressBar;
class UTextBlock;
class UTexture2D;

/** Apparence d'un minerai à l'écran : nom affiché et icône (réglés dans WBP_ShopOreEntry). */
USTRUCT(BlueprintType)
struct FSFShopOreDisplay
{
	GENERATED_BODY()

	/** Nom affiché au joueur (par exemple « Charbon » pour le type Coal). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	FText DisplayName;

	/** Gemme affichée au centre du cercle. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	TObjectPtr<UTexture2D> Icon;
};

UCLASS(Abstract)
class SPELLFORGE_API USFShopOreEntryWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Constructeur : noms français par défaut des minerais connus. */
	USFShopOreEntryWidget(const FObjectInitializer& ObjectInitializer);

	/** Fait monter l'anneau depuis l'ancienne progression (0 à 1) jusqu'à la nouvelle ; appelé par l'écran après une livraison. */
	UFUNCTION(BlueprintCallable, Category = "Shop")
	void PlayFillFrom(float FromPercent);

	/** Nom et icône affichés pour chaque type de minerai. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop|Style")
	TMap<FName, FSFShopOreDisplay> OreDisplays;

	/** Icône utilisée quand le type de minerai n'a pas d'icône propre. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop|Style")
	TObjectPtr<UTexture2D> FallbackIcon;

	/** Texte d'une exigence remplie ({0} livré, {1} requis). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop|Style")
	FText CompletedFormat = NSLOCTEXT("SFShop", "OreDone", "{0} / {1} · offert");

	/** Durée du remplissage de l'anneau après une livraison (secondes). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop|Style", meta = (ClampMin = "0"))
	float FillSeconds = 0.8f;

	/** Nom du paramètre de progression du matériau de l'anneau. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop|Style")
	FName RingPercentParameter = TEXT("Percent");

	/** Nom du paramètre de couleur du matériau de l'anneau. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop|Style")
	FName RingColorParameter = TEXT("RingColor");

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
	/** Event : anime le remplissage de l'anneau. */
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	/** Gemme du minerai (Image nommée OreIcon). */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> OreIcon;

	/** Anneau de progression (Image nommée RingImage, avec le matériau M_UI_OreRing). */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> RingImage;

	/** Coche affichée quand l'exigence est remplie (Image nommée CheckImage). */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> CheckImage;

	/** Pastille de pureté (widget nommé PurityBadge, masqué sans pureté exigée). */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> PurityBadge;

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

private:
	/** Envoie la progression affichée au matériau de l'anneau. */
	void ApplyRing(float Percent);

	/** Matériau dynamique de l'anneau. */
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> RingMaterial;

	/** Progression réelle de l'exigence (0 à 1). */
	float TargetPercent = 0.f;

	/** Progression au début de l'animation. */
	float StartPercent = 0.f;

	/** Temps écoulé de l'animation ; négatif quand aucune animation n'est en cours. */
	float FillTime = -1.f;
};
