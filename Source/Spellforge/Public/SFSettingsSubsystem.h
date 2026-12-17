// Réglages du joueur (GDD 18.3) : charge, applique et enregistre les options.
#pragma once

#include "CoreMinimal.h"
#include "Engine/World.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "SFSettingsSubsystem.generated.h"

/** Prévient les systèmes (caméra, personnage) qu'un réglage a changé. */
DECLARE_MULTICAST_DELEGATE(FSFOnSettingsChanged);

UCLASS()
class SPELLFORGE_API USFSettingsSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** Limites et valeurs par défaut des réglages. */
	static constexpr float MinSensitivity = 0.1f;
	static constexpr float MaxSensitivity = 3.f;
	static constexpr float MinFieldOfView = 60.f;
	static constexpr float MaxFieldOfView = 120.f;
	static constexpr float DefaultFieldOfView = 90.f;

	/** Déclenché à chaque changement de réglage. */
	FSFOnSettingsChanged OnSettingsChanged;

	/** Retrouve le sous-système depuis n'importe quel objet du monde. */
	static USFSettingsSubsystem* Get(const UObject* WorldContext);

	/** Event : charge les réglages enregistrés puis les applique. */
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** Event : retire l'écoute des mondes. */
	virtual void Deinitialize() override;

	/** Sensibilité de la souris. */
	float GetMouseSensitivity() const { return MouseSensitivity; }

	/** Champ de vision. */
	float GetFieldOfView() const { return FieldOfView; }

	/** Volume de la musique. */
	float GetMusicVolume() const { return MusicVolume; }

	/** Volume des effets sonores. */
	float GetSfxVolume() const { return SfxVolume; }

	/** Code de la langue. */
	const FString& GetLanguage() const { return Language; }

	/** Qualité graphique (0 à 3). */
	int32 GetGraphicsQuality() const { return GraphicsQuality; }

	/** Vrai si les effets visuels sont réduits. */
	bool GetReduceEffects() const { return bReduceEffects; }

	/** Change la sensibilité de la souris. */
	void SetMouseSensitivity(float Value);

	/** Change le champ de vision. */
	void SetFieldOfView(float Value);

	/** Change le volume de la musique. */
	void SetMusicVolume(float Value);

	/** Change le volume des effets sonores. */
	void SetSfxVolume(float Value);

	/** Change la langue (« fr » ou « en »). */
	void SetLanguage(const FString& Code);

	/** Change la qualité graphique. */
	void SetGraphicsQuality(int32 Value);

	/** Active ou coupe la réduction des effets. */
	void SetReduceEffects(bool bValue);

	/** Remet tous les réglages à leur valeur par défaut. */
	void ResetToDefaults();

	/** Applique le volume des sons au monde indiqué (monde courant si vide). */
	void ApplyAudio(UWorld* World = nullptr);

	/** Enregistre les réglages sur le disque. */
	void SaveSettings() const;

private:
	/** Applique la qualité graphique et la réduction des effets. */
	void ApplyGraphics();

	/** Applique la langue. */
	void ApplyLanguage();

	/** Event : un monde de jeu vient d'être initialisé, le mixage doit y être remis. */
	void OnWorldInitialized(UWorld* World, const UWorld::InitializationValues Values);

	/** Nom de l'emplacement de sauvegarde. */
	static const FString SlotName;

	float MouseSensitivity = 1.f;
	float FieldOfView = DefaultFieldOfView;
	float MusicVolume = 1.f;
	float SfxVolume = 1.f;
	FString Language = TEXT("fr");
	int32 GraphicsQuality = 2;
	bool bReduceEffects = false;

	/** Monde dans lequel le mixage des sons est déjà actif. */
	TWeakObjectPtr<UWorld> MixedWorld;

	/** Vrai après l'avertissement « catégories de sons introuvables ». */
	bool bWarnedAudio = false;

	FDelegateHandle WorldInitHandle;
};
