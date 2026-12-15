// Outil éditeur à usage unique : bascule les Blueprints sur le C++ en gardant composants et réglages.
#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "SFMigrateCommandlet.generated.h"

UCLASS()
class SPELLFORGE_API USFMigrateCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	/** Autorise le chargement des mondes et l'affichage des messages. */
	USFMigrateCommandlet();

	/** Lance la migration ; renvoie 0 si tout s'est bien passé. */
	virtual int32 Main(const FString& Params) override;
};
