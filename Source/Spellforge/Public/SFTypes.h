// Types partagés de SpellForge (état de la main, article de boutique, petites animations).
#pragma once

#include "CoreMinimal.h"
#include "Curves/CurveFloat.h"
#include "Templates/SubclassOf.h"
#include "SFTypes.generated.h"

class AActor;

/** État de la main du joueur (remplace l'ancien Blueprint E_HandState). */
UENUM(BlueprintType)
enum class ESFHandState : uint8
{
	Idle,
	Grabbing,
	Equipped
};

/** Article vendu à la boutique (remplace la structure Blueprint S_DataShopArtefacte). */
USTRUCT(BlueprintType)
struct FSFShopItem
{
	GENERATED_BODY()

	/** Nom affiché dans la boutique. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop")
	FText Nom;

	/** Prix d'achat. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop")
	int32 Prix = 0;

	/** Argent total gagné nécessaire pour débloquer l'article. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop")
	int32 Debloquer = 0;

	/** Vrai si l'article a déjà été acheté. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop")
	bool Acheter = false;

	/** Classe de l'acteur créé à l'achat (artéfacts uniquement). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop")
	TSubclassOf<AActor> NomDuBP;
};

/** Lecture d'une courbe dans le temps (remplace les Timelines des Blueprints). */
USTRUCT()
struct FSFTimeline
{
	GENERATED_BODY()

	/** Position de lecture en secondes. */
	float Time = 0.f;

	/** +1 en avant, -1 en arrière, 0 à l'arrêt. */
	int32 Direction = 0;

	/** Lance la lecture vers l'avant depuis la position actuelle. */
	void Play() { Direction = 1; }

	/** Lance la lecture vers l'avant depuis le début. */
	void PlayFromStart() { Time = 0.f; Direction = 1; }

	/** Lance la lecture en arrière depuis la position actuelle. */
	void Reverse() { Direction = -1; }

	/** Lance la lecture en arrière depuis la fin. */
	void ReverseFromEnd(float Length) { Time = Length; Direction = -1; }

	/** Arrête la lecture sans déplacer la position. */
	void Stop() { Direction = 0; }

	/** Avance la lecture ; renvoie vrai pendant la frame où elle se termine. */
	bool Advance(float DeltaSeconds, float Length)
	{
		if (Direction == 0)
		{
			return false;
		}
		Time = FMath::Clamp(Time + DeltaSeconds * Direction, 0.f, Length);
		const bool bDone = (Direction > 0 && Time >= Length) || (Direction < 0 && Time <= 0.f);
		if (bDone)
		{
			Direction = 0;
		}
		return bDone;
	}
};
