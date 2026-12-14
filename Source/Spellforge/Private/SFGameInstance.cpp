#include "SFGameInstance.h"

/** Ajoute de l'argent. */
void USFGameInstance::MoneyAdd(int32 Amount)
{
	Money += Amount;
	// Calcul repris tel quel du Blueprint : le total vaut « nouvel argent + somme ajoutée ».
	AllMoneyInGame = Money + Amount;
}

/** Retire de l'argent. */
void USFGameInstance::MoneySubtract(int32 Amount)
{
	Money -= Amount;
}
