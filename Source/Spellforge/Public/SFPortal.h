// Portail (ancienne logique de BP_Portal) : on compose les 4 marques d'un autre portail pour les relier un moment.
#pragma once

#include "CoreMinimal.h"
#include "SFBuildBase.h"
#include "Engine/HitResult.h"
#include "SFPortal.generated.h"

class AActor;
class UMaterialInterface;
class UPrimitiveComponent;
class USceneComponent;
class USoundAttenuation;
class USoundBase;

/** Rôle d'un portail pendant une connexion. */
UENUM(BlueprintType)
enum class ESFPortalRole : uint8
{
	/** Celui qui a composé le numéro. */
	Input UMETA(DisplayName = "Appelant"),
	/** Celui qui a été appelé. */
	Output UMETA(DisplayName = "Appelé")
};

/** Résultat d'un numéro composé. */
UENUM(BlueprintType)
enum class ESFDialResult : uint8
{
	Connected,
	CallerOff,
	OwnNumber,
	UnknownNumber,
	TargetOff,
	Busy
};

/**
 * Portail à numéro : Dial() le relie à un autre pendant ConnectionDuration secondes. La surface du portail est le plan local XZ, sa face avant est le +Y de l'acteur.
 * Le rendu (USFPortalViewComponent) et la traversée (USFPortalTeleportZone) sont dans des composants
 * que BP_Portal relie dans son Event Graph.
 */
UCLASS()
class SPELLFORGE_API ASFPortal : public ASFBuildBase
{
	GENERATED_BODY()

public:
	ASFPortal();

	/** Marques du portail : 4 chiffres de 1 à 4, un par marque (ex. 1324). 0 = attribuées au début de la partie. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Portal", meta = (ClampMin = "0", ClampMax = "4444"))
	int32 PortalID = 0;

	/** Matériau d'interface qui dessine les marques dans le carnet (paramètre « Digit » de 1 à 4). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Portal")
	TObjectPtr<UMaterialInterface> RuneUIMaterial;

	/** Vrai dès que ce portail a été appelé avec succès au moins une fois. */
	UPROPERTY(Transient, VisibleInstanceOnly, BlueprintReadOnly, Category = "Portal")
	bool bHasBeenDialed = false;

	/** Son joué quand on allume le portail. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Portal|Audio")
	TObjectPtr<USoundBase> PowerOnSound;

	/** Son d'une pierre runique qui tourne. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Portal|Audio")
	TObjectPtr<USoundBase> DialSound;

	/** Son joué aux deux portails quand ils se relient. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Portal|Audio")
	TObjectPtr<USoundBase> ConnectSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Portal|Audio")
	TObjectPtr<USoundAttenuation> SoundAttenuation;

	/** Couleur propre à ce portail (tourbillon, lumière, cristaux, marques), tirée au début de la partie. */
	UPROPERTY(Transient, VisibleInstanceOnly, BlueprintReadOnly, Category = "Portal")
	FLinearColor PortalColor = FLinearColor::Transparent;

	/** Les autres portails déjà appelés au moins une fois, triés par numéro. */
	UFUNCTION(BlueprintPure, Category = "Portal")
	TArray<ASFPortal*> GetKnownPortals() const;

	/** Règle les 4 pierres d'un coup sur ce numéro. */
	UFUNCTION(BlueprintCallable, Category = "Portal")
	void SetDialCode(int32 Code);

	/** Durée d'une connexion, en secondes. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Portal", meta = (ClampMin = "1.0"))
	float ConnectionDuration = 15.f;

	/** Appelant ou appelé (pendant une connexion). */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Portal")
	ESFPortalRole PortalRole = ESFPortalRole::Input;

	/** Portail relié en ce moment (nullptr hors connexion). */
	UPROPERTY(Transient, VisibleInstanceOnly, BlueprintReadOnly, Category = "Portal")
	TObjectPtr<ASFPortal> LinkedPortal;

	/** Opacité du tourbillon de la surface quand on voit à travers (0 = invisible, 0.95 = surface pleine). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Portal", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float SeeThroughOpacity = 0.12f;

	/** Event : met à jour les effets quand l'état change. */
	virtual void Tick(float DeltaSeconds) override;

	/** Compose un numéro : relie les deux portails si l'autre est allumé et libre. */
	UFUNCTION(BlueprintCallable, Category = "Portal")
	ESFDialResult Dial(int32 Number);

