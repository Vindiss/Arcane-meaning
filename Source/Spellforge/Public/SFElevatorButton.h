// Bouton de l'ascenseur de mine. Détaché, c'est un objet qu'on porte ; approché de son emplacement, il se fixe.
#pragma once

#include "CoreMinimal.h"
#include "SFItemBase.h"
#include "SFElevatorButton.generated.h"

class ASFMineElevator;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UStaticMesh;
class UStaticMeshComponent;

UCLASS()
class SPELLFORGE_API ASFElevatorButton : public ASFItemBase
{
	GENERATED_BODY()

public:
	ASFElevatorButton();

	/** Étage où ce bouton envoie l'ascenseur. Le bouton ne va que dans l'emplacement de ce numéro. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elevator", meta = (ClampMin = "1", ClampMax = "9"))
	int32 FloorNumber = 2;

	/** Chiffres 1 à 9, dans l'ordre. */
	UPROPERTY(EditAnywhere, Category = "Elevator|Look")
	TArray<TObjectPtr<UStaticMesh>> DigitMeshes;

	/** Chiffre lumineux : le paramètre « Glow » règle son intensité. */
	UPROPERTY(EditAnywhere, Category = "Elevator|Look")
	TObjectPtr<UMaterialInterface> DigitMaterial;

	/** Lumière du chiffre au repos, et tant que l'ascenseur va à cet étage. */
	UPROPERTY(EditAnywhere, Category = "Elevator|Look")
	float IdleGlow = 0.35f;

	UPROPERTY(EditAnywhere, Category = "Elevator|Look")
	float PressedGlow = 6.f;

	/** Distance à laquelle l'emplacement attrape le bouton (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elevator", meta = (ClampMin = "10"))
	float SnapDistance = 45.f;

	/** Vrai quand le bouton est fixé à un ascenseur. */
	UFUNCTION(BlueprintPure, Category = "Elevator")
	bool IsInstalled() const { return Elevator != nullptr; }

	/** Vrai si c'est un bouton d'appel, posé à un étage et non dans la cabine. */
	UFUNCTION(BlueprintPure, Category = "Elevator")
	bool IsCallButton() const { return bCallButton; }

	ASFMineElevator* GetElevator() const { return Elevator; }

	/** Fixe le bouton : il suit ce composant et ne se ramasse plus. bAnimate : il glisse jusqu'à sa place. */
	void Install(ASFMineElevator* NewElevator, USceneComponent* Socket, bool bCall, bool bAnimate);

	/** Event : met le bon chiffre sur le bouton. */
	virtual void OnConstruction(const FTransform& Transform) override;

	/** Event : cherche son emplacement, ou anime l'appui. */
	virtual void Tick(float DeltaSeconds) override;

	/** Event : appuie sur le bouton (touche d'activation). */
	virtual void ToggleOnOff() override;

protected:
	virtual void BeginPlay() override;

private:
	/** Cherche un emplacement libre à portée. */
	void LookForSocket();

	/** Corps du bouton : ce nom est celui que cherche ASFItemBase. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Body;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Digit;

	UPROPERTY(Transient)
	TObjectPtr<ASFMineElevator> Elevator;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> DigitGlow;

	bool bCallButton = false;

	/** Place du bouton au début de la pose, et temps écoulé (négatif : posé). */
	FTransform PlacedFrom;
	float PlacedFor = -1.f;

	/** Temps depuis l'appui, négatif au repos. */
	float PressedFor = -1.f;
	float Glow = 0.f;
};
