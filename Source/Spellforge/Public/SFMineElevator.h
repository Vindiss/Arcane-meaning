// Ascenseur de mine : une vieille cabine qui transporte le joueur entre les étages, commandée par des boutons.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SFMineElevator.generated.h"

class ASFElevatorButton;
class UAudioComponent;
class UBoxComponent;
class UInstancedStaticMeshComponent;
class UPointLightComponent;
class USoundAttenuation;
class USoundBase;
class UStaticMesh;
class UStaticMeshComponent;

/** Ce que fait la cabine. */
UENUM(BlueprintType)
enum class ESFElevatorState : uint8
{
	Idle,
	Closing,
	Moving,
	Opening
};

/**
 * L'acteur se place au sol de l'étage du haut, au milieu du puits, l'axe X vers la salle.
 * La cabine n'a que les boutons de StartButtons : les autres étages s'ouvrent en fixant le bouton de leur numéro.
 * Chaque étage a un bouton d'appel, toujours là : on ne reste jamais coincé en bas.
 */
UCLASS()
class SPELLFORGE_API ASFMineElevator : public AActor
{
	GENERATED_BODY()

public:
	ASFMineElevator();

	/** Hauteur de chaque étage par rapport à l'acteur, du haut vers le bas (cm). Le premier est l'étage 1. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elevator")
	TArray<float> Stops = { 0.f, -2160.f };

	/** Numéros des boutons déjà fixés au début du jeu. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elevator")
	TArray<int32> StartButtons = { 1 };

	/** Étage où la cabine attend au début du jeu. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elevator", meta = (ClampMin = "1"))
	int32 StartFloor = 1;

	/** Vitesse moyenne de la cabine (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elevator", meta = (ClampMin = "50", ClampMax = "1000"))
	float Speed = 230.f;

	/** Durée d'ouverture ou de fermeture des grilles (s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elevator", meta = (ClampMin = "0.2"))
	float GateTime = 1.1f;

	/** Hauteur dont les grilles se lèvent (cm). */
	UPROPERTY(EditAnywhere, Category = "Elevator")
	float GateLift = 215.f;

	/** Secousses de la cabine pendant le trajet (cm). Le décor bouge, pas le sol sous le joueur. */
	UPROPERTY(EditAnywhere, Category = "Elevator")
	float Shake = 0.7f;

	/** Hauteur de la poulie au-dessus de l'étage 1 (cm). */
	UPROPERTY(EditAnywhere, Category = "Elevator")
	float WheelHeight = 520.f;

	/** Bouton utilisé pour la cabine et les appels. */
	UPROPERTY(EditAnywhere, Category = "Elevator|Look")
	TSubclassOf<ASFElevatorButton> ButtonClass;

	UPROPERTY(EditAnywhere, Category = "Elevator|Look")
	TObjectPtr<UStaticMesh> GateMesh;

	/** Encadrement de la porte d'un étage. */
	UPROPERTY(EditAnywhere, Category = "Elevator|Look")
	TObjectPtr<UStaticMesh> PortalMesh;

	/** Tableau de la cabine : neuf cases numérotées, trois par rangée. */
	UPROPERTY(EditAnywhere, Category = "Elevator|Look")
	TObjectPtr<UStaticMesh> PanelMesh;

	/** Emplacement vide d'un bouton du tableau. */
	UPROPERTY(EditAnywhere, Category = "Elevator|Look")
	TObjectPtr<UStaticMesh> SocketMesh;

	/** Plaque du bouton d'appel, à chaque étage. */
	UPROPERTY(EditAnywhere, Category = "Elevator|Look")
	TObjectPtr<UStaticMesh> CallPlateMesh;

	/** Chiffres 1 à 9 des pancartes. */
	UPROPERTY(EditAnywhere, Category = "Elevator|Look")
	TArray<TObjectPtr<UStaticMesh>> SignDigits;

	/** Montants du puits (un tronçon) et cadre horizontal. */
	UPROPERTY(EditAnywhere, Category = "Elevator|Look")
	TObjectPtr<UStaticMesh> PostMesh;

	UPROPERTY(EditAnywhere, Category = "Elevator|Look")
	TObjectPtr<UStaticMesh> RingMesh;

	/** Longueur d'un tronçon de montants (cm). */
	UPROPERTY(EditAnywhere, Category = "Elevator|Look", meta = (ClampMin = "50"))
	float PostLength = 200.f;

	UPROPERTY(EditAnywhere, Category = "Elevator|Audio")
	TObjectPtr<USoundBase> PressSound;

	UPROPERTY(EditAnywhere, Category = "Elevator|Audio")
	TObjectPtr<USoundBase> PlaceSound;

	UPROPERTY(EditAnywhere, Category = "Elevator|Audio")
	TObjectPtr<USoundBase> GateSound;

