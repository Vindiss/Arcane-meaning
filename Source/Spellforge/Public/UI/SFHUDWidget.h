// SpellForge - HUD : l'argent uniquement (sf-08).

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/SFCoreTypes.h"
#include "UI/SFUITypes.h"
#include "SFHUDWidget.generated.h"

class UTextBlock;
class USFGameUserSettings;

/** Parent C++ du HUD : solde, tremblement et gain affiché à chaque vente. */
UCLASS(Abstract)
class SPELLFORGE_API USFHUDWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	/** S'abonne à l'économie, aux ventes, à l'ascenseur et aux options, puis affiche le solde. */
	virtual void NativeConstruct() override;

	/** Se désabonne de tous les délégués. */
	virtual void NativeDestruct() override;

	/**
	 * Anime le tremblement de l'argent et le fondu du gain.
	 * @param MyGeometry   Géométrie du widget.
	 * @param InDeltaTime  Durée de l'image.
	 */
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	/**
	 * Event Blueprint déclenché par le HUD à la première unité de chaque vente, sauf si les effets sont réduits.
	 * Sert à la lumière de vente.
	 * @param Value  Argent de la première unité.
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "SpellForge|HUD")
	void OnSaleFeedback(int64 Value);

	/** Texte du solde. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> MoneyText;

	/** Bloc qui tremble ; à défaut, MoneyText. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> MoneyContainer;

	/** Texte du gain, masqué hors vente. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> GainText;

	/** Durée du tremblement. */
	// TODO-DESIGN : valeur provisoire
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "SpellForge|HUD", meta = (ClampMin = "0.01"))
	float ShakeDuration = 0.4f;

	/** Amplitude du tremblement, en pixels. */
	// TODO-DESIGN : valeur provisoire
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "SpellForge|HUD")
	float ShakeAmplitude = 8.f;

	/** Durée d'affichage du gain. */
	// TODO-DESIGN : valeur provisoire
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "SpellForge|HUD", meta = (ClampMin = "0.1"))
	float GainDuration = 2.f;

	/** Montée du gain pendant son affichage, en pixels. */
	// TODO-DESIGN : valeur provisoire
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "SpellForge|HUD")
	float GainRise = 30.f;

private:
	/**
	 * Déclenché par USFEconomySubsystem::OnMoneyChanged (vente, achat, chargement).
	 * @param NewMoney  Solde après la variation.
	 * @param Delta     Variation.
	 */
	UFUNCTION()
	void HandleMoneyChanged(int64 NewMoney, int64 Delta);

	/**
	 * Déclenché par USFEventsSubsystem::OnOreSold (ascenseur), une fois par unité : cumule le gain affiché.
	 * @param Ore    Minerai vendu.
	 * @param Value  Argent obtenu.
	 */
	UFUNCTION()
	void HandleOreSold(const FSFOreInstance& Ore, int64 Value);

	/**
	 * Déclenché par USFEventsSubsystem::OnElevatorStateChanged : une nouvelle vente repart d'un gain à zéro.
	 * @param NewState  Nouvel état.
	 */
	UFUNCTION()
	void HandleElevatorStateChanged(ESFElevatorState NewState);

	/**
	 * Déclenché par USFGameUserSettings::OnSettingsChanged : réécrit les textes dans la nouvelle langue.
	 * @param Settings  Réglages à jour.
	 */
	UFUNCTION()
	void HandleSettingsChanged(USFGameUserSettings* Settings);

	/** Réécrit le solde à partir de l'économie. */
	void RefreshMoney();

	/** @return Bloc à faire trembler (peut être nul). */
	UWidget* GetShakeTarget() const;

	/** Lot de ventes affiché. */
	FSFSaleBatch GainBatch;

	/** Temps de tremblement restant. */
	float ShakeRemaining = 0.f;

	/** Temps d'affichage du gain restant. */
	float GainRemaining = 0.f;
};
