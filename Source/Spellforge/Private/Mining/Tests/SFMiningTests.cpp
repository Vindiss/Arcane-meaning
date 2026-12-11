// SpellForge - tests d'automatisation du minage (sf-03).
// Lancer : Session Frontend > Automation > « Spellforge.Mining ».

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/StaticMeshComponent.h"
#include "Core/SFCoreTypes.h"
#include "Core/SFGameplayTags.h"
#include "Core/SFGrabbable.h"
#include "Core/SFMineable.h"
#include "Core/SFSaveGame.h"
#include "Core/SFSellable.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Mining/SFDeposit.h"
#include "Mining/SFDrill.h"
#include "Mining/SFGeode.h"
#include "Mining/SFMiningTypes.h"

namespace SFMiningTests
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;

	/** Monde de jeu transitoire, détruit à la sortie de portée. */
	struct FTestWorld
	{
		UWorld* World = nullptr;

		/** Crée le monde et son contexte moteur. */
		FTestWorld()
		{
			World = UWorld::CreateWorld(EWorldType::Game, false);
			GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
			World->InitializeActorsForPlay(FURL());
			World->BeginPlay();
		}

		/** Détruit le monde et son contexte. */
		~FTestWorld()
		{
			GEngine->DestroyWorldContext(World);
			World->DestroyWorld(false);
		}
	};

	/**
	 * Réserve d'essai : deux couches de pureté fixe (2 unités à 2, puis 1 unité à 8).
	 * @param Mode  Mode de recharge.
	 * @return Réglages.
	 */
	static FSFDepositReserveConfig MakeConfig(ESFDepositRechargeMode Mode)
	{
		FSFDepositReserveConfig Config;
		Config.Layers = { FSFDepositLayer(2, 2, 2), FSFDepositLayer(1, 8, 8) };
		Config.RechargeMode = Mode;
		Config.ReformationDelay = 60.f;
		Config.RegenInterval = 10.f;
		return Config;
	}

	/**
	 * Liste les puretés des géodes présentes dans un monde.
	 * @param World  Monde à parcourir.
	 * @return Puretés, dans l'ordre d'itération.
	 */
	static TArray<int32> GetGeodePurities(UWorld* World)
	{
		TArray<int32> Purities;
		for (TActorIterator<ASFGeode> It(World); It; ++It)
		{
			Purities.Add(ISFSellable::Execute_GetOreInstance(*It).Purity);
		}
		return Purities;
	}
}

// ---------------------------------------------------------------------------------------------------------------------
// La réserve suit les couches dans l'ordre et se reforme d'un bloc après le délai.
// ---------------------------------------------------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSFReserveReformationTest, "Spellforge.Mining.Reserve.Reformation", SFMiningTests::Flags)

bool FSFReserveReformationTest::RunTest(const FString& Parameters)
{
	const FSFDepositReserveConfig Config = SFMiningTests::MakeConfig(ESFDepositRechargeMode::Reformation);
	FSFDepositReserve Reserve;

	TestEqual(TEXT("Capacité"), Config.GetCapacity(), 3);
	TestEqual(TEXT("Couche de départ"), Reserve.GetCurrentLayerIndex(Config), 0);

	Reserve.ConsumeUnit(Config);
	TestFalse(TEXT("Entamé : aucune recharge unité par unité"), Reserve.IsRecharging(Config));
	Reserve.ConsumeUnit(Config);
	TestEqual(TEXT("Deuxième couche"), Reserve.GetCurrentLayerIndex(Config), 1);
	Reserve.ConsumeUnit(Config);
	TestTrue(TEXT("Vide"), Reserve.IsEmpty(Config));
	TestEqual(TEXT("Plus de couche"), Reserve.GetCurrentLayerIndex(Config), static_cast<int32>(INDEX_NONE));
	TestFalse(TEXT("Rien à consommer"), Reserve.ConsumeUnit(Config));

	TestFalse(TEXT("59 s : pas encore reformé"), Reserve.Advance(Config, 59.f));
	TestTrue(TEXT("60 s : reformé"), Reserve.Advance(Config, 1.f));
	TestEqual(TEXT("Plein"), Reserve.GetRemaining(Config), 3);
	TestEqual(TEXT("Repart de la première couche"), Reserve.GetCurrentLayerIndex(Config), 0);
	return true;
}

// ---------------------------------------------------------------------------------------------------------------------
// En recharge continue, la réserve regagne une unité par intervalle, sans dépasser la capacité.
// ---------------------------------------------------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSFReserveContinuousTest, "Spellforge.Mining.Reserve.Continuous", SFMiningTests::Flags)

