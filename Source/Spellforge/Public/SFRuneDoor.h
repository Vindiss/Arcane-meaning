// Porte à runes (ancienne logique de BP_PorteRunes).
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SFRuneDoor.generated.h"

class UMaterialInstanceDynamic;
class USoundBase;
class UStaticMeshComponent;

class ASFMagicShop;
class UNiagaraSystem;

UCLASS()
class SPELLFORGE_API ASFRuneDoor : public AActor
{
	GENERATED_BODY()

public:
	/** Active le Tick. */
	ASFRuneDoor();

	/** Parchemin qui déclenche la porte. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door")
	TObjectPtr<ASFMagicShop> ScrollActor;

	/** Profondeur des runes sur la feuille. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door")
	float SheetY = 0.f;

	/** Hauteur du centre de la feuille. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door")
	float SheetZ = 0.f;

	/** Échelle de la disposition sur la feuille. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door")
	float LayoutScale = 0.f;

	/** Échelle des runes au départ. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door")
	float StartScale = 0.f;

	/** Délai entre l'allumage de chaque rune. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door")
	float LightGap = 0.f;

	/** Début du vol des runes. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door")
	float FlightStart = 0.f;

	/** Décalage de vol entre runes. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door")
	float FlightStagger = 0.f;

	/** Durée du vol. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door")
	float FlightDuration = 0.f;

	/** Instant de l'impact. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door")
	float ImpactTime = 0.f;

	/** Début des fissures. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door")
	float CrackStart = 0.f;

	/** Durée des fissures. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door")
	float CrackDuration = 0.f;

	/** Début de la dissolution. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door")
	float DissolveStart = 0.f;

	/** Durée de la dissolution. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door")
	float DissolveDuration = 0.f;

	/** Fin de la séquence. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door")
	float EndTime = 0.f;

	/** Amplitude du flottement des runes. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door")
	float WanderAmplitude = 0.f;

	/** Attente d'ouverture du parchemin avant la séquence. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door")
	float ScrollOpenDelay = 0.f;

	/** Son de l'impact. */
	UPROPERTY(EditAnywhere, Category = "Door|FX")
	TObjectPtr<USoundBase> ImpactSound;

	/** Particules de dissolution. */
	UPROPERTY(EditAnywhere, Category = "Door|FX")
	TObjectPtr<UNiagaraSystem> DissolveFX;

	/** Event : lance la séquence d'ouverture. */
	UFUNCTION(BlueprintCallable, Category = "Door")
	void StartSequence();

	/** Event : anime les runes et la porte. */
	virtual void Tick(float DeltaSeconds) override;

protected:
	/** Event : prépare les matériaux et écoute le parchemin. */
	virtual void BeginPlay() override;

private:
	/** Calcule la position de départ des runes sur la feuille. */
	void ComputeStartPositions();

	/** Déplace, tourne, redimensionne et éclaire une rune. */
	void UpdateRune(int32 Index);

	/** Fissures, impact et dissolution de la porte. */
	void UpdateDoorFX();

	/** Ouvre le passage et referme le parchemin. */
	void FinishSequence();

	/** Meshes des runes. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Runes;

	/** Matériaux dynamiques des runes. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> RuneMIDs;

	/** Matériau dynamique de la porte. */
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> DoorMID;

	/** Positions de départ. */
	TArray<FVector> StartLocs;

	/** Positions d'arrivée sur la porte. */
	TArray<FVector> SlotLocal;

	/** Temps de la séquence. */
	float T = 0.f;

	/** Vrai pendant la séquence. */
	bool bRunning = false;

	/** Vrai après l'impact. */
	bool bImpactDone = false;

	/** Vrai après le lancement des particules. */
	bool bDissolveFxDone = false;

	/** Vrai quand la porte est ouverte. */
	bool bFinished = false;
};
