// Prototype : trémie de puits. Retient les minerais derrière une trappe tant que le chariot de vente n'est pas là.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SFShaftHopper.generated.h"

class ASFSellCart;
class UPrimitiveComponent;
class USoundAttenuation;
class USoundBase;

UCLASS()
class SPELLFORGE_API ASFShaftHopper : public AActor
{
	GENERATED_BODY()

public:
	ASFShaftHopper();

	/** Chariot de vente à remplir. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hopper")
	TObjectPtr<ASFSellCart> SellCart;

	/** Altitude du chariot de vente à cet étage. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hopper")
	float DockHeight = 0.f;

	/** La trappe se referme quand le chariot de vente contient ce nombre d'objets. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hopper", meta = (ClampMin = "1"))
	int32 CartCapacity = 12;

	/** Déplacement de la trappe ouverte, dans le repère de la trémie. */
	UPROPERTY(EditAnywhere, Category = "Hopper")
	FVector OpenOffset = FVector(0.f, 0.f, 60.f);

	/** Durée d'ouverture ou de fermeture (s). */
	UPROPERTY(EditAnywhere, Category = "Hopper", meta = (ClampMin = "0.05"))
	float GateTime = 0.35f;

	/** Son de la trappe. */
	UPROPERTY(EditAnywhere, Category = "Hopper|Audio")
	TObjectPtr<USoundBase> GateSound;

	/** Atténuation du son. */
	UPROPERTY(EditAnywhere, Category = "Hopper|Audio")
	TObjectPtr<USoundAttenuation> SoundAttenuation;

	/** Event : ouvre ou ferme la trappe. */
	virtual void Tick(float DeltaSeconds) override;

protected:
	/** Event : retrouve la trappe. */
	virtual void BeginPlay() override;

private:
	/** Réveille les minerais retenus : un corps endormi ne glisserait pas. */
	void WakeContents() const;

	/** Trappe, composant « GateMesh » du Blueprint. */
	UPROPERTY(Transient)
	TObjectPtr<UPrimitiveComponent> Gate;

	/** Position fermée de la trappe. */
	FVector ClosedLocation = FVector::ZeroVector;

	/** Ouverture actuelle (0 fermée, 1 ouverte). */
	float Opening = 0.f;

	/** État visé à la frame précédente. */
	bool bWasOpen = false;
};
