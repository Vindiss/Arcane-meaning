// Ascenseur à minerais (ancienne logique de BP_Ascenseur).
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Curves/CurveFloat.h"
#include "Engine/HitResult.h"
#include "SFElevator.generated.h"

class AActor;
class UMaterialInterface;
class UPrimitiveComponent;
class USoundBase;
class UStaticMesh;
class UTimelineComponent;

class ASFIngotBase;
class ASFItemBase;
class USFGameInstance;

UCLASS()
class SPELLFORGE_API ASFElevator : public AActor
{
	GENERATED_BODY()

public:
	/** Active le Tick. */
	ASFElevator();

	/** Hauteur d'élévation (non utilisée par le Blueprint d'origine). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elevator")
	float HeightElevation = 0.f;

	/**
	 * Courbe du trajet : le temps va de 0 à 1 et la valeur de 0 (départ) à 1 (arrivée).
	 * Vide : démarrage et arrêt progressifs.
	 */
	UPROPERTY(EditAnywhere, Category = "Elevator")
	TObjectPtr<UCurveFloat> MoveEaseCurve;

	/** Vitesse moyenne de l'ascenseur, en cm par seconde : elle fixe la durée du trajet. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elevator", meta = (ClampMin = "1"))
	float MoveSpeed = 300.f;

	/** Durée minimale d'un trajet, en secondes, même sur une courte distance. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elevator", meta = (ClampMin = "0.1"))
	float MinMoveDuration = 1.5f;

	/** Altitude (Z) où l'ascenseur monte vendre son chargement : au-dessus de tous les étages. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elevator")
	float SellHeight = 3000.f;

	/** Vrai : l'ascenseur part vendre seul, sans levier (amélioration à acheter). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elevator|Auto")
	bool bAutoSell = false;

	/** En automatique, part aussitôt que ce nombre d'objets est chargé. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elevator|Auto", meta = (ClampMin = "1", EditCondition = "bAutoSell"))
	int32 AutoSellCount = 10;

	/** En automatique, part aussi si rien n'est arrivé depuis ce délai (s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elevator|Auto", meta = (ClampMin = "0.5", EditCondition = "bAutoSell"))
	float AutoSellDelay = 8.f;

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

	/** Vrai tant que l'ascenseur est en mouvement. */
	UFUNCTION(BlueprintPure, Category = "Elevator")
	bool IsMoving() const { return bMoving; }

	/** Vrai si l'ascenseur est à l'arrêt à cette altitude (à Tolerance près). */
	UFUNCTION(BlueprintPure, Category = "Elevator")
	bool IsStoppedAt(float Height, float Tolerance = 10.f) const;

	/** Vrai si au moins un objet est prêt à être vendu. */
	UFUNCTION(BlueprintPure, Category = "Elevator")
	bool HasItemsToSell() const;

	/** Nombre d'objets dans l'ascenseur, lingots chauds compris. */
	UFUNCTION(BlueprintPure, Category = "Elevator")
	int32 GetLoadCount() const { return ItemsInElevator.Num() + HotIngots.Num(); }

	/** Appelle l'ascenseur à cette altitude. Renvoie faux s'il est déjà en mouvement ou déjà là. */
	UFUNCTION(BlueprintCallable, Category = "Elevator")
	bool CallToHeight(float Height);

	/** Envoie l'ascenseur vendre son chargement, puis il revient à son étage. Faux s'il bouge ou s'il est vide. */
	UFUNCTION(BlueprintCallable, Category = "Elevator")
	bool SendToSell();

	/** Event : construit la chaîne. */
	virtual void OnConstruction(const FTransform& Transform) override;

	/** Event : fait avancer le mouvement de l'ascenseur. */
	virtual void Tick(float DeltaSeconds) override;

protected:
	/** Event : mémorise la position de départ et branche la zone. */
	virtual void BeginPlay() override;

private:
	/** Lance un trajet vers cette altitude ; Action dit quoi faire à l'arrivée. */
	void StartMove(float TargetHeight, bool bSellOnArrival);

	/** Vend le chargement puis ramène l'ascenseur à son étage. */
	void ElevatorMechanic();

	/** Ajoute un minerai ou un lingot refroidi au chargement. */
	void ItemAdded(ASFItemBase* Item);

	/** Retire un objet du chargement. */
	void ItemRemoved(ASFItemBase* Item);

	/** Compte les lingots qui ont refroidi dans l'ascenseur. */
	void CountCooledIngots();

	/** Attache le chargement (objets comptés et lingots chauds) à l'ascenseur pour le trajet. */
	void AttachCargo();

	/** Rend leur physique aux objets attachés pour le trajet. */
	void ReleaseRiders();

	/** Event : un minerai ou un lingot entre dans l'ascenseur. */
	UFUNCTION()
	void OnBoxBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	/** Event : un minerai sort de l'ascenseur. */
	UFUNCTION()
	void OnBoxEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex);

	/** Départ automatique quand le chargement est complet ou n'augmente plus. */
	void UpdateAutoSell(float DeltaSeconds);

	/** Temps depuis le dernier changement du chargement. */
	float SinceLoadChanged = 0.f;

	/** Chargement à la frame précédente. */
	int32 LastLoadCount = 0;

	/** Minerais et lingots prêts à être vendus. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<ASFItemBase>> ItemsInElevator;

	/** Lingots posés dans l'ascenseur mais encore chauds. */
	TArray<TWeakObjectPtr<ASFIngotBase>> HotIngots;

	/** Objets attachés à l'ascenseur le temps du trajet. */
	TArray<TWeakObjectPtr<ASFItemBase>> Riders;

	/** Lecture du trajet : de 0 à 1 sur la durée du trajet, la courbe donne la progression. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UTimelineComponent> MoveTimeline;

	/** Event : avance l'ascenseur selon la progression du trajet (0 à 1). */
	UFUNCTION()
	void OnMoveUpdate(float Alpha);

	/** Event : le trajet est terminé. */
	UFUNCTION()
	void OnMoveFinished();

	/** Altitude de départ et d'arrivée du trajet en cours. */
	float MoveStartZ = 0.f;
	float MoveTargetZ = 0.f;
	bool bMoving = false;

	/** Vrai si le trajet en cours monte vendre le chargement. */
	bool bSellOnArrival = false;

	/** Altitude de l'étage d'où l'ascenseur est parti vendre : il y revient après la vente. */
	float ReturnZ = 0.f;
};
