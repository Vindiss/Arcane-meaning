// Ascenseur à minerais (ancienne logique de BP_Ascenseur).
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SFTypes.h"
#include "Curves/CurveFloat.h"
#include "Engine/HitResult.h"
#include "Engine/TimerHandle.h"
#include "SFElevator.generated.h"

class AActor;
class UMaterialInterface;
class UPrimitiveComponent;
class USoundBase;
class UStaticMesh;

class ASFIngotBase;
class ASFItemBase;
class USFGameInstance;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSFOnComboChanged, int32, ComboCount);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FSFOnComboEvent);

UCLASS()
class SPELLFORGE_API ASFElevator : public AActor
{
	GENERATED_BODY()

public:
	/** Active le Tick. */
	ASFElevator();

	/** Durée du combo avec un seul minerai. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elevator")
	float TimerComboMax = 0.f;

	/** Réduction de la durée par minerai supplémentaire. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elevator")
	float TimerComboCoeffDiminution = 0.f;

	/** Durée du combo en cours. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Elevator")
	float TimerComboMaxWithMineral = 0.f;

	/** Nombre de minerais dans l'ascenseur. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Elevator")
	int32 CountMineral = 0;

	/** Hauteur d'élévation (non utilisée par le Blueprint d'origine). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elevator")
	float HeightElevation = 0.f;

	/** Courbe de montée. */
	UPROPERTY(EditAnywhere, Category = "Elevator")
	FRuntimeFloatCurve MoveCurve;

	/** Durée de la montée. */
	UPROPERTY(EditAnywhere, Category = "Elevator")
	float MoveLength = 1.f;

	/** Décalage de départ de la chaîne. */
	UPROPERTY(EditAnywhere, Category = "Elevator|Chain")
	FVector ChainLocation = FVector::ZeroVector;

	/** Mesh d'un maillon de chaîne. */
	UPROPERTY(EditAnywhere, Category = "Elevator|Chain")
	TObjectPtr<UStaticMesh> ChainMesh;

	/** Matériaux de la chaîne (vide : ceux du mesh). */
	UPROPERTY(EditAnywhere, Category = "Elevator|Chain")
	TArray<TObjectPtr<UMaterialInterface>> ChainMaterials;

	/** Profil de collision de la chaîne. */
	UPROPERTY(EditAnywhere, Category = "Elevator|Chain")
	FName ChainCollisionProfile = TEXT("BlockAllDynamic");

	/** Faux : les maillons de la chaîne ne projettent pas d'ombre. */
	UPROPERTY(EditAnywhere, Category = "Elevator|Chain")
	bool bChainCastShadow = false;

	/** Son de succès (minerai ajouté). */
	UPROPERTY(EditAnywhere, Category = "Elevator|Audio")
	TObjectPtr<USoundBase> SuccessSound;

	/** Son d'échec (minerai retiré). */
	UPROPERTY(EditAnywhere, Category = "Elevator|Audio")
	TObjectPtr<USoundBase> FailureSound;

	/** Son de déplacement. */
	UPROPERTY(EditAnywhere, Category = "Elevator|Audio")
	TObjectPtr<USoundBase> MoveSound;

	/** Son d'argent gagné. */
	UPROPERTY(EditAnywhere, Category = "Elevator|Audio")
	TObjectPtr<USoundBase> MoneySound;

	/** Le nombre de minerais a changé. */
	UPROPERTY(BlueprintAssignable)
	FSFOnComboChanged OnComboChanged;

	/** Un combo commence. */
	UPROPERTY(BlueprintAssignable)
	FSFOnComboEvent OnComboStarted;

	/** Le combo est terminé. */
	UPROPERTY(BlueprintAssignable)
	FSFOnComboEvent OnComboFinished;

	/** Renvoie le temps restant avant le départ de l'ascenseur. */
	UFUNCTION(BlueprintCallable, Category = "Elevator")
	float GetComboTimeRemaining() const;

	/** Event : monte l'ascenseur avec les minerais présents. */
	UFUNCTION(BlueprintCallable, Category = "Elevator")
	void ElevatorUp();

	/** Event : redescend l'ascenseur. */
	UFUNCTION(BlueprintCallable, Category = "Elevator")
	void ElevatorDown();

	/** Event : construit la chaîne. */
	virtual void OnConstruction(const FTransform& Transform) override;

	/** Event : fait avancer le mouvement de l'ascenseur. */
	virtual void Tick(float DeltaSeconds) override;

protected:
	/** Event : mémorise la position de départ et branche la zone. */
	virtual void BeginPlay() override;

private:
	/** Vend le chargement et redescend. */
	void ElevatorMechanic();

	/** Ajoute un minerai ou un lingot refroidi au combo et relance le minuteur. */
	void ItemAdded(ASFItemBase* Item);

	/** Retire un objet du combo. */
	void ItemRemoved(ASFItemBase* Item);

	/** Compte les lingots qui ont refroidi dans l'ascenseur. */
	void CountCooledIngots();

	/** Rend leur physique aux lingots chauds qui ont fait l'aller-retour. */
	void ReleaseRiders();

	/** Event : un minerai ou un lingot entre dans l'ascenseur. */
	UFUNCTION()
	void OnBoxBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	/** Event : un minerai sort de l'ascenseur. */
	UFUNCTION()
	void OnBoxEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex);

	/** Minerais et lingots comptés dans le combo. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<ASFItemBase>> ItemsInElevator;

	/** Lingots posés dans l'ascenseur mais encore chauds. */
	TArray<TWeakObjectPtr<ASFIngotBase>> HotIngots;

	/** Lingots chauds attachés à l'ascenseur le temps du trajet. */
	TArray<TWeakObjectPtr<ASFIngotBase>> Riders;

	/** Position de départ. */
	FVector InitLocation = FVector::ZeroVector;

	/** Minuteur du combo. */
	FTimerHandle MineralTimerHandle;

	/** Lecture de la montée. */
	FSFTimeline Move;

	/** Vrai tant que la vente doit se faire à la fin de la montée. */
	bool bMechanicArmed = false;
};
