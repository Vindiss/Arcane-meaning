// SpellForge - ascenseur (sf-04) : la louche suspendue qui emporte les minerais à la surface.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/SFCoreTypes.h"
#include "Elevator/SFElevatorTypes.h"
#include "SFElevator.generated.h"

class ASFElevatorStop;
class UBoxComponent;
class UStaticMeshComponent;
class USFEconomySubsystem;
class USFEventsSubsystem;
class USFProgressionSubsystem;

/**
 * Diffusé à chaque changement d'état de l'ascenseur, avec les étages.
 * Déclenché par ASFElevator à son initialisation, à chaque départ, à l'arrivée en haut et à l'arrivée à un étage.
 * La surface porte le numéro ASFElevatorStop::SurfaceFloor (-1).
 * @param NewState      Nouvel état.
 * @param CurrentFloor  Étage où se trouve l'ascenseur, ou celui qu'il vient de quitter pendant un trajet.
 * @param TargetFloor   Étage visé (égal à CurrentFloor à l'arrêt).
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FSFOnElevatorFloorStateSignature, ESFElevatorState, NewState, int32, CurrentFloor, int32, TargetFloor);

/**
 * Diffusé pour chaque unité vendue par cet ascenseur.
 * Déclenché par ASFElevator à son arrivée à la surface, juste avant la destruction de l'objet.
 * @param Ore    Minerai vendu.
 * @param Value  Argent obtenu.
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FSFOnElevatorOreSoldSignature, const FSFOreInstance&, Ore, int64, Value);

/**
 * Ascenseur unique partagé par tous les étages.
 * Il n'a pas d'inventaire : sa capacité est son volume physique, et seul ce qui est encore dans CatchVolume
 * à l'arrivée en haut est vendu. Les arrêts (ASFElevatorStop) placés dans le niveau lui donnent les positions.
 */
UCLASS()
class SPELLFORGE_API ASFElevator : public AActor
{
	GENERATED_BODY()

public:
	/** Constructeur : crée la racine, le mesh de la louche et le volume de détection (profil SF_ElevatorCatch). */
	ASFElevator();

	/** Début de partie : récupère les subsystems de la GameInstance et appelle InitializeElevator. */
	virtual void BeginPlay() override;

	/**
	 * Fait avancer le cycle à chaque image.
	 * @param DeltaSeconds  Temps écoulé depuis l'image précédente.
	 */
	virtual void Tick(float DeltaSeconds) override;

	/**
	 * Recense les arrêts du niveau, place l'ascenseur à la surface (bStartAtSurface) ou à l'étage débloqué le plus
	 * profond, et passe en Receiving.
	 * Appelée par BeginPlay ; les tests l'appellent après SetSubsystems.
	 */
	void InitializeElevator();

	/**
	 * Remplace les subsystems de la GameInstance (tests d'automatisation, monde sans GameInstance).
	 * @param InEconomy      Porte-monnaie crédité à la vente.
	 * @param InEvents       Bus d'événements.
	 * @param InProgression  Progression consultée pour les étages débloqués.
	 */
	void SetSubsystems(USFEconomySubsystem* InEconomy, USFEventsSubsystem* InEvents, USFProgressionSubsystem* InProgression);

	/**
	 * Avance le cycle : déplacement, durée de vente, pause avant un appel mémorisé. Appelée par Tick et par les tests.
	 * @param DeltaSeconds  Durée à simuler, en secondes.
	 */
	void AdvanceElevator(float DeltaSeconds);

	/**
	 * Ce que ferait le levier d'un arrêt s'il était actionné maintenant, sans rien changer.
	 * @param Stop  Arrêt du levier.
	 * @return Action prévue.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Elevator")
	ESFElevatorLeverAction GetLeverAction(const ASFElevatorStop* Stop) const;

	/**
	 * Actionne l'ascenseur depuis un arrêt : départ, appel immédiat ou appel mémorisé.
	 * @param Stop  Arrêt du levier actionné.
	 * @return Action effectuée (Arriving, AlreadyQueued et Unavailable ne changent rien).
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Elevator")
	ESFElevatorLeverAction UseLever(ASFElevatorStop* Stop);

	/**
	 * État actuel.
	 * @return État du cycle.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Elevator")
	ESFElevatorState GetElevatorState() const { return State; }

	/**
	 * Étage où se trouve l'ascenseur (ou qu'il vient de quitter).
	 * @return Numéro d'étage ; -1 à la surface ou si l'ascenseur n'est pas initialisé.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Elevator")
	int32 GetCurrentFloor() const;

	/**
	 * Étage visé.
	 * @return Numéro d'étage ; -1 pour la surface. Égal à GetCurrentFloor à l'arrêt.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Elevator")
	int32 GetTargetFloor() const;

	/** Diffusé à chaque changement d'état (voir FSFOnElevatorFloorStateSignature). */
	UPROPERTY(BlueprintAssignable, Category = "SpellForge|Elevator")
	FSFOnElevatorFloorStateSignature OnElevatorStateChanged;

	/** Diffusé pour chaque unité vendue (voir FSFOnElevatorOreSoldSignature). */
	UPROPERTY(BlueprintAssignable, Category = "SpellForge|Elevator")
	FSFOnElevatorOreSoldSignature OnOreSold;

