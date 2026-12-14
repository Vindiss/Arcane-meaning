// Pioche (ancienne logique de BP_BasicPickaxe).
#pragma once

#include "CoreMinimal.h"
#include "SFToolBase.h"
#include "SFTypes.h"
#include "Curves/CurveFloat.h"
#include "SFPickaxe.generated.h"

class USoundBase;

class UNiagaraSystem;

UCLASS()
class SPELLFORGE_API ASFPickaxe : public ASFToolBase
{
	GENERATED_BODY()

public:
	/** Courbe du coup de pioche (0 = repos, 1 = frappe). */
	UPROPERTY(EditAnywhere, Category = "Pickaxe")
	FRuntimeFloatCurve MineCurve;

	/** Durée de l'animation du coup. */
	UPROPERTY(EditAnywhere, Category = "Pickaxe")
	float MineLength = 1.f;

	/** Instant de l'impact dans l'animation. */
	UPROPERTY(EditAnywhere, Category = "Pickaxe")
	float ImpactTime = 0.5f;

	/** Son de l'impact. */
	UPROPERTY(EditAnywhere, Category = "Pickaxe")
	TObjectPtr<USoundBase> ImpactSound;

	/** Éclats de roche à l'impact. */
	UPROPERTY(EditAnywhere, Category = "Pickaxe")
	TObjectPtr<UNiagaraSystem> RockChips;

	/** Poussière à l'impact. */
	UPROPERTY(EditAnywhere, Category = "Pickaxe")
	TObjectPtr<UNiagaraSystem> RockDust;

	/** Rotation au repos pendant le coup. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Pickaxe")
	FRotator StartRotation;

	/** Rotation en fin de frappe. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Pickaxe")
	FRotator EndRotation;

	/** Event : fait avancer l'animation du coup de pioche. */
	virtual void Tick(float DeltaSeconds) override;

protected:
	/** Event : prépare les rotations du coup. */
	virtual void BeginPlay() override;

	/** Lance le coup de pioche. */
	virtual void PrimaryUse() override;

private:
	/** Déplace le mesh selon la courbe ; arrête l'animation si l'outil n'est plus en main. */
	void UpdateSwing();

	/** Event : impact du coup, inflige les dégâts et joue les effets. */
	void Impact();

	/** Lecture de l'animation du coup. */
	FSFTimeline Swing;
};
