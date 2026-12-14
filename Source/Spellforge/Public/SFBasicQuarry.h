// Foreuse automatique (ancienne logique de BP_BasicQuarry).
#pragma once

#include "CoreMinimal.h"
#include "SFBuildBase.h"
#include "SFTypes.h"
#include "Curves/CurveFloat.h"
#include "Engine/HitResult.h"
#include "Templates/SubclassOf.h"
#include "SFBasicQuarry.generated.h"

class AActor;
class UPrimitiveComponent;
class USoundAttenuation;
class USoundBase;

class ASFMineralBase;
class UNiagaraSystem;

UCLASS()
class SPELLFORGE_API ASFBasicQuarry : public ASFBuildBase
{
	GENERATED_BODY()

public:
	/** Vrai quand la foreuse touche un gisement. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Quarry")
	bool bMining = false;

	/** Vitesse de rotation visée du foret. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quarry")
	float TargetDrillSpeed = 0.f;

	/** Vitesse de rotation actuelle du foret. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Quarry")
	float CurrentDrillSpeed = 0.f;

	/** Accélération du foret. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quarry")
	float Acceleration = 0.f;

	/** Puissance de forage (dégâts par seconde). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quarry")
	float Power = 0.f;

	/** Courbe de descente du foret. */
	UPROPERTY(EditAnywhere, Category = "Quarry")
	FRuntimeFloatCurve DrillCurve;

	/** Durée de la descente. */
	UPROPERTY(EditAnywhere, Category = "Quarry")
	float DrillLength = 1.f;

	/** Son du piston à la descente et à la remontée. */
	UPROPERTY(EditAnywhere, Category = "Quarry|Audio")
	TObjectPtr<USoundBase> PistonSound;

	/** Son d'apparition d'un minerai. */
	UPROPERTY(EditAnywhere, Category = "Quarry|Audio")
	TObjectPtr<USoundBase> PopSound;

	/** Son d'allumage. */
	UPROPERTY(EditAnywhere, Category = "Quarry|Audio")
	TObjectPtr<USoundBase> PowerOnSound;

	/** Son d'extinction. */
	UPROPERTY(EditAnywhere, Category = "Quarry|Audio")
	TObjectPtr<USoundBase> PowerOffSound;

	/** Son de roche frappée pendant le minage. */
	UPROPERTY(EditAnywhere, Category = "Quarry|Audio")
	TObjectPtr<USoundBase> RockHitSound;

	/** Atténuation des sons de la machine. */
	UPROPERTY(EditAnywhere, Category = "Quarry|Audio")
	TObjectPtr<USoundAttenuation> MachineAttenuation;

	/** Éclats de roche. */
	UPROPERTY(EditAnywhere, Category = "Quarry|FX")
	TObjectPtr<UNiagaraSystem> RockChips;

	/** Poussière de roche. */
	UPROPERTY(EditAnywhere, Category = "Quarry|FX")
	TObjectPtr<UNiagaraSystem> RockDust;

	/** Event : sons, descente du foret et minage. */
	virtual void Tick(float DeltaSeconds) override;

	/** Fait apparaître un minerai à la sortie de la foreuse. */
	UFUNCTION(BlueprintCallable, Category = "Quarry")
	void SpawnMineral(TSubclassOf<ASFMineralBase> MineralClass);

protected:
	/** Event : mémorise la position du foret et branche la détection de gisement. */
	virtual void BeginPlay() override;

private:
	/** Cherche le gisement sous la foreuse. */
	void Trace();

	/** Fait tourner le foret et inflige les dégâts au gisement. */
	void Mining(float DeltaSeconds);

	/** Joue les sons selon l'état de la foreuse. */
	void UpdateRunAudio(float DeltaSeconds);

	/** Event : un gisement entre dans la zone de forage. */
	UFUNCTION()
	void OnDepositBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	/** Event : un gisement quitte la zone de forage. */
	UFUNCTION()
	void OnDepositEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex);

	/** Position haute du foret. */
	FVector DrillStartVector = FVector::ZeroVector;

	/** Position basse du foret. */
	FVector DrillEndVector = FVector::ZeroVector;

	/** Dernier résultat du lancer de rayon. */
	FHitResult DrillHit;

	/** État allumé à la frame précédente. */
	bool bPrevActive = false;

	/** Temps depuis le dernier son de roche. */
	float MineSfxTimer = 0.f;

	/** Lecture de la descente du foret. */
	FSFTimeline DrillMove;
};
