// SpellForge - pioche du joueur (sf-02).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/SFInteractable.h"
#include "SFPickaxe.generated.h"

class ASFCharacter;
class UStaticMeshComponent;

/**
 * Pioche posée dans le niveau : le joueur la ramasse (interaction), la tient en main et frappe les gisements (ISFMineable).
 * Le Blueprint enfant porte le mesh (avec une collision simple), l'animation et les sons.
 */
UCLASS()
class SPELLFORGE_API ASFPickaxe : public AActor, public ISFInteractable
{
	GENERATED_BODY()

public:
	/** Constructeur : crée le mesh racine, avec le profil de collision SF_Grabbable. */
	ASFPickaxe();

	/**
	 * Ramasse la pioche : appelée par l'interaction du joueur.
	 * @param InteractingActor  Personnage qui ramasse.
	 */
	virtual void Interact_Implementation(AActor* InteractingActor) override;

	/**
	 * Texte affiché quand la pioche est visée.
	 * @return « Ramasser la pioche ».
	 */
	virtual FText GetInteractionText_Implementation() const override;

	/**
	 * La pioche se ramasse si elle est au sol et que le personnage n'en tient pas déjà une.
	 * @param InteractingActor  Acteur qui souhaite ramasser.
	 * @return true si le ramassage est possible.
	 */
	virtual bool CanInteract_Implementation(AActor* InteractingActor) const override;

	/**
	 * Met la pioche en main : coupe la physique et l'attache au point donné. Appelée par ASFCharacter::EquipPickaxe.
	 * @param Character     Nouveau porteur.
	 * @param AttachParent  Composant porteur (mesh des bras ou caméra).
	 * @param SocketName    Socket de la main ; NAME_None pour une attache à la caméra.
	 */
	void AttachToCharacter(ASFCharacter* Character, USceneComponent* AttachParent, FName SocketName);

	/**
	 * Détache la pioche et la laisse tomber. Appelée par ASFCharacter::DropPickaxe.
	 * @param Location  Position de sortie.
	 * @param Velocity  Vitesse initiale (cm/s).
	 */
	void DetachFromCharacter(const FVector& Location, const FVector& Velocity);

	/**
	 * Range ou ressort la pioche (rangée pendant que le joueur porte un objet).
	 * @param bNewStowed  true pour la masquer et interdire de frapper.
	 */
	void SetStowed(bool bNewStowed);

	/**
	 * Donne un coup de pioche si elle est en main et que le délai entre deux coups est écoulé.
	 * L'impact a lieu après ImpactDelay.
	 * @return true si le coup est parti.
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Pickaxe")
	bool Swing();

	/**
	 * Applique l'impact d'un coup sur la cible d'une trace : appelle ISFMineable avec les dégâts et la chance
	 * de brillance du niveau d'amélioration courant.
	 * @param Hit  Résultat de trace.
	 * @return true si une cible minable a été frappée.
	 */
	bool ApplyHit(const FHitResult& Hit);

	/**
	 * Indique si un personnage tient la pioche.
	 * @return true si elle est en main.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Pickaxe")
	bool IsEquipped() const { return Wielder != nullptr; }

	/**
	 * Indique si la pioche est rangée.
	 * @return true si le porteur tient un objet.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Pickaxe")
	bool IsStowed() const { return bStowed; }

	/**
	 * Déclenché quand le joueur met la pioche en main (AttachToCharacter). Pour le son et l'animation.
	 * @param Character  Porteur.
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "SpellForge|Pickaxe")
	void OnEquipped(ASFCharacter* Character);

	/** Déclenché quand le joueur lâche la pioche (DetachFromCharacter). */
	UFUNCTION(BlueprintImplementableEvent, Category = "SpellForge|Pickaxe")
	void OnDropped();

	/** Déclenché au départ de chaque coup (Swing). Pour l'animation. */
	UFUNCTION(BlueprintImplementableEvent, Category = "SpellForge|Pickaxe")
	void OnSwingStarted();

	/**
	 * Déclenché à l'impact quand le coup touche quelque chose (ApplyHit). Pour le son et les VFX.
	 * @param Hit           Point d'impact.
	 * @param bHitMineable  true si la cible est un gisement.
	 * @param bProducedOre  true si ce coup a fait apparaître une géode.
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "SpellForge|Pickaxe")
	void OnSwingImpact(const FHitResult& Hit, bool bHitMineable, bool bProducedOre);

	/** Dégâts selon le niveau de Upgrade.Pickaxe.Damage (index = niveau). */
	// TODO-DESIGN : valeur provisoire (docs/balancing/propositions-demo.md)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Pickaxe")
	TArray<float> DamageByUpgradeLevel = { 25.f, 50.f, 100.f, 200.f };

	/** Chance de brillance (0-1) selon le niveau de Upgrade.Pickaxe.Shiny (index = niveau). */
	// TODO-DESIGN : valeur provisoire (docs/balancing/propositions-demo.md)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Pickaxe")
	TArray<float> ShinyChanceByUpgradeLevel = { 0.05f, 0.10f, 0.15f };

	/** Intervalle minimal entre deux coups. */
	// TODO-DESIGN : valeur provisoire (docs/balancing/propositions-demo.md)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Pickaxe", meta = (ClampMin = "0", Units = "s"))
	float SwingInterval = 0.6f;

	/** Délai entre le départ du coup et l'impact, à caler sur l'animation. */
	// TODO-DESIGN : valeur provisoire
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Pickaxe", meta = (ClampMin = "0", Units = "s"))
	float ImpactDelay = 0.2f;

	/** Portée de la frappe depuis la vue, en cm. */
	// TODO-DESIGN : valeur provisoire
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Pickaxe", meta = (ClampMin = "0", Units = "cm"))
	float MiningRange = 250.f;

	/** Position dans la main, relative au socket. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Pickaxe")
	FTransform SocketGripOffset = FTransform::Identity;

	/** Position à l'écran, relative à la caméra, utilisée sans socket de main. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Pickaxe")
	FTransform CameraGripOffset = FTransform(FVector(50.f, 25.f, -30.f));

protected:
	/** Mesh de la pioche (racine). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SpellForge|Pickaxe")
	TObjectPtr<UStaticMeshComponent> ToolMesh;

private:
	/** Trace depuis la vue du porteur à l'instant de l'impact et applique le coup. */
	void PerformImpact();

	/** Personnage qui tient la pioche. */
	UPROPERTY(Transient)
	TObjectPtr<ASFCharacter> Wielder;

	/** true quand la pioche est rangée. */
	bool bStowed = false;

	/** Instant du dernier coup (temps du monde). */
	double LastSwingTime = -1.0e9;

	/** Minuterie de l'impact en attente. */
	FTimerHandle ImpactTimer;
};
