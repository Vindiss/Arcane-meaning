// Réglages du joueur enregistrés sur le disque (GDD 18.1 : les paramètres font partie de la sauvegarde).
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "InputCoreTypes.h"
#include "SFSettingsSave.generated.h"

UCLASS()
class SPELLFORGE_API USFSettingsSave : public USaveGame
{
	GENERATED_BODY()

public:
	/** Multiplicateur de la vitesse de la caméra (1 = normal). */
	UPROPERTY(SaveGame)
	float MouseSensitivity = 1.f;

	/** Champ de vision en degrés. */
	UPROPERTY(SaveGame)
	float FieldOfView = 90.f;

	/** Volume de la musique (0 à 1). */
	UPROPERTY(SaveGame)
	float MusicVolume = 1.f;

	/** Volume des effets sonores (0 à 1). */
	UPROPERTY(SaveGame)
	float SfxVolume = 1.f;

	/** Code de la langue (« fr » ou « en »). */
	UPROPERTY(SaveGame)
	FString Language = TEXT("fr");

	/** Qualité graphique : 0 basse, 1 moyenne, 2 élevée, 3 épique. */
	UPROPERTY(SaveGame)
	int32 GraphicsQuality = 2;

	/** Réduction des effets visuels. */
	UPROPERTY(SaveGame)
	bool bReduceEffects = false;

	/** Touches changées par le joueur (les autres gardent leur valeur d'origine). */
	UPROPERTY(SaveGame)
	TMap<FName, FKey> KeyOverrides;
};
