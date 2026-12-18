// Objet ramassable de base (ancienne logique de BP_ItemBase).
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SFInteractable.h"
#include "SFItemBase.generated.h"

class UStaticMesh;
class UStaticMeshComponent;

UCLASS()
class SPELLFORGE_API ASFItemBase : public AActor, public ISFInteractable
{
	GENERATED_BODY()

public:
	/** Active le Tick pour les objets qui en ont besoin. */
	ASFItemBase();

	/** Nom de l'objet. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	FText ItemName;

	/** Description de l'objet. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	FText ItemDescription;

	/** Mesh associé à l'objet. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	TObjectPtr<UStaticMesh> ItemMesh;

	/** Vrai si l'objet peut être équipé en main. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	bool bEquippable = false;
	
	/** Vrai quand la construction est attrapable. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Build")
	bool bGrabable = true;

	/** Vrai quand la construction touche un sol constructible. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Build")
	bool bIsTouchingGround = false;

	/** Décalage de position quand l'objet est équipé. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	FVector LocationOffset = FVector::ZeroVector;

	/** Décalage de rotation quand l'objet est équipé. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	FRotator RotationOffset = FRotator::ZeroRotator;

	/** Renvoie le composant mesh « StaticMesh » du Blueprint. */
	UStaticMeshComponent* GetItemMeshComponent() const;

	/** Active ou coupe la profondeur personnalisée de chaque mesh de l'objet. */
	void SetOutline(bool bOn);

	/** Allume le contour de l'objet visé. */
	UFUNCTION(BlueprintCallable, Category = "Item")
	void OutlineStart();

	/** Éteint le contour de l'objet visé. */
	UFUNCTION(BlueprintCallable, Category = "Item")
	void OutlineEnd();

	/** Event : lancé par le joueur, ajoute une vitesse dans la direction de la caméra. */
	virtual void ThrowObject(float ThrowForce) override;

private:
	/** Composant mesh mis en cache. */
	mutable TWeakObjectPtr<UStaticMeshComponent> CachedMesh;
};