	/** Durée de la montée vers la surface (GDD §8.2). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "SpellForge|Elevator", meta = (ClampMin = "0", Units = "s"))
	float GoingUpDuration = 10.f;

	/** Durée de la descente depuis la surface (GDD §8.2). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "SpellForge|Elevator", meta = (ClampMin = "0", Units = "s"))
	float GoingDownDuration = 10.f;

	/** Durée d'un trajet d'appel entre deux étages, quelle que soit la distance. */
	// TODO-DESIGN : valeur provisoire
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "SpellForge|Elevator", meta = (ClampMin = "0", Units = "s"))
	float CallTravelDuration = 10.f;

	/** Temps passé en haut après la vente, avant de redescendre (sons et effets). */
	// TODO-DESIGN : valeur provisoire
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "SpellForge|Elevator", meta = (ClampMin = "0", Units = "s"))
	float SellingDuration = 1.f;

	/** Temps d'attente à un étage avant de servir un appel mémorisé. */
	// TODO-DESIGN : valeur provisoire
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "SpellForge|Elevator", meta = (ClampMin = "0", Units = "s"))
	float QueuedCallPauseDuration = 3.f;

	/** Adoucissement du départ et de l'arrivée (1 : vitesse constante). Trop fort, les minerais décollent. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "SpellForge|Elevator", meta = (ClampMin = "1", ClampMax = "4"))
	float TravelEaseExponent = 2.f;

	/** Si vrai, l'ascenseur attend à la surface au lancement du jeu (il faut l'appeler depuis un étage) ; sinon il attend à l'étage le plus profond débloqué. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "SpellForge|Elevator")
	bool bStartAtSurface = true;

protected:
	/** Racine déplacée entre les arrêts. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SpellForge|Elevator")
	TObjectPtr<USceneComponent> Root;

	/** Mesh de la louche, choisi dans le Blueprint. Sa collision doit être creuse. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SpellForge|Elevator")
	TObjectPtr<UStaticMeshComponent> ScoopMesh;

	/** Volume qui délimite ce qui est vendu en haut ; à ajuster à l'intérieur de la louche. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SpellForge|Elevator")
	TObjectPtr<UBoxComponent> CatchVolume;

private:
	/**
	 * Lance un trajet vers un arrêt et diffuse le nouvel état.
	 * @param Destination  Arrêt visé.
	 */
	void StartTrip(ASFElevatorStop* Destination);

	/** Termine le trajet en cours : vente à la surface, réception à un étage. */
	void FinishTrip();

	/** Après la vente : rejoint le premier appel en attente, sinon l'étage débloqué le plus profond. */
	void LeaveSurface();

	/** Vend tout ce qui implémente ISFSellable dans CatchVolume, puis détruit ces objets. */
	void SellContents();

	/**
	 * Cherche les composants SF_Ore et SF_Grabbable qui touchent CatchVolume.
	 * @param OutComponents  Composants trouvés.
	 */
	void GetCaughtComponents(TArray<UPrimitiveComponent*>& OutComponents) const;

	/** Réveille les objets physiques de la cabine pour qu'ils ne restent pas endormis en l'air. */
	void WakeContents();

	/**
	 * Change d'état et le diffuse (délégué de l'acteur et USFEventsSubsystem).
	 * @param NewState  Nouvel état.
	 */
	void SetState(ESFElevatorState NewState);

	/**
	 * Étage débloqué le plus profond.
	 * @return Arrêt d'étage débloqué au numéro le plus élevé, ou nullptr.
	 */
	ASFElevatorStop* FindDeepestUnlockedStop() const;

	/** Porte-monnaie crédité à la vente. */
	UPROPERTY(Transient)
	TObjectPtr<USFEconomySubsystem> Economy;

	/** Bus d'événements de jeu. */
	UPROPERTY(Transient)
	TObjectPtr<USFEventsSubsystem> Events;

	/** Progression consultée pour les étages débloqués. */
	UPROPERTY(Transient)
	TObjectPtr<USFProgressionSubsystem> Progression;

	/** Arrêts d'étage du niveau. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<ASFElevatorStop>> FloorStops;

	/** Arrêt de la surface. */
	UPROPERTY(Transient)
	TObjectPtr<ASFElevatorStop> SurfaceStop;

	/** Arrêt occupé, ou quitté pendant un trajet. */
	UPROPERTY(Transient)
	TObjectPtr<ASFElevatorStop> CurrentStop;

	/** Arrêt visé (égal à CurrentStop à l'arrêt). */
	UPROPERTY(Transient)
	TObjectPtr<ASFElevatorStop> TargetStop;

	/** Appels en attente, dans l'ordre d'arrivée, sans doublon. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<ASFElevatorStop>> PendingCalls;

	/** État du cycle. */
	ESFElevatorState State = ESFElevatorState::Receiving;

	/** Temps écoulé dans le trajet, la vente ou la pause en cours. */
	float StateElapsed = 0.f;

	/** Durée du trajet en cours. */
	float TripDuration = 0.f;

	/** Position de départ du trajet en cours. */
	FVector TripStartLocation = FVector::ZeroVector;
};
