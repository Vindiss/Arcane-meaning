// Trémie magique (chaudron) : reçoit les minerais des objectifs de livraison qui débloquent les articles de la boutique.
// Elle porte un écran (widget UMG) pour la liste des ressources et une boule qui clignote tant qu'un article reste à débloquer.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SFShopObjectiveTypes.h"
#include "SFShopOreHopper.generated.h"

class UBoxComponent;
class UMaterialInstanceDynamic;
class UNiagaraSystem;
class ASFShopSlot;
class UPrimitiveComponent;
class URotatingMovementComponent;
class USoundBase;
class UStaticMeshComponent;
class UWidgetComponent;
struct FHitResult;

/** Diffusé quand l'objectif en cours ou sa progression change (l'écran se met à jour). */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FSFOnHopperObjectiveChanged);

UCLASS()
class SPELLFORGE_API ASFShopOreHopper : public AActor
{
	GENERATED_BODY()

public:
	/** Crée le chaudron (mesh à renseigner), la boule, l'écran UI et le volume de livraison. */
	ASFShopOreHopper();

	/** Effet joué quand un minerai est avalé. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hopper")
	TObjectPtr<UNiagaraSystem> SwallowEffect;

	/** Son joué quand un minerai est avalé. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hopper")
	TObjectPtr<USoundBase> SwallowSound;

	/** Hauteur minimale tirée au hasard pour le son d'avalement (1 = son d'origine). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hopper|Audio", meta = (ClampMin = "0.1", ClampMax = "4"))
	float SwallowPitchMin = 0.85f;

	/** Hauteur maximale tirée au hasard pour le son d'avalement. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hopper|Audio", meta = (ClampMin = "0.1", ClampMax = "4"))
	float SwallowPitchMax = 1.18f;

	/** Volume du son d'avalement. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hopper|Audio", meta = (ClampMin = "0"))
	float SwallowVolume = 1.f;

	/** Étage de la boutique : le chaudron prend alors ses objectifs dans la table (0 : liste Objectives réglée à la main). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hopper|Objectives", meta = (ClampMin = "0"))
	int32 ShopFloor = 0;

	/** Objectifs de cette boutique, dans l'ordre : un seul est en cours à la fois, le suivant s'ouvre quand le précédent est terminé. */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Hopper|Objectives")
	TArray<TObjectPtr<ASFShopSlot>> Objectives;

	/** L'objectif en cours ou sa progression vient de changer. */
	UPROPERTY(BlueprintAssignable, Category = "Hopper|Objectives")
	FSFOnHopperObjectiveChanged OnObjectiveChanged;

	/** Emplacement dont l'objectif est en cours (le premier non débloqué de la liste), ou nul s'il n'en reste aucun. */
	UFUNCTION(BlueprintPure, Category = "Hopper|Objectives")
	ASFShopSlot* GetCurrentObjective() const;

	/** Lignes à afficher à l'écran : les exigences de l'objectif en cours avec leur progression. */
	UFUNCTION(BlueprintCallable, Category = "Hopper|Objectives")
	TArray<FSFShopObjectiveEntry> GetCurrentEntries() const;

	/** Effet visuel/sonore : une géode ne compte pas pour l'objectif en cours et reste dans le chaudron (aucune logique ici). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Hopper|Effects")
	void OnOreRejected(AActor* Ore);

	/** Couleur d'émission de la boule (multipliée par l'intensité du clignotement). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hopper|Orb")
	FLinearColor OrbColor = FLinearColor(0.6f, 0.3f, 2.5f, 1.f);

	/** Vitesse du clignotement de la boule (radians par seconde). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hopper|Orb", meta = (ClampMin = "0.1"))
	float OrbPulseSpeed = 3.f;

	/** Intensité minimale de la boule quand elle clignote. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hopper|Orb", meta = (ClampMin = "0"))
	float OrbMinIntensity = 0.2f;

	/** Intensité maximale de la boule quand elle clignote. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hopper|Orb", meta = (ClampMin = "0"))
	float OrbMaxIntensity = 1.5f;

	/** Intensité fixe de la boule quand plus aucun article n'est à débloquer. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hopper|Orb", meta = (ClampMin = "0"))
	float OrbIdleIntensity = 0.1f;

	/** Nom du paramètre vectoriel d'émission dans le matériau de la boule. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hopper|Orb")
	FName OrbEmissiveParameter = TEXT("EmissiveColor");

	/** Numéro d'emplacement de matériau de la boule à animer. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hopper|Orb", meta = (ClampMin = "0"))
	int32 OrbMaterialIndex = 0;

	/** Vrai tant qu'un objectif reste à accomplir (la boule clignote). */
	UFUNCTION(BlueprintPure, Category = "Hopper")
	bool HasLockedSlots() const { return bHasLockedSlots; }