	/** Choc du départ et de l'arrivée. */
	UPROPERTY(EditAnywhere, Category = "Elevator|Audio")
	TObjectPtr<USoundBase> ClunkSound;

	/** Treuil, en boucle pendant le trajet. */
	UPROPERTY(EditAnywhere, Category = "Elevator|Audio")
	TObjectPtr<USoundBase> MoveLoop;

	UPROPERTY(EditAnywhere, Category = "Elevator|Audio")
	TObjectPtr<USoundAttenuation> Attenuation;

	/** Étage où se trouve la cabine, ou celui qu'elle quitte pendant un trajet. */
	UFUNCTION(BlueprintPure, Category = "Elevator")
	int32 GetCurrentFloor() const { return CurrentFloor; }

	UFUNCTION(BlueprintPure, Category = "Elevator")
	ESFElevatorState GetState() const { return State; }

	/** Vrai si la cabine attend à cet étage, grilles ouvertes ou en train de s'ouvrir. */
	UFUNCTION(BlueprintPure, Category = "Elevator")
	bool IsAt(int32 Floor) const { return CurrentFloor == Floor && (State == ESFElevatorState::Idle || State == ESFElevatorState::Opening); }

	/** Vrai si la cabine est en route vers cet étage. */
	UFUNCTION(BlueprintPure, Category = "Elevator")
	bool IsGoingTo(int32 Floor) const { return TargetFloor == Floor && (State == ESFElevatorState::Closing || State == ESFElevatorState::Moving); }

	/** Vrai si le bouton de cet étage est fixé dans la cabine. */
	UFUNCTION(BlueprintPure, Category = "Elevator")
	bool HasButton(int32 Floor) const;

	/** Envoie la cabine à cet étage. Faux si elle est occupée ou déjà là. */
	UFUNCTION(BlueprintCallable, Category = "Elevator")
	bool GoToFloor(int32 Floor);

	/** Fixe ce bouton dans la cabine. Faux si son emplacement n'existe pas ou est déjà pris. */
	UFUNCTION(BlueprintCallable, Category = "Elevator")
	bool InstallButton(ASFElevatorButton* Button);

	/** Milieu du sol de la cabine, dans le monde. */
	UFUNCTION(BlueprintPure, Category = "Elevator")
	FVector GetCabinLocation() const;

	/** Emplacement vide de cet étage, ou nul s'il n'existe pas ou s'il est pris. */
	USceneComponent* GetFreeSocket(int32 Floor) const;

	/** Un bouton fixé vient d'être appuyé. */
	void PressButton(ASFElevatorButton* Button);

	/** Un bouton vient de finir sa pose. */
	void OnButtonPlaced(ASFElevatorButton* Button);

	/** Event : construit les portes, le puits et les emplacements. */
	virtual void OnConstruction(const FTransform& Transform) override;

	/** Event : grilles, trajet, corde et secousses. */
	virtual void Tick(float DeltaSeconds) override;

protected:
	/** Event : pose les boutons de départ et les boutons d'appel. */
	virtual void BeginPlay() override;

private:
	UStaticMeshComponent* AddPiece(UStaticMesh* Mesh, USceneComponent* Parent, const FTransform& Where);
	UBoxComponent* MakeWall(const TCHAR* Name, const FVector& Center, const FVector& Extent);
	ASFElevatorButton* SpawnButton(int32 Floor, USceneComponent* Socket, bool bCall);
	float GetStop(int32 Floor) const;
	void SetCabinHeight(float Height);
	void SetGates(float Opening);
	void SetState(ESFElevatorState NewState);
	void PlayAt(USoundBase* Sound, float Volume = 1.f, float Pitch = 1.f) const;

	/** Vrai si un personnage est dans le passage : les grilles l'attendent. */
	bool IsDoorwayBlocked() const;

	/** Partie mobile : son sol est à la hauteur de l'étage. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> Cabin;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> CabinMesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> CabinGate;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Lantern;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UPointLightComponent> LanternLight;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Rope;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Wheel;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Headframe;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UInstancedStaticMeshComponent> Posts;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UInstancedStaticMeshComponent> Rings;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UAudioComponent> MoveAudio;

	/** Mur invisible devant la cabine : présent dès que les grilles ne sont plus ouvertes. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UBoxComponent> CabinFront;

	/** Pièces recréées à chaque construction. Gardées avec le niveau : en jeu, la construction n'est pas refaite. */
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Pieces;

	/** Par étage : grille et plaque d'appel. Les neuf emplacements du tableau existent toujours, même sans étage. */
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Gates;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Sockets;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> CallPlates;

	/** Boutons fixés dans la cabine, par étage. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<ASFElevatorButton>> Buttons;

	ESFElevatorState State = ESFElevatorState::Idle;
	int32 CurrentFloor = 1;
	int32 TargetFloor = 1;
	float CabinHeight = 0.f;
	float StartHeight = 0.f;
	float Elapsed = 0.f;
	float GateOpening = 1.f;
};
