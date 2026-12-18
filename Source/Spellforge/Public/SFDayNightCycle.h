// Cycle jour/nuit : soleil, lune et ciel au-dessus de la mine. La lumière naturelle entre par le puits de l'ascenseur.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SFDayNightCycle.generated.h"

class ULightComponent;
class UDirectionalLightComponent;
class USkyAtmosphereComponent;
class USpotLightComponent;

/**
 * Pose cet acteur à la surface, au-dessus du puits (le haut de la planète est à sa position).
 * Il fait tourner le soleil et la lune, règle leur couleur et leur intensité, et pilote les lumières
 * du niveau qui portent le tag « SF.Daylight » (spots placés dans le puits et à ses sorties).
 * Chaque étage reçoit moins de lumière que celui du dessus : FloorDaylightFalloff ^ FloorIndex.
 */
UCLASS()
class SPELLFORGE_API ASFDayNightCycle : public AActor
{
	GENERATED_BODY()

public:
	ASFDayNightCycle();

	/** Heure du jour, de 0 à 24 (12 = midi, le soleil est le plus haut). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cycle", meta = (ClampMin = "0", ClampMax = "24"))
	float TimeOfDay = 11.f;

	/** Durée d'un jour complet, en secondes. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cycle", meta = (ClampMin = "10"))
	float DayLengthSeconds = 1200.f;

	/** Faux : le temps est figé (utile pour régler l'éclairage). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cycle")
	bool bAutoAdvance = true;

	/** Écart du soleil au zénith à midi, en degrés. Plus il est petit, plus le rayon tombe droit dans le puits. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sun", meta = (ClampMin = "0", ClampMax = "60"))
	float NoonTilt = 12.f;

	/** Direction de l'est, en degrés autour de l'axe vertical. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sun")
	float EastYaw = 0.f;

	/** Intensité du soleil à son maximum (lux). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sun", meta = (ClampMin = "0"))
	float SunIntensity = 12.f;

	/** Taille apparente du soleil et de la lune, en degrés. Plus c'est grand, plus le bord des ombres est flou mais granuleux. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sun", meta = (ClampMin = "0", ClampMax = "5"))
	float SourceAngle = 0.1f;

	/** Intensité de la lune à son maximum (lux). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Moon", meta = (ClampMin = "0"))
	float MoonIntensity = 0.6f;

	/** Intensité du rayon du puits en plein jour. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Well Light", meta = (ClampMin = "0"))
	float WellIntensity = 5.f;

	/** Portée du rayon du puits : elle décide jusqu'à quel étage il descend. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Well Light", meta = (ClampMin = "0"))
	float WellRange = 4000.f;

	/** Angle du cône du rayon, en degrés. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Well Light", meta = (ClampMin = "1", ClampMax = "80"))
	float WellConeAngle = 30.f;

	/** Inclinaison maximale du rayon par rapport à la verticale, en degrés (aube et crépuscule). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Well Light", meta = (ClampMin = "0", ClampMax = "80"))
	float WellMaxTilt = 40.f;

	/** Les lumières du niveau portant ce tag suivent le jour et la nuit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Daylight Lights")
	FName DaylightTag = TEXT("SF.Daylight");

	/** Part de la lumière du jour qui reste quand on descend d'un étage (0,5 = 50 %). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Daylight Lights", meta = (ClampMin = "0", ClampMax = "1"))
	float FloorDaylightFalloff = 0.5f;

	/** Part de la lumière du jour que ces lumières gardent la nuit (clair de lune). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Daylight Lights", meta = (ClampMin = "0", ClampMax = "1"))
	float NightLevel = 0.08f;

	/** Teinte de ces lumières la nuit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Daylight Lights")
	FLinearColor NightTint = FLinearColor(0.35f, 0.5f, 1.f);

	/** 0 la nuit, 1 en plein jour. */
	UFUNCTION(BlueprintPure, Category = "Cycle")
	float GetDaylight() const { return Daylight; }

	/** Lumière du jour à cet endroit : GetDaylight() réduit selon l'étage. */
	UFUNCTION(BlueprintPure, Category = "Cycle")
	float GetDaylightAt(const FVector& Location) const;

	UFUNCTION(BlueprintCallable, Category = "Cycle")
	void SetTimeOfDay(float NewTime);

	virtual void Tick(float DeltaSeconds) override;
	virtual void OnConstruction(const FTransform& Transform) override;

protected:
	virtual void BeginPlay() override;

private:
	/** Place le soleil et la lune, règle leurs intensités. */
	void ApplyTime();

	/** Règle les lumières taguées. */
	void ApplyDaylightLights();

	/** Facteur d'étage (FloorDaylightFalloff ^ numéro d'étage) à cet endroit. */
	float GetFloorScale(const FVector& Location) const;

	/** Soleil et lune : ils colorent le ciel et dessinent leur disque, mais n'éclairent pas la grotte. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UDirectionalLightComponent> Sun;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UDirectionalLightComponent> Moon;

	/** Spot posé en haut du puits, orienté à l'opposé du soleil (ou de la lune la nuit) : il éclaire la grotte. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USpotLightComponent> WellLight;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USkyAtmosphereComponent> Atmosphere;

	struct FDaylightLight
	{
		TWeakObjectPtr<ULightComponent> Light;
		float BaseIntensity = 0.f;
		FLinearColor BaseColor = FLinearColor::White;
		float FloorScale = 1.f;
	};
	TArray<FDaylightLight> DaylightLights;

	float Daylight = 1.f;
	/** Lumière de lune appliquée aux lumières taguées (0..1). */
	float Moonlight = 0.f;
};