	/** Effet visuel/sonore : l'état « il reste des articles à débloquer » vient de changer (aucune logique ici). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Hopper|Effects")
	void OnUnlockableStateChanged(bool bHasLocked);

	/** Event : fait clignoter la boule tant que des articles sont à débloquer. */
	virtual void Tick(float DeltaSeconds) override;

protected:
	/** Event : branche la détection des minerais, crée le matériau de la boule et écoute les déblocages. */
	virtual void BeginPlay() override;

	/** Event : se désabonne des déblocages. */
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/** Event : un objet entre dans l'entonnoir ; un minerai est compté puis avalé. */
	UFUNCTION()
	void OnDeliveryBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	/** Event : un article vient d'être débloqué ; passe à l'objectif suivant et recalcule la boule. */
	UFUNCTION()
	void OnSlotUnlockedHandler(FName SlotId);

	/** Cherche l'objectif en cours, met à jour le clignotement et prévient l'écran. */
	void RefreshUnlockableState();

	/** Remplit Objectives avec les emplacements de l'étage, triés selon l'ordre de la table. */
	void BuildObjectivesFromTable();

	/** Vrai une fois les objectifs lus dans la table. */
	bool bObjectivesBuilt = false;

	/** Relie le widget de l'écran à ce chaudron. */
	void LinkScreenWidget();

	/** Applique une intensité d'émission à la boule. */
	void ApplyOrbIntensity(float Intensity);

	/** Chaudron de la trémie. */
	UPROPERTY(VisibleAnywhere, Category = "Hopper")
	TObjectPtr<UStaticMeshComponent> Body;

	/** Liquide violet du chaudron : disque à spirales qui tourne en continu. */
	UPROPERTY(VisibleAnywhere, Category = "Hopper")
	TObjectPtr<UStaticMeshComponent> Liquid;

	/** Fait tourner le liquide (vitesse réglable dans RotationRate du composant, Yaw négatif = sens inverse des aiguilles). */
	UPROPERTY(VisibleAnywhere, Category = "Hopper")
	TObjectPtr<URotatingMovementComponent> LiquidSpin;

	/** Boule lumineuse au sommet du panneau. */
	UPROPERTY(VisibleAnywhere, Category = "Hopper")
	TObjectPtr<UStaticMeshComponent> Orb;

	/** Écran du panneau : affiche le widget de la liste des ressources (classe à choisir dans le Blueprint). */
	UPROPERTY(VisibleAnywhere, Category = "Hopper")
	TObjectPtr<UWidgetComponent> ScreenWidget;

	/** Volume de livraison, placé dans l'ouverture du chaudron. */
	UPROPERTY(VisibleAnywhere, Category = "Hopper")
	TObjectPtr<UBoxComponent> DeliveryVolume;

	/** Matériau dynamique de la boule. */
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> OrbMaterial;

	/** Vrai tant qu'un article reste à débloquer. */
	bool bHasLockedSlots = false;

	/** Vrai après le premier calcul de l'état (pour notifier au démarrage). */
	bool bStateInitialized = false;

	/** Minuterie du premier calcul (les emplacements lisent leur état mémorisé dans leur BeginPlay). */
	FTimerHandle InitialRefreshTimer;
};
