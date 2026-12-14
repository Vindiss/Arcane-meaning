// SpellForge - sons et effets de feedback (GDD §16.2) (sf-08).

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Core/SFCoreTypes.h"
#include "UI/SFUITypes.h"
#include "SFFeedbackSubsystem.generated.h"

class UAudioComponent;
class USFBurnOverlayWidget;
class USFGameUserSettings;
struct FActorsInitializedParams;

/**
 * Écoute les délégués des contrats et joue les sons correspondants. La prise, le placement et la brûlure n'ont
 * pas de délégué dans les contrats : les Blueprints appellent PlayCue et SetBurnLevel.
 * La frappe de pioche et la boucle de foreuse restent jouées par BP_SFPickaxe et BP_SFDrill.
 */
UCLASS()
class SPELLFORGE_API USFFeedbackSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/**
	 * S'abonne aux événements de jeu et au démarrage des mondes.
	 * @param Collection  Collection de subsystems de la GameInstance.
	 */
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** Se désabonne de tous les délégués. */
	virtual void Deinitialize() override;

	/**
	 * Joue le son d'une action sans spatialisation (ex. prise d'un objet par le joueur).
	 * @param Cue  Action.
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Feedback")
	void PlayCue(ESFFeedbackCue Cue);

	/**
	 * Joue le son d'une action à un endroit du monde (ex. placement d'une construction).
	 * @param Cue       Action.
	 * @param Location  Position du son.
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Feedback")
	void PlayCueAtLocation(ESFFeedbackCue Cue, FVector Location);

	/**
	 * Fixe l'intensité de la brûlure. Appelé par les sources de chaleur (Blueprint) au début et à la fin du contact.
	 * @param Level  None pour retirer l'effet.
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Feedback")
	void SetBurnLevel(ESFBurnLevel Level);

	/** @return Intensité demandée par la dernière source de chaleur (avant réduction des effets). */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Feedback")
	ESFBurnLevel GetBurnLevel() const { return BurnLevel; }

	/**
	 * Intensité réellement affichée.
	 * @param Requested        Intensité demandée.
	 * @param bReducedEffects  Option « réduction des effets ».
	 * @return None si les effets sont réduits, sinon Requested.
	 */
	static ESFBurnLevel GetVisibleBurnLevel(ESFBurnLevel Requested, bool bReducedEffects);

private:
	/**
	 * Déclenché par USFEventsSubsystem::OnOreMined (gisements) : son d'extraction sur le gisement.
	 * @param Ore      Minerai extrait.
	 * @param Deposit  Gisement d'origine.
	 */
	UFUNCTION()
	void HandleOreMined(const FSFOreInstance& Ore, AActor* Deposit);

	/**
	 * Déclenché par USFEventsSubsystem::OnOreSold (ascenseur), une fois par unité : un seul son par lot.
	 * @param Ore    Minerai vendu.
	 * @param Value  Argent obtenu.
	 */
	UFUNCTION()
	void HandleOreSold(const FSFOreInstance& Ore, int64 Value);

	/**
	 * Déclenché par USFEventsSubsystem::OnElevatorStateChanged (ascenseur) : lance ou coupe le son de trajet.
	 * @param NewState  Nouvel état.
	 */
	UFUNCTION()
	void HandleElevatorStateChanged(ESFElevatorState NewState);

	/**
	 * Déclenché par USFGameUserSettings::OnSettingsChanged (options) : met à jour l'effet de brûlure.
	 * @param Settings  Réglages à jour.
	 */
	UFUNCTION()
	void HandleSettingsChanged(USFGameUserSettings* Settings);

	/**
	 * Déclenché par FWorldDelegates::OnWorldInitializedActors : applique volumes et langue au nouveau monde.
	 * @param Params  Monde qui démarre.
	 */
	void HandleWorldInitialized(const FActorsInitializedParams& Params);

	/** Affiche, met à jour ou retire le widget de brûlure selon BurnLevel et les options. */
	void RefreshBurnOverlay();

	/** Widget de brûlure du monde courant. */
	UPROPERTY(Transient)
	TObjectPtr<USFBurnOverlayWidget> BurnOverlay;

	/** Son de trajet de l'ascenseur en cours. */
	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> ElevatorAudio;

	/** Intensité demandée. */
	ESFBurnLevel BurnLevel = ESFBurnLevel::None;

	/** Lot de ventes en cours. */
	FSFSaleBatch SaleBatch;

	/** Handle de l'abonnement à OnWorldInitializedActors. */
	FDelegateHandle WorldInitializedHandle;
};
