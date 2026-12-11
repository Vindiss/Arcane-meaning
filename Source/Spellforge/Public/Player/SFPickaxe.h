// SpellForge - pioche du joueur (sf-02).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/SFGrabbable.h"
#include "SFPickaxe.generated.h"

class ASFCharacter;
class UStaticMeshComponent;

/**
 * Pioche posée dans le niveau. C'est un objet saisissable comme les autres (ISFGrabbable), mais une fois ramassée
 * elle est tenue en main comme un outil au lieu d'être portée en physique : le clic sert alors à frapper les
 * gisements (ISFMineable). Le Blueprint enfant porte le mesh (avec une collision simple), l'animation et les sons.
 */
UCLASS()
class SPELLFORGE_API ASFPickaxe : public AActor, public ISFGrabbable
{
	GENERATED_BODY()

public:
	/** Constructeur : crée le mesh racine, avec le profil de collision SF_Grabbable. */
	ASFPickaxe();

	/**
	 * La pioche se ramasse tant que personne ne la tient.
	 * @return true si elle est libre.
	 */
	virtual bool CanBeGrabbed_Implementation() const override;

	/**
	 * Met la pioche en main : coupe la physique et l'attache à la main du porteur.
	 * Appelée par USFGrabComponent au ramassage. Ne pas réimplémenter en Blueprint : utiliser OnEquipped.
	 * @param Grabber  Personnage qui ramasse.
	 */
	virtual void OnGrabbed_Implementation(AActor* Grabber) override;

	/**
	 * Détache la pioche, la pose devant le porteur et la laisse tomber.
	 * Appelée par USFGrabComponent au lâcher. Ne pas réimplémenter en Blueprint : utiliser OnDropped.
	 * @param Velocity  Vitesse initiale (cm/s), zéro pour un simple lâcher.
	 */
	virtual void OnGrabReleased_Implementation(FVector Velocity) override;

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
	 * Déclenché quand le joueur prend la pioche en main (OnGrabbed). Pour le son et l'animation.
	 * @param Character  Porteur.
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "SpellForge|Pickaxe")
	void OnEquipped(ASFCharacter* Character);

	/** Déclenché quand le joueur lâche la pioche (OnGrabReleased). */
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

	/** Distance devant la vue à laquelle la pioche lâchée est posée, en cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Pickaxe", meta = (ClampMin = "0", Units = "cm"))
	float DropDistance = 80.f;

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

	/** Instant du dernier coup (temps du monde). */
	double LastSwingTime = -1.0e9;

	/** Minuterie de l'impact en attente. */
	FTimerHandle ImpactTimer;
};
