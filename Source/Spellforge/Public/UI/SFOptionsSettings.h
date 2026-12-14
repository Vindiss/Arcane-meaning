// SpellForge - bornes et valeurs par défaut des réglages du joueur (sf-08).

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "SFOptionsSettings.generated.h"

/**
 * Bornes des curseurs et valeurs de départ des options, dans Project Settings > Game > SpellForge Options.
 * Les bornes doivent rester identiques à celles du contrôleur du joueur, qui borne aussi de son côté.
 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "SpellForge Options"))
class SPELLFORGE_API USFOptionsSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** Constructeur : range les réglages dans la catégorie « Game ». */
	USFOptionsSettings();

	/** Sensibilité de la souris minimale. */
	// TODO-DESIGN : valeur provisoire
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Options", meta = (ClampMin = "0.01"))
	float MinMouseSensitivity = 0.1f;

	/** Sensibilité de la souris maximale. */
	// TODO-DESIGN : valeur provisoire
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Options", meta = (ClampMin = "0.01"))
	float MaxMouseSensitivity = 5.f;

	/** Sensibilité de la souris au premier lancement. */
	// TODO-DESIGN : valeur provisoire
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Options", meta = (ClampMin = "0.01"))
	float DefaultMouseSensitivity = 1.f;

	/** Champ de vision minimal, en degrés. */
	// TODO-DESIGN : valeur provisoire
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Options", meta = (ClampMin = "5", ClampMax = "170"))
	float MinFieldOfView = 60.f;

	/** Champ de vision maximal, en degrés. */
	// TODO-DESIGN : valeur provisoire
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Options", meta = (ClampMin = "5", ClampMax = "170"))
	float MaxFieldOfView = 120.f;

	/** Champ de vision au premier lancement (GDD : 90°). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Options", meta = (ClampMin = "5", ClampMax = "170"))
	float DefaultFieldOfView = 90.f;

	/** Volume de la musique au premier lancement. */
	// TODO-DESIGN : valeur provisoire
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Options", meta = (ClampMin = "0", ClampMax = "1"))
	float DefaultMusicVolume = 1.f;

	/** Volume des effets sonores au premier lancement. */
	// TODO-DESIGN : valeur provisoire
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Options", meta = (ClampMin = "0", ClampMax = "1"))
	float DefaultSfxVolume = 1.f;

	/** Langue au premier lancement (« fr » ou « en »). */
	// TODO-DESIGN : valeur provisoire
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Options")
	FString DefaultLanguage = TEXT("fr");
};