bool FSFReserveContinuousTest::RunTest(const FString& Parameters)
{
	const FSFDepositReserveConfig Config = SFMiningTests::MakeConfig(ESFDepositRechargeMode::Continuous);
	FSFDepositReserve Reserve;
	Reserve.ConsumeUnit(Config);
	Reserve.ConsumeUnit(Config);
	Reserve.ConsumeUnit(Config);

	TestFalse(TEXT("9 s : rien"), Reserve.Advance(Config, 9.f));
	TestTrue(TEXT("10 s : une unité"), Reserve.Advance(Config, 1.f));
	TestEqual(TEXT("Reste 1"), Reserve.GetRemaining(Config), 1);
	TestEqual(TEXT("L'unité regagnée est la plus profonde"), Reserve.GetCurrentLayerIndex(Config), 1);

	TestTrue(TEXT("Longue absence"), Reserve.Advance(Config, 1000.f));
	TestEqual(TEXT("Plafonné à la capacité"), Reserve.GetRemaining(Config), 3);
	TestFalse(TEXT("Plus rien à recharger"), Reserve.IsRecharging(Config));
	return true;
}

// ---------------------------------------------------------------------------------------------------------------------
// La pioche consomme la réserve et suit les couches ; la foreuse ne consomme rien et fore la première couche.
// ---------------------------------------------------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSFDepositMiningTest, "Spellforge.Mining.Deposit.PickaxeAndDrill", SFMiningTests::Flags)

bool FSFDepositMiningTest::RunTest(const FString& Parameters)
{
	SFMiningTests::FTestWorld TestWorld;
	ASFDeposit* Deposit = TestWorld.World->SpawnActor<ASFDeposit>();
	ASFDrill* Drill = TestWorld.World->SpawnActor<ASFDrill>(FVector(5000.f, 0.f, 0.f), FRotator::ZeroRotator);
	if (!TestNotNull(TEXT("Gisement"), Deposit) || !TestNotNull(TEXT("Foreuse"), Drill))
	{
		return false;
	}
	Deposit->ReserveConfig = SFMiningTests::MakeConfig(ESFDepositRechargeMode::Reformation);
	const float MaxHealth = Deposit->GetMaxHealth();

	TestFalse(TEXT("Un demi-coup ne donne rien"), ISFMineable::Execute_ApplyMiningDamage(Deposit, MaxHealth * 0.5f, 0.f, nullptr));
	TestEqual(TEXT("PV restants"), Deposit->GetHealth(), MaxHealth * 0.5f);
	TestTrue(TEXT("Le second donne une géode"), ISFMineable::Execute_ApplyMiningDamage(Deposit, MaxHealth * 0.5f, 0.f, nullptr));
	TestEqual(TEXT("PV remontés"), Deposit->GetHealth(), MaxHealth);
	TestEqual(TEXT("La pioche consomme"), Deposit->GetRemainingUnits(), 2);

	TestTrue(TEXT("Géode de la foreuse"), ISFMineable::Execute_ApplyMiningDamage(Deposit, MaxHealth, 0.f, Drill));
	TestEqual(TEXT("La foreuse ne consomme pas"), Deposit->GetRemainingUnits(), 2);

	ISFMineable::Execute_ApplyMiningDamage(Deposit, MaxHealth, 0.f, nullptr);
	ISFMineable::Execute_ApplyMiningDamage(Deposit, MaxHealth, 0.f, nullptr);
	TestTrue(TEXT("Épuisé"), Deposit->IsDepleted());
	TestFalse(TEXT("La pioche ne produit plus rien"), ISFMineable::Execute_ApplyMiningDamage(Deposit, MaxHealth, 0.f, nullptr));
	TestTrue(TEXT("La foreuse continue"), ISFMineable::Execute_ApplyMiningDamage(Deposit, MaxHealth, 0.f, Drill));

	// 3 géodes à la pioche (puretés 2, 2, 8) et 2 à la foreuse (première couche : 2).
	TArray<int32> Purities = SFMiningTests::GetGeodePurities(TestWorld.World);
	Purities.Sort();
	TestTrue(TEXT("Puretés"), Purities == TArray<int32>({ 2, 2, 2, 2, 8 }));

	Deposit->AdvanceRecharge(60.f);
	TestEqual(TEXT("Réapparu plein"), Deposit->GetRemainingUnits(), 3);
	return true;
}

// ---------------------------------------------------------------------------------------------------------------------
// La foreuse détecte le gisement sous elle ; ses valeurs suivent le niveau d'amélioration.
// ---------------------------------------------------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSFDrillTest, "Spellforge.Mining.Drill.DetectionAndLevels", SFMiningTests::Flags)