	/** Marques réglées sur le cadran (le numéro à appeler), un chiffre de 1 à 4 par pierre. */
	UPROPERTY(Transient, VisibleInstanceOnly, BlueprintReadOnly, Category = "Portal")
	int32 DialCode = 1111;

	/** Partie du cadran visée : 0 à 3 = une pierre (de haut en bas), 4 = le cristal d'appel, -1 = autre chose. */
	static int32 GetDialPart(const UPrimitiveComponent* Part);

	/** Actionne la partie visée : une pierre passe à la marque suivante, le cristal appelle ou raccroche. */
	UFUNCTION(BlueprintCallable, Category = "Portal")
	bool UseDialPart(const UPrimitiveComponent* Part);

	/** Coupe la connexion en cours (des deux côtés). */
	UFUNCTION(BlueprintCallable, Category = "Portal")
	void HangUp();

	/** Vrai pendant une connexion. */
	UFUNCTION(BlueprintPure, Category = "Portal")
	bool IsConnected() const { return LinkedPortal != nullptr; }

	/** Event : pendant une connexion, la touche d'activation raccroche au lieu d'éteindre. */
	virtual void ToggleOnOff() override;

	/** Portail où l'on ressort, ou nullptr hors connexion. */
	UFUNCTION(BlueprintPure, Category = "Portal")
	ASFPortal* GetDestination() const;

	/** Vrai si ce portail est allumé et relié à un portail allumé. */
	UFUNCTION(BlueprintPure, Category = "Portal")
	bool IsPortalOpen() const;

	/** Normale de la face avant du portail (le côté d'où l'on entre). */
	UFUNCTION(BlueprintPure, Category = "Portal")
	FVector GetPortalNormal() const;

	/** Transforme une position et une rotation du monde en son équivalent de l'autre côté. */
	UFUNCTION(BlueprintPure, Category = "Portal")
	FTransform ConvertTransformToDestination(const FTransform& WorldTransform) const;

	/** Rotation qui envoie une orientation de ce portail vers la sortie. */
	UFUNCTION(BlueprintPure, Category = "Portal")
	FQuat GetRotationToDestination() const;

	/** Ajoute une onde sur la surface à cet endroit du monde. */
	UFUNCTION(BlueprintCallable, Category = "Portal")
	void AddRippleAtLocation(const FVector& WorldLocation);

protected:
	/** Event : attribue le numéro, initialise les effets et branche la zone d'ondes. */
	virtual void BeginPlay() override;

	/** Event : un portail retiré du monde raccroche. */
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/** Garde les marques si elles sont valides et libres, sinon en tire d'autres parmi les 256. */
	void AssignPortalID();

	/** Affiche les marques dans les 4 rainures du pied (composants IDMark0 à IDMark3). */
	void UpdateIDMarks();

	/** Anime les pierres et colore les marques et le cristal (DialStone0-3, DialMark0-3, CallGem). */
	void UpdateDial();

	/** Heure du dernier appui sur chaque pierre et sur le cristal, et du dernier appel raté. */
	float DialPressTime[5] = { -10.f, -10.f, -10.f, -10.f, -10.f };
	float DialFailTime = -10.f;

	/** Fin du temps de connexion. */
	FTimerHandle ConnectionTimer;

	/** Derniers numéro et luminosité envoyés aux rainures. */
	int32 AppliedID = -1;
	float AppliedMarkGlow = -1.f;

	/** Tire une teinte éloignée de celles des autres portails. */
	void AssignPortalColor();

	/** Teinte le tourbillon, la lumière, les cristaux et les marques. */
	void ApplyPortalColor();

	/** Affiche ou cache la surface et la lumière du portail. */
	void UpdatePortalEffects();

	/** Ajoute une onde à l'endroit du composant qui traverse. */
	void AddRipple(const USceneComponent* Comp);

	/** Event : quelque chose entre dans le portail. */
	UFUNCTION()
	void OnRippleBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	/** Event : quelque chose sort du portail. */
	UFUNCTION()
	void OnRippleEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex);

	/** Règle l'opacité du tourbillon : transparent quand le portail laisse voir l'autre côté. */
	void UpdateSurfaceOpacity();

	/** Dernière opacité envoyée au matériau (pour ne la renvoyer que si elle change). */
	float AppliedOpacity = -1.f;

	/** Prochaine onde à utiliser (0 à 3). */
	int32 RippleIndex = 0;
};
