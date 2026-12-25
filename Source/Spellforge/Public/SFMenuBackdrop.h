// Fond animé du menu principal : charge un étage à la fois, y promène la caméra, puis passe au suivant.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SFMenuBackdrop.generated.h"

class UCameraComponent;
class ULevelStreamingDynamic;

/** Un point du trajet de la caméra. */
USTRUCT(BlueprintType)
struct FSFMenuCameraPoint
{
	GENERATED_BODY()

	/** Position de la caméra. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Menu")
	FVector Location = FVector::ZeroVector;

	/** Point regardé. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Menu")
	FVector LookAt = FVector::ZeroVector;
};

/** Un étage montré derrière le menu. */
USTRUCT(BlueprintType)
struct FSFMenuStage
{
	GENERATED_BODY()

	/** Nom de l'étage (transmis à l'Event OnStageShown). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Menu")
	FText Name;

	/** Level à afficher. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Menu")
	TSoftObjectPtr<UWorld> Level;

	/** Trajet de la caméra (au moins un point), parcouru pendant toute la durée de l'étage. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Menu")
	TArray<FSFMenuCameraPoint> CameraPath;

	/** Angle de vue horizontal de la caméra. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Menu", meta = (ClampMin = "20", ClampMax = "120"))
	float FieldOfView = 70.f;

	/** Zone montrée (vue de dessus) : ce qui dépasse le sol en dehors est masqué. Laisser vide pour tout montrer. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Menu")
	FBox2D VisibleArea = FBox2D(ForceInit);
};

UCLASS()
class SPELLFORGE_API ASFMenuBackdrop : public AActor
{
	GENERATED_BODY()

public:
	/** Constructeur : caméra du menu. */
	ASFMenuBackdrop();

	/** Étages montrés, dans l'ordre ; la liste boucle. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Menu")
	TArray<FSFMenuStage> Stages;

	/** Temps passé sur chaque étage (secondes). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Menu", meta = (ClampMin = "5"))
	float SecondsPerStage = 60.f;

	/** Durée du fondu au noir entre deux étages (secondes). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Menu", meta = (ClampMin = "0"))
	float FadeSeconds = 1.5f;

	/** Attente dans le noir une fois l'étage affiché, le temps que l'éclairage se stabilise (secondes). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Menu", meta = (ClampMin = "0"))
	float SettleSeconds = 0.5f;

	/** Event : démarre la visite. */
	virtual void BeginPlay() override;

	/** Event : avance la caméra et enchaîne les étages. */
	virtual void Tick(float DeltaSeconds) override;

protected:
	/** Event Blueprint (habillage seulement) : un nouvel étage apparaît. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Menu")
	void OnStageShown(const FText& StageName);

private:
	/** Caméra qui filme les étages. */
	UPROPERTY(VisibleAnywhere, Category = "Menu")
	TObjectPtr<UCameraComponent> Camera;

	/** Level de l'étage en cours. */
	UPROPERTY(Transient)
	TObjectPtr<ULevelStreamingDynamic> CurrentLevel;

	/** Numéro de l'étage en cours. */
	int32 StageIndex = INDEX_NONE;

	/** Temps écoulé depuis l'apparition de l'étage. */
	float StageTime = 0.f;

	/** Temps écoulé depuis que le level est visible, tant qu'on reste dans le noir. */
	float SettleTime = 0.f;

	/** Vrai tant que le level n'est pas encore montré. */
	bool bLoading = false;

	/** Vrai quand le fondu de sortie est lancé. */
	bool bFadingOut = false;

	/** Retire l'étage en cours et charge le suivant. */
	void LoadStage(int32 Index);

	/** Montre l'étage chargé : masque ce qui sort du cadre puis lance le fondu d'entrée. */
	void ShowStage();

	/** Place la caméra sur le trajet (0 = début, 1 = fin). */
	void UpdateCamera(float Alpha);

	/** Lance un fondu de l'image 3D (le menu reste affiché par-dessus). */
	void Fade(float From, float To, float Duration);
};
