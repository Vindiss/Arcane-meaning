// Écran de chargement « cercle d'invocation » : affichage seul (mise en page dans WBP_LoadingScreen).
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SFLoadingWidget.generated.h"

/**
 * Widgets attendus dans le Blueprint (tous facultatifs) :
 * CercleExterieur, CercleRunes (panneau de TextBlocks), Sceau, Coeur, Anneau (Image avec M_LoadingRing),
 * Eclat, TitreText, StatutText.
 */
UCLASS()
class SPELLFORGE_API USFLoadingWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Vitesse du cercle extérieur (degrés par seconde). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chargement|Animation")
	float OuterDegreesPerSecond = 25.f;

	/** Vitesse de la couronne de runes (degrés par seconde). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chargement|Animation")
	float RunesDegreesPerSecond = -40.f;

	/** Vitesse du sceau central (degrés par seconde). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chargement|Animation")
	float SealDegreesPerSecond = 60.f;

	/** Vitesse de la pulsation du cœur. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chargement|Animation")
	float PulseSpeed = 4.f;

	/** Délai entre deux changements de rune dans la couronne (secondes, 0 = fixes). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chargement|Animation")
	float RuneChangeSeconds = 0.12f;

	/** Angle ajouté à chaque rune de la couronne (0 = pied vers le centre, 180 = tête vers le centre). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chargement|Animation")
	float RuneAngleOffset = 0.f;

	/** Runes tirées au hasard. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chargement|Animation")
	FString RuneGlyphs = TEXT("\u16A0\u16A2\u16A6\u16A8\u16B1\u16B2\u16B7\u16B9\u16BA\u16BE\u16C1\u16C3\u16C7\u16C8\u16C9\u16CA\u16CF\u16D2\u16D6\u16D7\u16DA\u16DC\u16DE\u16DF");

	/** Durée d'affichage minimale de l'écran (secondes). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chargement|Durées")
	float MinDisplaySeconds = 2.f;

	/** Durée du fondu d'entrée (secondes). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chargement|Durées")
	float FadeInSeconds = 0.25f;

	/** Durée du fondu de sortie (secondes). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chargement|Durées")
	float FadeOutSeconds = 0.5f;

	/** Texte affiché sous le nom de la destination. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chargement|Textes")
	FText StatusText = NSLOCTEXT("SFLoading", "Status", "INVOCATION EN COURS…");

	/** Affiche le nom de la destination et le texte d'état. */
	void Setup(const FText& Title);

	/** Remplit l'anneau (0 à 1). */
	void SetProgress(float Progress);

	/** Règle l'opacité de l'écran et la force de l'éclat de fin (0 à 1). */
	void SetFade(float Opacity, float Burst);

	/** Event Blueprint : l'écran apparaît (sons, effets). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Chargement")
	void OnLoadingStarted();

	/** Event Blueprint : le niveau est prêt, l'écran s'efface (sons, effets). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Chargement")
	void OnLoadingFinished();

protected:
	/** Event : fait tourner les cercles, pulser le cœur et changer les runes. */
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	/** Oriente chaque rune de la couronne par rapport au centre. */
	void OrientRunes();

	/** Fait tourner le widget nommé. */
	void Spin(FName Name, float Degrees);

	/** Temps écoulé, pour la pulsation. */
	float Elapsed = 0.f;

	/** Temps depuis le dernier changement de rune. */
	float SinceRune = 0.f;
};