bool FSFDrillTest::RunTest(const FString& Parameters)
{
	SFMiningTests::FTestWorld TestWorld;
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	ASFDeposit* Deposit = TestWorld.World->SpawnActor<ASFDeposit>();
	ASFDrill* Drill = TestWorld.World->SpawnActor<ASFDrill>(FVector(0.f, 0.f, 120.f), FRotator::ZeroRotator);
	if (!TestNotNull(TEXT("Cube moteur"), Cube) || !TestNotNull(TEXT("Gisement"), Deposit) || !TestNotNull(TEXT("Foreuse"), Drill))
	{
		return false;
	}

	TestEqual(TEXT("DPS de base"), Drill->GetDamagePerSecondForLevel(0), 20.f);
	TestEqual(TEXT("DPS niveau 2"), Drill->GetDamagePerSecondForLevel(2), 45.f);
	TestEqual(TEXT("Niveau trop haut : dernière valeur"), Drill->GetDamagePerSecondForLevel(9), 45.f);
	TestEqual(TEXT("Brillance niveau 1"), Drill->GetShinyChanceForLevel(1), 0.10f);

	TestFalse(TEXT("Rien sous la foreuse"), Drill->PerformDrillHit());
	TestFalse(TEXT("Ne mine pas"), Drill->IsMining());

	Deposit->GetMesh()->SetStaticMesh(Cube);
	Drill->PerformDrillHit();
	TestTrue(TEXT("Gisement détecté"), Drill->IsMining());
	TestTrue(TEXT("Gisement entamé"), Deposit->GetHealth() < Deposit->GetMaxHealth());

	Drill->SetDrillActive(false);
	const float HealthBefore = Deposit->GetHealth();
	Drill->PerformDrillHit();
	TestEqual(TEXT("Éteinte : aucun dégât"), Deposit->GetHealth(), HealthBefore);
	return true;
}

// ---------------------------------------------------------------------------------------------------------------------
// La géode borne la pureté, se vend et ne peut être saisie que par un porteur à la fois.
// ---------------------------------------------------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSFGeodeContractsTest, "Spellforge.Mining.Geode.Contracts", SFMiningTests::Flags)

bool FSFGeodeContractsTest::RunTest(const FString& Parameters)
{
	SFMiningTests::FTestWorld TestWorld;
	ASFGeode* Geode = TestWorld.World->SpawnActor<ASFGeode>();
	AActor* Holder = TestWorld.World->SpawnActor<AActor>();
	if (!TestNotNull(TEXT("Géode"), Geode) || !TestNotNull(TEXT("Porteur"), Holder))
	{
		return false;
	}

	FSFOreInstance Ore(SFGameplayTags::Ore_Coal, 4, true);
	Ore.Purity = 99;
	Geode->InitializeFromOre(Ore);

	const FSFOreInstance Read = ISFSellable::Execute_GetOreInstance(Geode);
	TestEqual(TEXT("Pureté clampée"), Read.Purity, 10);
	TestTrue(TEXT("Brillante"), Read.bShiny);
	TestTrue(TEXT("Charbon"), Read.OreType == SFGameplayTags::Ore_Coal);

	TestTrue(TEXT("Libre"), ISFGrabbable::Execute_CanBeGrabbed(Geode));
	ISFGrabbable::Execute_OnGrabbed(Geode, Holder);
	TestFalse(TEXT("Tenue"), ISFGrabbable::Execute_CanBeGrabbed(Geode));
	ISFGrabbable::Execute_OnGrabReleased(Geode, FVector::ZeroVector);
	TestTrue(TEXT("Relâchée"), ISFGrabbable::Execute_CanBeGrabbed(Geode));
	return true;
}

// ---------------------------------------------------------------------------------------------------------------------
// La réserve d'un gisement survit à la sauvegarde ; une sauvegarde vierge le remet à neuf.
// ---------------------------------------------------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSFDepositSaveTest, "Spellforge.Mining.Deposit.SaveRoundTrip", SFMiningTests::Flags)

bool FSFDepositSaveTest::RunTest(const FString& Parameters)
{
	SFMiningTests::FTestWorld TestWorld;
	ASFDeposit* Deposit = TestWorld.World->SpawnActor<ASFDeposit>();
	if (!TestNotNull(TEXT("Gisement"), Deposit))
	{
		return false;
	}
	Deposit->ReserveConfig = SFMiningTests::MakeConfig(ESFDepositRechargeMode::Reformation);
	const float MaxHealth = Deposit->GetMaxHealth();

	ISFMineable::Execute_ApplyMiningDamage(Deposit, MaxHealth, 0.f, nullptr);
	ISFMineable::Execute_ApplyMiningDamage(Deposit, MaxHealth * 0.25f, 0.f, nullptr);

	USFSaveGame* Save = NewObject<USFSaveGame>();
	ISFSaveable::Execute_WriteToSave(Deposit, Save);

	ISFSaveable::Execute_ReadFromSave(Deposit, NewObject<USFSaveGame>());
	TestEqual(TEXT("Sauvegarde vierge : plein"), Deposit->GetRemainingUnits(), 3);
	TestEqual(TEXT("Sauvegarde vierge : intact"), Deposit->GetHealth(), MaxHealth);

	ISFSaveable::Execute_ReadFromSave(Deposit, Save);
	TestEqual(TEXT("Réserve restaurée"), Deposit->GetRemainingUnits(), 2);
	TestEqual(TEXT("PV restaurés"), Deposit->GetHealth(), MaxHealth * 0.75f);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
