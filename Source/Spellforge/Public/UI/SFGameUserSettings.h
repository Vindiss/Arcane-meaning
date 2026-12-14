// SpellForge - réglages du joueur (GDD §18.3) (sf-08).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameUserSettings.h"
#include "SFGameUserSettings.generated.h"

class USFGameUserSettings;
class USoundMix;

/**
 * Diffusé quand un réglage SpellForge change.
 * Déclenché par USFGameUserSettings::NotifyChanged (écran d'options, à chaque contrôle modifié).
 * Écouté par le HUD, le feedback et, en Blueprint, par le contrôleur du joueur (FOV, sensibilité).
 * @param Settings  Réglages à jour.
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSFOnSettingsChangedSignature, USFGameUserSettings*, Settings);

/**
 * Réglages persistants du joueur, enregistrés dans GameUserSettings.ini.
 * À déclarer dans Project Settings > Engine > General Settings > Game User Settings Class.
 */
UCLASS(BlueprintType)
class SPELLFORGE_API USFGameUserSettings : public UGameUserSettings
{
	GENERATED_BODY()

public:
	/**
	 * Réglages actifs du jeu.
	 * @return nullptr (avec un avertissement unique) si la classe n'est pas déclarée dans les réglages du projet.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Options", meta = (DisplayName = "Get SF Game User Settings"))
	static USFGameUserSettings* GetSFSettings();

	/** Remet tous les réglages, moteur et SpellForge, à leur valeur par défaut (FOV 90). */
	virtual void SetToDefaults() override;

	/** Ramène les valeurs lues dans le fichier à l'intérieur de leurs bornes. */
	virtual void ValidateSettings() override;

	/**
	 * Fixe la sensibilité de la souris.
	 * @param Value  Multiplicateur, borné à [MinMouseSensitivity, MaxMouseSensitivity].
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Options")
	void SetMouseSensitivity(float Value);

	/** @return Multiplicateur de sensibilité de la souris. */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Options")
	float GetMouseSensitivity() const { return MouseSensitivity; }

	/**
	 * Fixe le champ de vision.
	 * @param Value  Angle en degrés, borné à [MinFieldOfView, MaxFieldOfView].
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Options")
	void SetFieldOfView(float Value);

	/** @return Champ de vision en degrés. */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Options")
	float GetFieldOfView() const { return FieldOfView; }

	/**
	 * Fixe le volume de la musique.
	 * @param Value  Volume de 0 à 1.
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Options")
	void SetMusicVolume(float Value);

	/** @return Volume de la musique (0 à 1). */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Options")
	float GetMusicVolume() const { return MusicVolume; }

	/**
	 * Fixe le volume des effets sonores.
	 * @param Value  Volume de 0 à 1.
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Options")
	void SetSfxVolume(float Value);

	/** @return Volume des effets sonores (0 à 1). */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Options")
	float GetSfxVolume() const { return SfxVolume; }

	/**
	 * Fixe la langue des textes.
	 * @param Culture  « fr » ou « en » ; toute autre valeur est ignorée.
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Options")
	void SetLanguage(const FString& Culture);

	/** @return Code de langue choisi. */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Options")
	FString GetLanguage() const { return Language; }

	/**
	 * Active ou coupe la réduction des effets visuels (brûlure, tremblements, lumière de vente).
	 * @param bReduced  true pour réduire les effets.
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Options")
	void SetReducedEffects(bool bReduced) { bReducedEffects = bReduced; }

	/** @return true si les effets visuels sont réduits. */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Options")
	bool AreEffectsReduced() const { return bReducedEffects; }

	/**
	 * Applique les volumes au périphérique audio d'un monde. Le volume SFX porte sur la classe sonore par
	 * défaut, donc aussi sur les sons joués par les Blueprints des autres systèmes.
	 * @param WorldContext  Objet du monde de jeu.
	 */
	void ApplyAudio(const UObject* WorldContext);

	/** Change la langue du jeu. Sans effet dans l'éditeur (PIE) : tester en Standalone. */
	void ApplyLanguage() const;

	/**
	 * Applique langue et volumes, puis diffuse OnSettingsChanged. N'écrit pas sur disque (voir SaveSettings).
	 * @param WorldContext  Objet du monde de jeu.
	 */
	void NotifyChanged(const UObject* WorldContext);

	/** Diffusé à chaque réglage modifié (voir FSFOnSettingsChangedSignature). */
	UPROPERTY(BlueprintAssignable, Category = "SpellForge|Options")
	FSFOnSettingsChangedSignature OnSettingsChanged;

	// TODO-DESIGN : valeur provisoire (mêmes bornes que le contrôleur du joueur)
	static constexpr float MinMouseSensitivity = 0.1f;
	static constexpr float MaxMouseSensitivity = 5.f;
	static constexpr float MinFieldOfView = 60.f;
	static constexpr float MaxFieldOfView = 120.f;
	/** Champ de vision par défaut (GDD : 90°). */
	static constexpr float DefaultFieldOfView = 90.f;

private:
	/** Sensibilité de la souris. */
	UPROPERTY(Config)
	float MouseSensitivity = 1.f;

	/** Champ de vision en degrés. */
	UPROPERTY(Config)
	float FieldOfView = DefaultFieldOfView;

	/** Volume de la musique. */
	UPROPERTY(Config)
	float MusicVolume = 1.f;

	/** Volume des effets sonores. */
	UPROPERTY(Config)
	float SfxVolume = 1.f;

	/** Code de langue. */
	UPROPERTY(Config)
	FString Language = TEXT("fr");

	/** Réduction des effets visuels. */
	UPROPERTY(Config)
	bool bReducedEffects = false;

	/** Mix créé à l'exécution pour porter les volumes. */
	UPROPERTY(Transient)
	TObjectPtr<USoundMix> VolumeMix;
};
