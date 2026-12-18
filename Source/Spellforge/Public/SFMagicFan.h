// Ventilateur magique (ancienne logique de BP_MagicFan).
#pragma once

#include "CoreMinimal.h"
#include "SFBuildBase.h"
#include "SFMagicFan.generated.h"

class ACharacter;
class UAudioComponent;
class UShapeComponent;
class USoundAttenuation;
class USoundBase;

UCLASS()
class SPELLFORGE_API ASFMagicFan : public ASFBuildBase
{
	GENERATED_BODY()

public:
	/** Accélération du souffle à la sortie du ventilateur, pour un objet de 100 kg (cm/s²). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fan", meta = (ClampMin = "0"))
	float WindAcceleration = 1600.f;

	/** Vitesse de l'air à la sortie : le vent ne pousse rien au-delà (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fan", meta = (ClampMin = "0"))
	float WindSpeed = 800.f;

	/** Part de la poussée perdue au bout du souffle (0 = aucune, 1 = tout). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fan", meta = (ClampMin = "0", ClampMax = "1"))
	float WindForceFalloff = 0.6f;

	/** Vitesse à laquelle le joueur au sol est repoussé à la sortie (cm/s). La marche vaut 300. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fan", meta = (ClampMin = "0"))
	float PlayerPushSpeed = 450.f;

	/** Son d'allumage. */
	UPROPERTY(EditAnywhere, Category = "Fan|Audio")
	TObjectPtr<USoundBase> PowerOnSound;

	/** Son d'extinction. */
	UPROPERTY(EditAnywhere, Category = "Fan|Audio")
	TObjectPtr<USoundBase> PowerOffSound;

	/** Boucle du ventilateur. */
	UPROPERTY(EditAnywhere, Category = "Fan|Audio")
	TObjectPtr<USoundBase> LoopSound;

	/** Atténuation des sons de la machine. */
	UPROPERTY(EditAnywhere, Category = "Fan|Audio")
	TObjectPtr<USoundAttenuation> MachineAttenuation;

	/** Event : sons, puis poussée des objets et du joueur dans le souffle. */
	virtual void Tick(float DeltaSeconds) override;

	/** Event : clic gauche quand le ventilateur est équipé, allume ou éteint. */
	virtual void UseToolPrimary() override;

protected:
	/** Event : le ventilateur est équipable. */
	virtual void BeginPlay() override;

private:
	/** Joue les sons quand l'état change. */
	void UpdateRunAudio();

	/** Allume ou coupe l'effet de vent (composant « WindVFX ») selon l'état du ventilateur. */
	void UpdateWindEffects();

	/** Pousse les objets physiques et le joueur présents dans la zone « Capsule ». */
	void ApplyWind(float DeltaSeconds);

	/** Vrai si rien de fixe ne coupe le souffle entre le ventilateur et ce composant. */
	bool IsExposed(const UPrimitiveComponent* Target) const;

	/** Fait glisser le joueur au sol, avec un peu d'inertie à l'entrée et à la sortie du vent. */
	void DriftPlayer(const FVector& TargetDrift, float DeltaSeconds);

	/** Boucle sonore en cours. */
	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> RunAudio;

	/** Joueur en cours de poussée. */
	TWeakObjectPtr<ACharacter> PushedPlayer;

	/** Vitesse de glissement actuelle du joueur. */
	FVector PlayerDrift = FVector::ZeroVector;

	/** État allumé à la frame précédente. */
	bool bPrevActive = false;
};
