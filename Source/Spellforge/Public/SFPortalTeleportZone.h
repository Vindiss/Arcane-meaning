// Zone de traversée du portail : téléporte ce qui passe de la face avant à la face arrière.
#pragma once

#include "CoreMinimal.h"
#include "Components/BoxComponent.h"
#include "SFPortalTeleportZone.generated.h"

class AActor;
class ASFPortal;

/** Un acteur vient d'être téléporté de Source vers Destination. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FSFPortalTeleportedSignature, AActor*, Actor, ASFPortal*, Source, ASFPortal*, Destination);

/**
 * Boîte posée sur l'ouverture d'un portail d'entrée. UpdateTeleport suit chaque acteur dedans
 * (le joueur par sa caméra) et le téléporte quand il franchit le plan. Dans BP_Portal : Tick -> UpdateTeleport.
 */
UCLASS(Blueprintable, ClassGroup = (Portal), meta = (BlueprintSpawnableComponent))
class SPELLFORGE_API USFPortalTeleportZone : public UBoxComponent
{
	GENERATED_BODY()

public:
	USFPortalTeleportZone();

	/** Moitié de la largeur de l'ouverture (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Portal Teleport")
	float OpeningHalfWidth = 58.f;

	/** Bas de l'ouverture, depuis le pied du portail (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Portal Teleport")
	float OpeningBottom = 32.f;

	/** Haut de l'ouverture, depuis le pied du portail (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Portal Teleport")
	float OpeningTop = 218.f;

	/** Appelé quand un acteur a traversé. */
	UPROPERTY(BlueprintAssignable, Category = "Portal Teleport")
	FSFPortalTeleportedSignature OnActorTeleported;

	/** Suit les acteurs de la zone et téléporte ceux qui franchissent le plan (à appeler à chaque Tick). */
	UFUNCTION(BlueprintCallable, Category = "Portal Teleport")
	void UpdateTeleport();

	/** Téléporte tout de suite un acteur vers la sortie, avec sa vitesse et son orientation. */
	UFUNCTION(BlueprintCallable, Category = "Portal Teleport")
	bool TeleportActor(AActor* Actor);

private:
	/** Point qui sert à savoir de quel côté est l'acteur (la caméra pour le joueur). */
	FVector GetReferencePoint(const AActor* Actor) const;

	/** Vrai si ce point du monde est dans l'ouverture du portail. */
	bool IsInsideOpening(const FVector& WorldPoint) const;

	/** Dernier côté du plan connu de chaque acteur de la zone (positif = devant). */
	TMap<TWeakObjectPtr<AActor>, float> LastSide;
};
