// Chariot de vente à minerais (ancien BP_Ascenseur).
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Curves/CurveFloat.h"
#include "Engine/HitResult.h"
#include "SFSellCart.generated.h"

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
class SPELLFORGE_API ASFSellCart : public AActor
{
	GENERATED_BODY()

public:
	/** Active le Tick. */
	ASFSellCart();

	/** Hauteur d'élévation (non utilisée par le Blueprint d'origine). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SellCart")
	float HeightElevation = 0.f;

	/**
	 * Courbe du trajet : le temps va de 0 à 1 et la valeur de 0 (départ) à 1 (arrivée).
	 * Vide : démarrage et arrêt progressifs.
	 */
	UPROPERTY(EditAnywhere, Category = "SellCart")
	TObjectPtr<UCurveFloat> MoveEaseCurve;

	/** Vitesse moyenne du chariot de vente, en cm par seconde : elle fixe la durée du trajet. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SellCart", meta = (ClampMin = "1"))
	float MoveSpeed = 300.f;

	/** Durée minimale d'un trajet, en secondes, même sur une courte distance. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SellCart", meta = (ClampMin = "0.1"))
	float MinMoveDuration = 1.5f;

	/** Altitude (Z) où le chariot de vente monte vendre son chargement : au-dessus de tous les étages. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SellCart")
	float SellHeight = 3000.f;

	/** Vrai : le chariot de vente part vendre seul, sans levier (amélioration à acheter). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SellCart|Auto")
	bool bAutoSell = false;

	/** En automatique, part aussitôt que ce nombre d'objets est chargé. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SellCart|Auto", meta = (ClampMin = "1", EditCondition = "bAutoSell"))
	int32 AutoSellCount = 10;

	/** En automatique, part aussi si rien n'est arrivé depuis ce délai (s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SellCart|Auto", meta = (ClampMin = "0.5", EditCondition = "bAutoSell"))
	float AutoSellDelay = 8.f;

	/** Nombre de maillons : la chaîne doit dépasser le haut du puits quand le chariot est à l'étage le plus bas. */
	UPROPERTY(EditAnywhere, Category = "SellCart|Chain", meta = (ClampMin = "1", ClampMax = "200"))
	int32 ChainLinks = 51;

	/** Décalage de départ de la chaîne. */
	UPROPERTY(EditAnywhere, Category = "SellCart|Chain")
	FVector ChainLocation = FVector::ZeroVector;

	/** Mesh d'un maillon de chaîne. */
	UPROPERTY(EditAnywhere, Category = "SellCart|Chain")
	TObjectPtr<UStaticMesh> ChainMesh;

	/** Matériaux de la chaîne (vide : ceux du mesh). */
	UPROPERTY(EditAnywhere, Category = "SellCart|Chain")
	TArray<TObjectPtr<UMaterialInterface>> ChainMaterials;

	/** Profil de collision de la chaîne. */
	UPROPERTY(EditAnywhere, Category = "SellCart|Chain")
	FName ChainCollisionProfile = TEXT("BlockAllDynamic");

	/** Faux : les maillons de la chaîne ne projettent pas d'ombre. */
	UPROPERTY(EditAnywhere, Category = "SellCart|Chain")
	bool bChainCastShadow = false;

	/** Son de succès (minerai ajouté). */
	UPROPERTY(EditAnywhere, Category = "SellCart|Audio")
	TObjectPtr<USoundBase> SuccessSound;

	/** Son d'échec (minerai retiré). */
	UPROPERTY(EditAnywhere, Category = "SellCart|Audio")
	TObjectPtr<USoundBase> FailureSound;

	/** Son de déplacement. */
	UPROPERTY(EditAnywhere, Category = "SellCart|Audio")
	TObjectPtr<USoundBase> MoveSound;

	/** Son d'argent gagné. */
	UPROPERTY(EditAnywhere, Category = "SellCart|Audio")
	TObjectPtr<USoundBase> MoneySound;

	/** Vrai tant que le chariot de vente est en mouvement. */
	UFUNCTION(BlueprintPure, Category = "SellCart")
	bool IsMoving() const { return bMoving; }

	/** Vrai si le chariot de vente est à l'arrêt à cette altitude (à Tolerance près). */
	UFUNCTION(BlueprintPure, Category = "SellCart")
	bool IsStoppedAt(float Height, float Tolerance = 10.f) const;

	/** Vrai si au moins un objet est prêt à être vendu. */
	UFUNCTION(BlueprintPure, Category = "SellCart")
	bool HasItemsToSell() const;

	/** Nombre d'objets dans le chariot de vente, lingots chauds compris. */
	UFUNCTION(BlueprintPure, Category = "SellCart")
	int32 GetLoadCount() const { return ItemsInCart.Num() + HotIngots.Num(); }

	/** Appelle le chariot de vente à cette altitude. Renvoie faux s'il est déjà en mouvement ou déjà là. */
	UFUNCTION(BlueprintCallable, Category = "SellCart")
	bool CallToHeight(float Height);

	/** Envoie le chariot de vente vendre son chargement, puis il revient à son étage. Faux s'il bouge ou s'il est vide. */
	UFUNCTION(BlueprintCallable, Category = "SellCart")
	bool SendToSell();

	/** Event : construit la chaîne. */
	virtual void OnConstruction(const FTransform& Transform) override;

	/** Event : fait avancer le mouvement du chariot de vente. */
	virtual void Tick(float DeltaSeconds) override;

protected:
	/** Event : mémorise la position de départ et branche la zone. */
	virtual void BeginPlay() override;

private:
	/** Lance un trajet vers cette altitude ; Action dit quoi faire à l'arrivée. */
	void StartMove(float TargetHeight, bool bSellOnArrival);

	/** Vend le chargement puis ramène le chariot de vente à son étage. */
	void SellAndReturn();

	/** Ajoute un minerai ou un lingot refroidi au chargement. */
	void ItemAdded(ASFItemBase* Item);

	/** Retire un objet du chargement. */
	void ItemRemoved(ASFItemBase* Item);

	/** Compte les lingots qui ont refroidi dans le chariot de vente. */
	void CountCooledIngots();

	/** Attache le chargement (objets comptés et lingots chauds) au chariot de vente pour le trajet. */
	void AttachCargo();

	/** Rend leur physique aux objets attachés pour le trajet. */
	void ReleaseRiders();

	/** Event : un minerai ou un lingot entre dans le chariot de vente. */
	UFUNCTION()
	void OnBoxBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	/** Event : un minerai sort du chariot de vente. */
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
	TArray<TObjectPtr<ASFItemBase>> ItemsInCart;

	/** Lingots posés dans le chariot de vente mais encore chauds. */
	TArray<TWeakObjectPtr<ASFIngotBase>> HotIngots;

	/** Objets attachés au chariot de vente le temps du trajet. */
	TArray<TWeakObjectPtr<ASFItemBase>> Riders;

	/** Lecture du trajet : de 0 à 1 sur la durée du trajet, la courbe donne la progression. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UTimelineComponent> MoveTimeline;

	/** Event : avance le chariot de vente selon la progression du trajet (0 à 1). */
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

	/** Altitude de l'étage d'où le chariot de vente est parti vendre : il y revient après la vente. */
	float ReturnZ = 0.f;
};
