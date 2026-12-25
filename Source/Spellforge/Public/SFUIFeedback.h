// Retours audio et visuels des menus : survol, clic, apparition, rebond et éclat.
#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "SFUIFeedback.generated.h"

class UButton;
class USFUIFeedback;
class USFUIFeedbackStyle;
class USoundBase;
class UTextBlock;
class UUserWidget;
class UWidget;

/** Sons d'interface. */
enum class ESFUISound : uint8
{
	Hover,
	Click,
	Back,
	Tab,
	Slider,
	Capture,
	Assign,
	Cancel,
	Open
};

/** Suit un bouton : survol, appui, clic, pulsation et éclat. */
UCLASS()
class SPELLFORGE_API USFUIButtonFx : public UObject
{
	GENERATED_BODY()

public:
	/** Branche les Events du bouton. */
	void Init(USFUIFeedback* InOwner, UButton* InButton);

	/** Anime la taille et la couleur du texte. */
	void Tick(float DeltaSeconds);

	/** Bouton suivi. */
	UButton* GetButton() const { return Button; }

	/** Lance un éclat de couleur. */
	void Flash();

	/** Active ou coupe la pulsation. */
	void SetPulsing(bool bInPulsing) { bPulsing = bInPulsing; }

private:
	/** Event : la souris entre sur le bouton. */
	UFUNCTION()
	void OnHovered();

	/** Event : la souris quitte le bouton. */
	UFUNCTION()
	void OnUnhovered();

	/** Event : bouton enfoncé. */
	UFUNCTION()
	void OnPressed();

	/** Event : bouton relâché. */
	UFUNCTION()
	void OnReleased();

	/** Event : bouton cliqué, joue le son adapté à son nom. */
	UFUNCTION()
	void OnClicked();

	/** Gestionnaire propriétaire. */
	UPROPERTY()
	TObjectPtr<USFUIFeedback> Owner;

	/** Bouton suivi. */
	UPROPERTY()
	TObjectPtr<UButton> Button;

	/** Texte du bouton (peut être absent). */
	UPROPERTY()
	TObjectPtr<UTextBlock> Label;

	/** Couleur d'origine du texte. */
	FLinearColor BaseColor = FLinearColor::White;

	/** Survol actuel. */
	bool bHovered = false;

	/** Appui actuel. */
	bool bPressed = false;

	/** Pulsation active. */
	bool bPulsing = false;

	/** Avancement du survol (0 à 1). */
	float HoverAlpha = 0.f;

	/** Temps restant de l'éclat. */
	float FlashTime = 0.f;

	/** Temps écoulé de la pulsation. */
	float PulseTime = 0.f;
};

/** Gestionnaire des retours d'un écran de menu. Le widget propriétaire appelle Tick. */
UCLASS()
class SPELLFORGE_API USFUIFeedback : public UObject
{
	GENERATED_BODY()

public:
	/** Crée le gestionnaire et suit les boutons du widget (InStyle peut être vide). */
	static USFUIFeedback* Create(UUserWidget* InOwner, USFUIFeedbackStyle* InStyle);

	/** Suit tous les boutons d'un arbre de widget (ligne de touche par exemple). */
	void AddTree(const UUserWidget* Tree);

	/** Fait avancer toutes les animations. */
	void Tick(float DeltaSeconds);

	/** Joue un son d'interface. */
	void Play(ESFUISound Cue);

	/** Fait apparaître des widgets l'un après l'autre, en glissant depuis le décalage donné. */
	void PlayIntro(const TArray<UWidget*>& Widgets, const FVector2D& From);

	/** Petit rebond d'un élément dont la valeur vient de changer. */
	void Pop(UWidget* Widget);

	/** Éclat de couleur sur un bouton. */
	void Flash(const UButton* Button);

	/** Fait pulser ce bouton (nullptr pour arrêter). */
	void SetPulse(const UButton* Button);

	/** Réglages utilisés (jamais vide). */
	const USFUIFeedbackStyle* GetStyle() const;

	/** Vrai si le joueur a réduit les effets visuels. */
	bool AreEffectsReduced() const;

private:
	/** Élément en cours d'apparition. */
	struct FIntro
	{
		TWeakObjectPtr<UWidget> Widget;
		FVector2D From;
		float Time;
	};

	/** Élément en cours de rebond. */
	struct FPop
	{
		TWeakObjectPtr<UWidget> Widget;
		float Time;
	};

	/** Réglages du designer. */
	UPROPERTY()
	TObjectPtr<USFUIFeedbackStyle> Style;

	/** Suivi de chaque bouton. */
	UPROPERTY()
	TArray<TObjectPtr<USFUIButtonFx>> Buttons;

	/** Apparitions en cours. */
	TArray<FIntro> Intros;

	/** Rebonds en cours. */
	TArray<FPop> Pops;

	/** Instant du dernier son de curseur. */
	double LastSliderSound = 0.0;
};
