// Cœur de minerai magique : un grand cristal irrégulier qui flotte dans sa cavité et ne s'épuise jamais.
#pragma once

#include "CoreMinimal.h"
#include "SFDepositV2.h"
#include "SFMagicHeart.generated.h"

class UAudioComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UPointLightComponent;
class UProceduralMeshComponent;
class UStaticMeshComponent;

/** Un éclat en orbite. */
struct FSFHeartShard
{
	TObjectPtr<UStaticMeshComponent> Mesh;
	FQuat Orbit = FQuat::Identity;
	FVector SpinAxis = FVector::UpVector;
	float Radius = 0.f;
	float Speed = 0.f;
	float Phase = 0.f;
};

/** L'origine de l'acteur est le centre du cristal. */
UCLASS()
class SPELLFORGE_API ASFMagicHeart : public ASFDepositV2
{
	GENERATED_BODY()

public:
	ASFMagicHeart();

	/** Modèles possibles du cristal ; la graine en choisit un. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Heart|Look")
	TArray<TObjectPtr<UStaticMesh>> CoreMeshes;

	/** Modèles des éclats en orbite. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Heart|Look")
	TArray<TObjectPtr<UStaticMesh>> ShardMeshes;

	/** Matériau du cristal et des éclats. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Heart|Look")
	TObjectPtr<UMaterialInterface> CrystalMaterial;

	/** Matériau des fils de lumière. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Heart|Look")
	TObjectPtr<UMaterialInterface> ThreadMaterial;

	/** Graine : même graine, même apparence. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Heart|Look")
	int32 LookSeed = 1;

	/** Nombre d'éclats en orbite. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Heart|Look", meta = (ClampMin = "0", ClampMax = "30"))
	int32 ShardCount = 12;

	/** Distance des éclats au centre (cm), du plus proche au plus éloigné. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Heart|Look")
	FVector2D OrbitRadius = FVector2D(185.f, 255.f);

	/** Amplitude du flottement (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Heart|Look", meta = (ClampMin = "0", ClampMax = "30"))
	float FloatHeight = 6.f;

	/** Durée entre deux battements (s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Heart|Look", meta = (ClampMin = "0.5"))
	float BeatPeriod = 2.6f;

	/** Lumière du cœur au repos ; elle monte à chaque battement. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Heart|Look", meta = (ClampMin = "0"))
	float LightIntensity = 14.f;

	/** Tisse les fils de lumière le long de ces chemins (monde), du cœur vers les filons. */
	void SetThreads(const TArray<TArray<FVector>>& Paths);

	/** Event : choisit le modèle. */
	virtual void OnConstruction(const FTransform& Transform) override;

	/** Event : flottement, battements et orbites. */
	virtual void Tick(float DeltaSeconds) override;

	/** Event : le cœur réagit quand on le mine. */
	virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator,
		AActor* DamageCauser) override;

protected:
	/** Event : crée les éclats et les matériaux animés. */
	virtual void BeginPlay() override;

private:
	/** Force du battement à cet instant (0 à 1) : deux coups rapprochés, puis un repos. */
	float GetBeat() const;

	/** Partie mobile : cristal et éclats. */
	UPROPERTY(VisibleAnywhere, Category = "Heart")
	TObjectPtr<USceneComponent> Floater;

	/** Cristal. */
	UPROPERTY(VisibleAnywhere, Category = "Heart")
	TObjectPtr<UStaticMeshComponent> Core;

	/** Lumière du cœur. */
	UPROPERTY(VisibleAnywhere, Category = "Heart")
	TObjectPtr<UPointLightComponent> Light;

	/** Bourdonnement. */
	UPROPERTY(VisibleAnywhere, Category = "Heart")
	TObjectPtr<UAudioComponent> Hum;

	/** Fils de lumière. */
	UPROPERTY(VisibleAnywhere, Category = "Heart")
	TObjectPtr<UProceduralMeshComponent> Threads;

	/** Matériaux animés : cristal et fils. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> Pulsing;

	/** Éclats en orbite. Leurs composants appartiennent à l'acteur. */
	TArray<FSFHeartShard> Shards;

	/** Temps écoulé, décalé par la graine : les cœurs ne battent pas ensemble. */
	float Time = 0.f;

	/** Excitation due au minage (0 à 1), qui retombe seule. */
	float Excitement = 0.f;

};
