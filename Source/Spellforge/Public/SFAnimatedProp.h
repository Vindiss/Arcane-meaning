// Décor animé (lévitation, rotation, balancement, respiration, lueur, rebond au contact).
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SFAnimatedProp.generated.h"

class UStaticMeshComponent;
class UPointLightComponent;
class UBoxComponent;
class UMaterialInstanceDynamic;

/**
 * Acteur de décor animé par le code. Chaque effet est désactivé quand son amplitude vaut 0.
 * Les réglages se font dans les Class Defaults des Blueprints enfants.
 */
UCLASS()
class SPELLFORGE_API ASFAnimatedProp : public AActor
{
	GENERATED_BODY()

public:
	/** Crée les composants : racine, mesh, lumière et zone de contact. */
	ASFAnimatedProp();

	/** Event : avance les animations à chaque image. */
	virtual void Tick(float DeltaSeconds) override;

	/** Active ou fige toutes les animations du décor. */
	UFUNCTION(BlueprintCallable, Category = "Animation")
	void SetAnimationEnabled(bool bEnabled);

	/** Lance le rebond d'écrasement (coussins de mousse). */
	UFUNCTION(BlueprintCallable, Category = "Animation")
	void PlayStepReaction();

protected:
	/** Event : mémorise la pose de repos, prépare les matériaux et la zone de contact. */
	virtual void BeginPlay() override;

	/** Event : un personnage entre dans la zone de contact. */
	UFUNCTION()
	void OnStepZoneBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	/** Event Blueprint : son ou particules au moment du rebond (visuel et sonore uniquement). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Animation")
	void OnStepReaction();

	/** Racine fixe, posée dans le niveau. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> Root;

	/** Mesh animé. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** Lumière facultative, qui suit le mesh et pulse avec la lueur (cachée par défaut). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UPointLightComponent> Light;

	/** Zone qui déclenche le rebond quand on marche dessus. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UBoxComponent> StepZone;

	/** Amplitude verticale de la lévitation, en cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation|Levitation", meta = (ClampMin = "0"))
	float FloatAmplitude = 0.f;

	/** Durée d'un aller-retour de lévitation, en secondes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation|Levitation", meta = (ClampMin = "0.1"))
	float FloatPeriod = 4.f;

	/** Vitesse de rotation sur l'axe vertical, en degrés par seconde. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation|Rotation")
	float SpinSpeed = 0.f;

	/** Angle maximal de balancement, en degrés. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation|Balancement", meta = (ClampMin = "0"))
	float SwayAngle = 0.f;

	/** Durée d'un balancement, en secondes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation|Balancement", meta = (ClampMin = "0.1"))
	float SwayPeriod = 6.f;

	/** Gonflement de la respiration (0.03 = 3 %). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation|Respiration", meta = (ClampMin = "0"))
	float BreathAmount = 0.f;

	/** Durée d'une respiration, en secondes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation|Respiration", meta = (ClampMin = "0.1"))
	float BreathPeriod = 5.f;

	/** Variation de la lueur (0.4 = plus ou moins 40 %). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation|Lueur", meta = (ClampMin = "0", ClampMax = "1"))
	float GlowPulseAmount = 0.f;

	/** Durée d'une pulsation de lueur, en secondes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation|Lueur", meta = (ClampMin = "0.1"))
	float GlowPeriod = 3.f;

	/** Scintillement irrégulier ajouté à la lueur. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation|Lueur", meta = (ClampMin = "0", ClampMax = "1"))
	float FlickerAmount = 0.f;

	/** Vitesse du scintillement. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation|Lueur", meta = (ClampMin = "0"))
	float FlickerSpeed = 6.f;

	/** Paramètre scalaire d'intensité des matériaux lumineux. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation|Lueur")
	FName GlowParameterName = TEXT("Intensity");

	/** Décale chaque exemplaire au hasard pour éviter qu'ils bougent ensemble. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	bool bRandomPhase = true;

	/** Longueur d'onde en cm : si > 0, la phase dépend de la position et une vague parcourt les décors. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation", meta = (ClampMin = "0"))
	float WaveLength = 0.f;

	/** Ne calcule l'animation que si le décor a été affiché récemment (à couper pour les plateformes). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	bool bOnlyWhenVisible = true;

	/** Active le rebond quand un personnage marche sur le décor. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation|Rebond")
	bool bReactToStep = false;

	/** Écrasement maximal du rebond (0.2 = 20 %). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation|Rebond", meta = (ClampMin = "0", ClampMax = "0.6"))
	float SquashAmount = 0.22f;

	/** Nombre d'oscillations par seconde du rebond. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation|Rebond", meta = (ClampMin = "0.1"))
	float SquashFrequency = 2.2f;

	/** Vitesse à laquelle le rebond s'éteint. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation|Rebond", meta = (ClampMin = "0.1"))
	float SquashDamping = 3.5f;

private:
	/** Matériaux dynamiques qui possèdent le paramètre de lueur. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> GlowMaterials;

	/** Intensité d'origine de chaque matériau lumineux. */
	TArray<float> GlowBaseValues;

	/** Pose de repos du mesh, relative à la racine. */
	FTransform RestTransform;

	/** Intensité d'origine de la lumière. */
	float LightBaseIntensity = 0.f;

	/** Décalage de phase de cet exemplaire, en radians. */
	float Phase = 0.f;

	/** Temps écoulé depuis le dernier rebond, négatif au repos. */
	float SquashTime = -1.f;

	/** Animations actives ou figées. */
	bool bAnimationEnabled = true;

	/** Calcule la position, la rotation et l'échelle du mesh à l'instant donné. */
	void ApplyMotion(float Time);

	/** Applique la pulsation aux matériaux lumineux et à la lumière. */
	void ApplyGlow(float Time);

	/** Prépare les matériaux dynamiques des emplacements lumineux. */
	void CreateGlowMaterials();

	/** Ajuste la zone de contact à la taille du mesh. */
	void SetupStepZone();
};
