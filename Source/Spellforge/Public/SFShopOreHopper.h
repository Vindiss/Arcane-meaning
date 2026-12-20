// Trémie magique (chaudron) : reçoit les minerais des objectifs de livraison qui débloquent les articles de la boutique.
// Elle porte un écran (widget UMG) pour la liste des ressources et une boule qui clignote tant qu'un article reste à débloquer.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SFShopOreHopper.generated.h"

class UBoxComponent;
class UMaterialInstanceDynamic;
class UNiagaraSystem;
class UPrimitiveComponent;
class URotatingMovementComponent;
class USoundBase;
class UStaticMeshComponent;
class UWidgetComponent;
struct FHitResult;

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

	/** Vrai tant qu'au moins un article de la boutique reste à débloquer (la boule clignote). */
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

	/** Event : un article vient d'être débloqué ; recalcule l'état de la boule. */
	UFUNCTION()
	void OnSlotUnlockedHandler(FName SlotId);

	/** Recompte les emplacements encore verrouillés et met à jour le clignotement. */
	void RefreshUnlockableState();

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
