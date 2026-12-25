// Fond animé de l'écran de chargement : brume légère, runes fantômes et poussières (mise en page dans WBP_LoadingBackground).
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SFLoadingBackgroundWidget.generated.h"

class UCanvasPanel;
class UImage;
class UTextBlock;
class UTexture2D;

/**
 * Widgets attendus dans le Blueprint (tous facultatifs) :
 * BrumeA, BrumeB (Images), RunesFantomes, Poussieres (CanvasPanel plein écran, vides : remplis par le C++).
 * Toutes les positions et tailles sont exprimées pour un écran de 1920 x 1080.
 */
UCLASS()
class SPELLFORGE_API USFLoadingBackgroundWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// --- Brume ---

	/** Amplitude de la dérive de la brume (pixels). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chargement|Brume")
	FVector2D MistDrift = FVector2D(320.f, 180.f);

	/** Durée d'un aller-retour de la brume (secondes). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chargement|Brume", meta = (ClampMin = "0.1"))
	float MistPeriodSeconds = 6.f;

	// --- Runes fantômes ---

	/** Nombre de runes réparties sur le fond. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chargement|Runes", meta = (ClampMin = "0"))
	int32 RuneCount = 22;

	/** Police des runes (doit contenir la sous-police runique). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chargement|Runes")
	FSlateFontInfo RuneFont;

	/** Runes tirées au hasard. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chargement|Runes")
	FString RuneGlyphs = TEXT("\u16A0\u16A2\u16A6\u16A8\u16B1\u16B2\u16B7\u16B9\u16BA\u16BE\u16C1\u16C3\u16C7\u16C8\u16C9\u16CA\u16CF\u16D2\u16D6\u16D7\u16DA\u16DC\u16DE\u16DF");

	/** Taille de police la plus petite et la plus grande. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chargement|Runes")
	FIntPoint RuneFontSizes = FIntPoint(36, 72);

	/** Inclinaison maximale d'une rune (degrés). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chargement|Runes")
	float RuneMaxTilt = 20.f;

	/** Couleur des runes (son alpha est l'opacité maximale). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chargement|Runes")
	FLinearColor RuneColor = FLinearColor(0.552f, 0.402f, 1.f, 0.9f);

	/** Texture du halo derrière chaque rune. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chargement|Runes")
	TObjectPtr<UTexture2D> HaloTexture;

	/** Couleur du halo (son alpha est l'opacité maximale). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chargement|Runes")
	FLinearColor HaloColor = FLinearColor(0.188f, 0.102f, 0.791f, 0.6f);

	/** Taille du halo par rapport à la taille de police. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chargement|Runes")
	float HaloScale = 3.2f;

	/** Durée d'un cycle complet d'une rune (secondes). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chargement|Runes", meta = (ClampMin = "0.1"))
	float RuneCycleSeconds = 6.f;

	/** Part du cycle pendant laquelle la rune est visible (0 à 1). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chargement|Runes", meta = (ClampMin = "0.05", ClampMax = "1"))
	float RuneVisiblePortion = 0.55f;

	/** Montée d'une rune pendant un cycle complet (pixels). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chargement|Runes")
	float RuneRise = 39.f;

	/** Écart minimal entre deux runes (pixels). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chargement|Runes")
	float RuneSpacing = 165.f;

	/** Centre du cercle d'invocation, à laisser libre. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chargement|Runes")
	FVector2D CircleCenter = FVector2D(960.f, 438.f);

	/** Rayon sans rune autour du cercle. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chargement|Runes")
	float CircleClearRadius = 450.f;

	/** Rectangle des titres, à laisser libre (X, Y = coin haut gauche ; Z, W = coin bas droit). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chargement|Runes")
	FVector4 TitleClearArea = FVector4(510.f, 765.f, 1410.f, 1080.f);

	// --- Poussières ---

	/** Nombre de poussières lumineuses. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chargement|Poussières", meta = (ClampMin = "0"))
	int32 MoteCount = 170;

	/** Texture d'une poussière. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chargement|Poussières")
	TObjectPtr<UTexture2D> MoteTexture;

	/** Couleurs tirées au hasard. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chargement|Poussières")
	TArray<FLinearColor> MoteColors;

	/** Taille la plus petite et la plus grande d'une poussière (pixels, halo compris). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chargement|Poussières")
	FVector2D MoteSizes = FVector2D(9.f, 24.f);

	/** Durée d'une montée (secondes). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chargement|Poussières", meta = (ClampMin = "0.1"))
	float MoteCycleSeconds = 6.f;

	/** Hauteur parcourue pendant une montée (pixels). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chargement|Poussières")
	float MoteRise = 270.f;

	/** Balancement latéral (pixels). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chargement|Poussières")
	float MoteSway = 21.f;

protected:
	/** Event : crée les runes et les poussières quand le widget est initialisé. */
	virtual void NativeOnInitialized() override;

	/** Event : fait dériver la brume, apparaître les runes et monter les poussières. */
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	/** Crée les runes fantômes et leur halo à des places libres. */
	void BuildRunes();

	/** Crée les poussières lumineuses. */
	void BuildMotes();

	/** Ajoute un widget à un canvas, centré sur une position de l'écran 1920 x 1080. */
	void Place(UCanvasPanel* Canvas, UWidget* Widget, const FVector2D& Position, const FVector2D& Size) const;

	/** Indique si une rune peut être placée à cette position. */
	bool IsRuneSpotFree(const FVector2D& Position, const TArray<FVector2D>& Used) const;

	/** Tire une rune au hasard. */
	FText RandomRune() const;

	/** Anime la dérive d'une couche de brume. */
	void DriftMist(FName Name, float Direction, float Phase);

	/** Textes des runes. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> Runes;

	/** Halos des runes, dans le même ordre. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UImage>> Halos;

	/** Images des poussières. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UImage>> Motes;

	/** Phase de départ et vitesse de chaque poussière (X = phase, Y = vitesse). */
	TArray<FVector2D> MoteTiming;

	/** Numéro du cycle en cours de chaque rune, pour changer de glyphe entre deux apparitions. */
	TArray<int32> RuneCycles;

	/** Temps écoulé depuis l'affichage. */
	float Elapsed = 0.f;
};
