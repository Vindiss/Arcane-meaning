// Kit de pont suspendu (consommable de la boutique) : deux clics gauches posent les ancrages, clic droit annule.
#pragma once

#include "CoreMinimal.h"
#include "SFToolBase.h"
#include "SFBridgeKit.generated.h"

class ASFSuspendedBridge;
class UMaterialInterface;
class UStaticMesh;
class UStaticMeshComponent;
class UTextRenderComponent;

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

	/** Rayon interdit autour de l'axe de l'ascenseur (cm) ; la demi-largeur du pont s'y ajoute. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bridge|ZoneInterdite", meta = (ClampMin = "0"))
	float ElevatorClearRadius = 350.f;

	/** Message affiché quand la pose coupe le trajet de l'ascenseur. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bridge|ZoneInterdite")
	FText BlockedText = NSLOCTEXT("SFBridge", "ElevatorPath", "Trajet de l'ascenseur");

	/** Forme du repère de visée (posé à plat sur la surface). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bridge|Viseur")
	TObjectPtr<UStaticMesh> MarkerMesh;

	/** Taille du repère de visée (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bridge|Viseur")
	FVector MarkerSize = FVector(60.f, 60.f, 4.f);

	/** Matériau du repère quand la pose est possible (vert). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bridge|Viseur")
	TObjectPtr<UMaterialInterface> ValidMaterial;

	/** Matériau du repère et de l'aperçu quand la pose est refusée (rouge). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bridge|Viseur")
	TObjectPtr<UMaterialInterface> RefusedMaterial;

	/** Taille du message de refus (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bridge|Viseur")
	float TextSize = 22.f;

	/** Vrai si le pont tendu entre ces deux points coupe la zone de l'ascenseur (même point pour un ancrage seul). */
	UFUNCTION(BlueprintPure, Category = "Bridge")
	bool CrossesElevatorPath(const FVector& Start, const FVector& End) const;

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
	/** Lance la visée depuis la caméra ; faux si aucune surface n'est touchée. */
	bool TraceAim(FHitResult& OutHit) const;

	/** Affiche le repère vert ou rouge sous la visée, avec le message de refus éventuel. */
	void UpdateMarker(const FHitResult& Hit, bool bValid, bool bBlocked);

	/** Cache le repère et le message. */
	void HideMarker();

	/** Crée le repère et le message au premier besoin. */
	void CreateMarker();

	/** Repère de visée. */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Marker;

	/** Message de refus au-dessus du repère. */
	UPROPERTY(Transient)
	TObjectPtr<UTextRenderComponent> Label;

	/** Vrai si l'aperçu affiché est teinté en rouge. */
	bool bPreviewRefused = false;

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
