// SpellForge - effet écran de brûlure (sf-08).

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UI/SFUITypes.h"
#include "SFBurnOverlayWidget.generated.h"

/** Voile orangé sur les bords de l'écran, dessiné en C++ (aucun asset nécessaire). */
UCLASS()
class SPELLFORGE_API USFBurnOverlayWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/**
	 * Fixe l'intensité affichée.
	 * @param Level  None masque le widget.
	 */
	void SetBurnLevel(ESFBurnLevel Level);

	/** Couleur du voile. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Feedback")
	FLinearColor BurnColor = FLinearColor(1.f, 0.18f, 0.f);

	/** Opacité au bord, au contact. */
	// TODO-DESIGN : valeur provisoire
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Feedback")
	float ContactOpacity = 0.3f;

	/** Opacité au bord, en marchant sur la source. */
	// TODO-DESIGN : valeur provisoire
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Feedback")
	float StandingOpacity = 0.75f;

	/** Épaisseur du voile au contact, en fraction de l'écran. */
	// TODO-DESIGN : valeur provisoire
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Feedback")
	float ContactThickness = 0.12f;

	/** Épaisseur du voile en marchant sur la source, en fraction de l'écran. */
	// TODO-DESIGN : valeur provisoire
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Feedback")
	float StandingThickness = 0.25f;

protected:
	/**
	 * Dessine un dégradé sur les quatre bords. Appelée par Slate à chaque image.
	 * @param Args               Contexte de dessin Slate.
	 * @param AllottedGeometry   Zone occupée par le widget.
	 * @param MyCullingRect      Rectangle de découpe.
	 * @param OutDrawElements    Liste qui reçoit les éléments dessinés.
	 * @param LayerId            Couche de départ.
	 * @param InWidgetStyle      Style hérité du parent.
	 * @param bParentEnabled     true si le parent est actif.
	 * @return Dernière couche utilisée.
	 */
	virtual int32 NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

private:
	/** Intensité affichée. */
	ESFBurnLevel BurnLevel = ESFBurnLevel::None;
};
