// Prototype : catapulte magique, lance le contenu de son panier dès qu'il est plein ou après un court délai.
#pragma once

#include "CoreMinimal.h"
#include "SFBuildBase.h"
#include "SFCatapult.generated.h"

class UPrimitiveComponent;
class USoundAttenuation;
class USoundBase;

UCLASS()
class SPELLFORGE_API ASFCatapult : public ASFBuildBase
{
	GENERATED_BODY()

public:
	ASFCatapult();

	/** Vitesse du lancer (cm/s). La portée grandit avec le carré de la vitesse. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Catapult", meta = (ClampMin = "0"))
	float LaunchSpeed = 900.f;

	/** Angle du lancer au-dessus de l'avant de la catapulte (degrés). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Catapult", meta = (ClampMin = "10", ClampMax = "85"))
	float LaunchPitch = 60.f;

	/** Lance aussitôt que le panier contient ce nombre d'objets. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Catapult", meta = (ClampMin = "1"))
	int32 FullLoad = 4;

	/** Sinon, lance ce délai après l'arrivée du premier objet (s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Catapult", meta = (ClampMin = "0.1"))
	float LaunchDelay = 2.5f;

	/** Temps de retour du bras avant de pouvoir relancer (s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Catapult", meta = (ClampMin = "0.1"))
	float ReloadTime = 1.2f;

	/** Rotation du bras au moment du lancer (degrés). */
	UPROPERTY(EditAnywhere, Category = "Catapult")
	float ArmSwing = 75.f;

	/** Son du lancer. */
	UPROPERTY(EditAnywhere, Category = "Catapult|Audio")
	TObjectPtr<USoundBase> LaunchSound;

	/** Atténuation du son. */
	UPROPERTY(EditAnywhere, Category = "Catapult|Audio")
	TObjectPtr<USoundAttenuation> SoundAttenuation;

	/** Event : attend le chargement, lance et anime le bras. */
	virtual void Tick(float DeltaSeconds) override;

protected:
	/** Event : retrouve le bras et le panier. */
	virtual void BeginPlay() override;

private:
	/** Objets physiques présents dans le panier. */
	void FindLoad(TArray<UPrimitiveComponent*>& OutLoad) const;

	/** Lance tout le contenu du panier. */
	void Launch(const TArray<UPrimitiveComponent*>& Load);

	/** Bras animé, composant « ArmMesh » du Blueprint. */
	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> Arm;

	/** Zone du panier, composant « BasketZone » du Blueprint. */
	UPROPERTY(Transient)
	TObjectPtr<UPrimitiveComponent> Basket;

	/** Rotation du bras au repos. */
	FRotator ArmRest = FRotator::ZeroRotator;

	/** Temps depuis l'arrivée du premier objet. */
	float LoadedTime = 0.f;

	/** Temps depuis le dernier lancer. */
	float SinceLaunch = 1000.f;
};
