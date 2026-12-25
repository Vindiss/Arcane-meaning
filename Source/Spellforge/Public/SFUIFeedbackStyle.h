// Réglages des retours audio et visuels des menus (Data Asset DA_MenuFeedback).
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "SFUIFeedbackStyle.generated.h"

class USoundBase;

UCLASS(BlueprintType)
class SPELLFORGE_API USFUIFeedbackStyle : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Survol d’un bouton. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sons")
	TObjectPtr<USoundBase> HoverSound;

	/** Clic sur un bouton. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sons")
	TObjectPtr<USoundBase> ClickSound;

	/** Retour ou quitter. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sons")
	TObjectPtr<USoundBase> BackSound;

	/** Changement d’onglet. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sons")
	TObjectPtr<USoundBase> TabSound;

	/** Cran d’un curseur. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sons")
	TObjectPtr<USoundBase> SliderSound;

	/** Attente d’une nouvelle touche. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sons")
	TObjectPtr<USoundBase> CaptureSound;

	/** Touche attribuée. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sons")
	TObjectPtr<USoundBase> AssignSound;

	/** Saisie annulée ou refusée. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sons")
	TObjectPtr<USoundBase> CancelSound;

	/** Ouverture d’un écran. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sons")
	TObjectPtr<USoundBase> OpenSound;

	/** Volume général des sons d’interface. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sons")
	float Volume = 1.f;

	/** Délai minimal entre deux sons de curseur (secondes). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sons")
	float SliderSoundInterval = 0.07f;

	/** Taille d’un bouton survolé. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	float HoverScale = 1.06f;

	/** Taille d’un bouton enfoncé. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	float PressScale = 0.95f;

	/** Taille maximale du rebond d’une valeur modifiée. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	float PopScale = 1.22f;

	/** Vitesse des transitions de survol. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	float AnimSpeed = 14.f;

	/** Vitesse de la pulsation pendant la saisie d’une touche. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	float PulseSpeed = 7.f;

	/** Durée de l’éclat d’un élément modifié (secondes). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	float FlashDuration = 0.6f;

	/** Durée d’une apparition (secondes). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	float IntroDuration = 0.35f;

	/** Décalage entre deux éléments qui apparaissent (secondes). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	float IntroStagger = 0.07f;

	/** Couleur du texte d’un bouton survolé. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Couleurs")
	FLinearColor HoverTextColor = FLinearColor(0.45f, 0.95f, 1.f, 1.f);

	/** Couleur de l’éclat et de la pulsation. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Couleurs")
	FLinearColor FlashColor = FLinearColor(1.f, 0.78f, 0.25f, 1.f);
};
