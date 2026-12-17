// Seau magique : transporte plusieurs objets soumis à la physique et peut les rétrécir.
#pragma once

#include "CoreMinimal.h"
#include "SFToolBase.h"
#include "SFBasket.generated.h"

class ASFCharacter;
class UPointLightComponent;
class UMaterialInstanceDynamic;
class UPrimitiveComponent;

UCLASS()
class SPELLFORGE_API ASFBasket : public ASFToolBase
{
	GENERATED_BODY()

public:
	ASFBasket();

	/** Position du fond du panier porté : devant le joueur (X) et sous ses yeux (Z). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Basket|Carry")
	FVector CarryOffset = FVector(90.f, 0.f, -110.f);

	/** Vitesse à laquelle le panier porté suit la direction du joueur. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Basket|Carry", meta = (ClampMin = "1"))
	float TurnFollowSpeed = 14.f;

	/** Rayon intérieur du panier. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Basket|Inside", meta = (ClampMin = "1"))
	float InnerRadius = 45.f;

	/** Hauteur du bord au-dessus du fond. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Basket|Inside", meta = (ClampMin = "1"))
	float RimHeight = 62.f;

	/** Freine le mouvement des minerais par rapport au panier. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Basket|Inside", meta = (ClampMin = "0"))
	float ContentDamping = 3.5f;

	/** Amortissement de rotation des minerais dans le panier. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Basket|Inside", meta = (ClampMin = "0"))
	float ContentAngularDamping = 3.f;

	/** Part de l'accélération du joueur transmise au contenu porté. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Basket|Inside", meta = (ClampMin = "0"))
	float Inertia = 0.5f;

	/** Élan vers le haut donné par une secousse (saut, arrêt brusque). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Basket|Inside", meta = (ClampMin = "0"))
	float JoltHop = 0.3f;

	/** Part de la taille retirée aux objets quand la magie est active (0.25 = 25 % plus petit). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Basket|Magic", meta = (ClampMin = "0", ClampMax = "0.9"))
	float ShrinkAmount = 0.25f;

	/** Vrai quand la magie de rétrécissement est allumée. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Basket|Magic")
	bool bShrinking = false;

	/** Nombre d'objets actuellement dans le seau. */
	UFUNCTION(BlueprintPure, Category = "Basket")
	int32 GetContentCount() const { return Contents.Num(); }

	/** Event : porte le panier à niveau et amortit son contenu. */
	virtual void Tick(float DeltaSeconds) override;

	/** Un panier rangé (sac spatial) lâche d'abord son contenu. */
	virtual void SetActorHiddenInGame(bool bNewHidden) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Clic gauche : allume ou éteint la magie de rétrécissement. */
	virtual void PrimaryUse() override;

	/** Clic droit : envoie l'objet visé dans le seau. */
	virtual void SecondaryUse() override;

private:
	struct FContent
	{
		TWeakObjectPtr<UPrimitiveComponent> Body;
		/** Position dans le repère du panier, pour l'emmener quand on le prend en main. */
		FTransform LocalPose;
		float AngularDamping = 0.f;
		/** Facteur de taille actuellement appliqué par la magie. */
		float Scale = 1.f;
		bool bSeen = false;
	};

	/** Passe en mode porté ou le quitte. */
	void UpdateCarry(float DeltaSeconds, ASFCharacter* Player, UStaticMeshComponent* Mesh);

	/** Suit les minerais présents dans le panier et les amortit. */
	void UpdateContents(float DeltaSeconds, const ASFCharacter* Player, UStaticMeshComponent* Mesh);

	/** Emmène le contenu avec le panier porté et lui applique les secousses. */
	void CarryContents(const FTransform& Before, const FTransform& After, const FVector& Change, bool bFromPose);

	/** Anime la taille du contenu, les marques et la lueur. */
	void UpdateMagic(float DeltaSeconds);

	/** Met un objet à un facteur de sa taille d'origine. */
	static void SetContentScale(FContent& Content, float NewScale);

	/** Rend à un minerai ses réglages d'origine. */
	void ReleaseContent(FContent& Content) const;

	/** Lâche tout le contenu. */
	void ReleaseAll();

	TArray<FContent> Contents;

	/** Position du panier à la frame précédente. */
	FTransform PreviousTransform;

	FVector CarryVelocity = FVector::ZeroVector;
	/** Yeux du joueur à la frame précédente, pour repérer une téléportation. */
	FVector LastEyes = FVector::ZeroVector;
	float CarryYaw = 0.f;
	bool bCarried = false;

	/** Intensité affichée de la magie, de 0 à 1. */
	float Glow = 0.f;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> Marks;
	UPROPERTY(Transient)
	TObjectPtr<UPointLightComponent> Light;
};
