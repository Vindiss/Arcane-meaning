// SpellForge - minage (sf-03) : géode, une unité de minerai physique.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/SFCoreTypes.h"
#include "Core/SFGrabbable.h"
#include "Core/SFSellable.h"
#include "SFGeode.generated.h"

class UNiagaraComponent;
class UStaticMeshComponent;

/**
 * Géode : 1 géode = 1 unité de minerai. Coque rocheuse commune (corps physique) et cœur propre au minerai.
 * La pureté pilote un paramètre matériau de la coque, la brillance un paramètre matériau et un effet sur le cœur.
 * Les meshes, matériaux et VFX sont réglés dans le Blueprint enfant.
 */
UCLASS()
class SPELLFORGE_API ASFGeode : public AActor, public ISFGrabbable, public ISFSellable
{
	GENERATED_BODY()

public:
	/** Crée la coque (physique, profil SF_Ore), le cœur et l'effet de brillance. */
	ASFGeode();

	/**
	 * Définit le minerai porté par la géode puis met à jour masse, mesh du cœur et apparence.
	 * @param Ore  Minerai ; la pureté est clampée dans [0, 10].
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Mining")
	void InitializeFromOre(const FSFOreInstance& Ore);

	/**
	 * Applique l'impulsion de sortie du gisement (changement de vitesse, indépendant de la masse).
	 * @param Velocity  Vitesse initiale en cm/s.
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Mining")
	void Launch(const FVector& Velocity);

	/**
	 * Corps physique de la géode.
	 * @return Composant mesh de la coque.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Mining")
	UStaticMeshComponent* GetShellMesh() const { return ShellMesh; }

	/**
	 * Applique le minerai aux composants d'une géode placée dans un niveau ou éditée.
	 * @param Transform  Transform de construction.
	 */
	virtual void OnConstruction(const FTransform& Transform) override;

	/**
	 * Minerai porté par la géode. Appelée par l'ascenseur (sf-04) et la zone de livraison (sf-05).
	 * @return Instance de minerai, pureté dans [0, 10].
	 */
	virtual FSFOreInstance GetOreInstance_Implementation() const override;

	/**
	 * Indique si la géode peut être saisie.
	 * @return true si personne ne la tient.
	 */
	virtual bool CanBeGrabbed_Implementation() const override;

	/**
	 * Mémorise le porteur. Déclenché par le joueur (sf-02) au moment de la prise.
	 * @param Grabber  Acteur qui tient la géode.
	 */
	virtual void OnGrabbed_Implementation(AActor* Grabber) override;

	/**
	 * Libère la géode et applique la vitesse de lancer. Déclenché par le joueur (sf-02) au relâchement.
	 * @param Velocity  Vitesse transmise (cm/s) ; nulle pour un simple lâcher, auquel cas la vitesse n'est pas touchée.
	 */
	virtual void OnGrabReleased_Implementation(FVector Velocity) override;

protected:
	/** Applique masse et apparence au démarrage. */
	virtual void BeginPlay() override;

	/**
	 * Event Blueprint : la géode vient d'être prise (sons, surbrillance). Déclenché par OnGrabbed.
	 * @param Grabber  Acteur qui la tient.
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "SpellForge|Mining")
	void OnGeodeGrabbed(AActor* Grabber);

	/** Event Blueprint : la géode vient d'être lâchée ou lancée. Déclenché par OnGrabReleased. */
	UFUNCTION(BlueprintImplementableEvent, Category = "SpellForge|Mining")
	void OnGeodeReleased();

	/**
	 * Event Blueprint : l'apparence vient d'être mise à jour (réglages visuels supplémentaires). Déclenché par UpdateVisuals.
	 * @param Ore  Minerai porté.
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "SpellForge|Mining")
	void OnGeodeVisualsUpdated(const FSFOreInstance& Ore);

	/** Minerai porté (renseignable à la main pour une géode placée dans un niveau). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, SaveGame, Category = "SpellForge|Mining")
	FSFOreInstance OreInstance;

	/** Coque rocheuse, corps physique de la géode. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SpellForge|Mining")
	TObjectPtr<UStaticMeshComponent> ShellMesh;

	/** Cœur de minerai, sans collision. Son mesh vient de DT_Ores (CoreMesh) s'il y est renseigné. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SpellForge|Mining")
	TObjectPtr<UStaticMeshComponent> CoreMesh;

	/** Effet des géodes brillantes (système Niagara à choisir dans le Blueprint). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SpellForge|Mining")
	TObjectPtr<UNiagaraComponent> ShinyEffect;

	/** Paramètre matériau de la coque qui reçoit la pureté. */
	UPROPERTY(EditDefaultsOnly, Category = "SpellForge|Mining|Visuals")
	FName PurityParameterName = TEXT("Purity");

	/** Facteur appliqué à la pureté avant envoi au matériau (0.1 : le matériau reçoit une part de coque retirée de 0 à 1). */
	UPROPERTY(EditDefaultsOnly, Category = "SpellForge|Mining|Visuals")
	float PurityParameterScale = 0.1f;

	/** Paramètre matériau (coque et cœur) valant 1 pour une géode brillante, 0 sinon. */
	UPROPERTY(EditDefaultsOnly, Category = "SpellForge|Mining|Visuals")
	FName ShinyParameterName = TEXT("Shiny");

	/** Paramètre matériau du cœur qui reçoit la couleur de DT_Ores. */
	UPROPERTY(EditDefaultsOnly, Category = "SpellForge|Mining|Visuals")
	FName CoreColorParameterName = TEXT("CoreColor");

private:
	/** Lit DT_Ores et applique masse, gravité, mesh et couleur du cœur. */
	void ApplyOreDefinition();

	/** Envoie pureté et brillance aux matériaux et active l'effet de brillance. */
	void UpdateVisuals();

	/** Acteur qui tient la géode (nul si libre). */
	TWeakObjectPtr<AActor> Holder;
};
