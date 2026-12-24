// Kit de pont suspendu (consommable de la boutique) : deux clics gauches posent les ancrages, clic droit annule.
#pragma once

#include "CoreMinimal.h"
#include "SFToolBase.h"
#include "SFBridgeKit.generated.h"

class ASFSuspendedBridge;

UCLASS()
class SPELLFORGE_API ASFBridgeKit : public ASFToolBase
{
	GENERATED_BODY()

public:
	/** Règle les temps de recharge et la classe de pont par défaut. */
	ASFBridgeKit();

	/** Classe de pont créée (mettre BP_SuspendedBridge). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bridge")
	TSubclassOf<ASFSuspendedBridge> BridgeClass;

	/** Longueur minimale du pont (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bridge", meta = (ClampMin = "50"))
	float MinLength = 200.f;

	/** Longueur maximale du pont (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bridge", meta = (ClampMin = "100"))
	float MaxLength = 1500.f;

	/** Pente maximale entre les deux ancrages (degrés). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bridge", meta = (ClampMin = "0", ClampMax = "45"))
	float MaxSlope = 30.f;

	/** Portée de la visée pour poser un ancrage (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bridge", meta = (ClampMin = "200"))
	float Range = 2000.f;

	/** Vrai quand le premier ancrage est posé. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Bridge")
	bool bHasStart = false;

	/** Vrai quand le point visé donne un pont valide. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Bridge")
	bool bAimValid = false;

	/** Event Blueprint : retour visuel ou sonore selon la validité de la visée (aucune logique). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Bridge")
	void OnAimChanged(bool bValid);

	/** Event : met à jour l'aperçu du pont tant que le premier ancrage est posé. */
	virtual void Tick(float DeltaSeconds) override;

	/** Event : supprime l'aperçu si le kit disparaît. */
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

protected:
	/** Clic gauche : pose le premier ancrage, puis le pont. */
	virtual void PrimaryUse() override;

	/** Clic droit : annule le premier ancrage. */
	virtual void SecondaryUse() override;

private:
	/** Vise une surface à peu près horizontale depuis la caméra ; faux si rien de posable. */
	bool TraceAnchor(FVector& OutPoint) const;

	/** Vrai si la distance et la pente entre les deux ancrages sont acceptées. */
	bool IsSpanValid(const FVector& Start, const FVector& End) const;

	/** Oublie le premier ancrage et détruit l'aperçu. */
	void Cancel();

	/** Vrai si le joueur tient ce kit en main. */
	bool IsInPlayerHands() const;

	/** Premier ancrage posé. */
	FVector StartAnchor = FVector::ZeroVector;

	/** Dernier point d'aperçu construit. */
	FVector PreviewEnd = FVector::ZeroVector;

	/** Pont d'aperçu, sans collision. */
	UPROPERTY(Transient)
	TObjectPtr<ASFSuspendedBridge> Preview;
};
