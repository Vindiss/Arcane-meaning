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
// La couche dépend des PV restants, bornes incluses.
// ---------------------------------------------------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSFLayerTest, "Spellforge.Mining.Layers.ByHealthRatio", SFMiningTests::Flags)

bool FSFLayerTest::RunTest(const FString& Parameters)
{
	const TArray<FSFDepositLayer> Layers = { FSFDepositLayer(0.67f, 1, 3), FSFDepositLayer(0.34f, 3, 6), FSFDepositLayer(0.f, 6, 9) };

	TestEqual(TEXT("100 %"), FSFDepositLayer::FindIndexForHealthRatio(Layers, 1.f), 0);
	TestEqual(TEXT("67 %"), FSFDepositLayer::FindIndexForHealthRatio(Layers, 0.67f), 0);
	TestEqual(TEXT("66 %"), FSFDepositLayer::FindIndexForHealthRatio(Layers, 0.66f), 1);
	TestEqual(TEXT("34 %"), FSFDepositLayer::FindIndexForHealthRatio(Layers, 0.34f), 1);
	TestEqual(TEXT("33 %"), FSFDepositLayer::FindIndexForHealthRatio(Layers, 0.33f), 2);
	TestEqual(TEXT("Sans couche"), FSFDepositLayer::FindIndexForHealthRatio({}, 1.f), static_cast<int32>(INDEX_NONE));
	return true;
}

// ---------------------------------------------------------------------------------------------------------------------
// L'excès de dégâts est reporté : des coups fractionnaires ne perdent rien (revue QA m2).
// ---------------------------------------------------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSFCarryOverTest, "Spellforge.Mining.Deposit.DamageCarryOver", SFMiningTests::Flags)

bool FSFCarryOverTest::RunTest(const FString& Parameters)
{
	SFMiningTests::FTestWorld TestWorld;
	ASFDeposit* Deposit = TestWorld.World->SpawnActor<ASFDeposit>();
	if (!TestNotNull(TEXT("Gisement"), Deposit))
	{
		return false;
	}
	const float MaxHealth = Deposit->GetMaxHealth();
	Deposit->HPPerGeode = MaxHealth / 10.f;

	TestTrue(TEXT("Une géode et demie : une géode"), ISFMineable::Execute_ApplyMiningDamage(Deposit, Deposit->HPPerGeode * 1.5f, 0.f, nullptr));
	TestTrue(TEXT("La demie restante complète la suivante"), ISFMineable::Execute_ApplyMiningDamage(Deposit, Deposit->HPPerGeode * 0.5f, 0.f, nullptr));
	TestEqual(TEXT("2 géodes"), SFMiningTests::GetGeodePurities(TestWorld.World).Num(), 2);

	// 14 coups à 0,45 géode : 6,3 géodes de plus.
	for (int32 Hit = 0; Hit < 14; ++Hit)
	{
		ISFMineable::Execute_ApplyMiningDamage(Deposit, Deposit->HPPerGeode * 0.45f, 0.f, nullptr);
	}
	TestEqual(TEXT("8 géodes pour 8,3 géodes de dégâts"), SFMiningTests::GetGeodePurities(TestWorld.World).Num(), 8);
	return true;
}

// ---------------------------------------------------------------------------------------------------------------------
// Un gros coup lâche plusieurs géodes, chacune à la pureté de sa tranche, et épuise le gisement.
// ---------------------------------------------------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSFBigHitTest, "Spellforge.Mining.Deposit.BigHitSeveralGeodes", SFMiningTests::Flags)

bool FSFBigHitTest::RunTest(const FString& Parameters)
{
	SFMiningTests::FTestWorld TestWorld;
	ASFDeposit* Deposit = TestWorld.World->SpawnActor<ASFDeposit>();
	if (!TestNotNull(TEXT("Gisement"), Deposit))
	{
		return false;
	}
	const float MaxHealth = Deposit->GetMaxHealth();
	Deposit->HPPerGeode = MaxHealth / 6.f;
	Deposit->DepositLayers = { FSFDepositLayer(0.67f, 2, 2), FSFDepositLayer(0.34f, 5, 5), FSFDepositLayer(0.f, 8, 8) };

	TestTrue(TEXT("Gros coup"), ISFMineable::Execute_ApplyMiningDamage(Deposit, MaxHealth * 10.f, 0.f, nullptr));
	TArray<int32> Purities = SFMiningTests::GetGeodePurities(TestWorld.World);
	Purities.Sort();
	TestTrue(TEXT("6 géodes, 2 par couche"), Purities == TArray<int32>({ 2, 2, 5, 5, 8, 8 }));

	TestTrue(TEXT("Épuisé"), Deposit->IsDepleted());
	TestEqual(TEXT("0 PV"), Deposit->GetHealth(), 0.f);
	TestFalse(TEXT("Ne prend plus de dégâts"), ISFMineable::Execute_ApplyMiningDamage(Deposit, MaxHealth, 0.f, nullptr));
	TestEqual(TEXT("Aucune géode de plus"), SFMiningTests::GetGeodePurities(TestWorld.World).Num(), 6);

	Deposit->AdvanceReformation(59.f);
	TestTrue(TEXT("59 s : encore épuisé"), Deposit->IsDepleted());
	Deposit->AdvanceReformation(1.f);
	TestFalse(TEXT("60 s : reformé"), Deposit->IsDepleted());
	TestEqual(TEXT("PV pleins"), Deposit->GetHealth(), MaxHealth);
	TestEqual(TEXT("Première couche"), Deposit->GetCurrentLayerIndex(), 0);
	return true;
}

// ---------------------------------------------------------------------------------------------------------------------
// Pioche et foreuse partagent le compteur ; l'outil qui franchit le seuil fixe brillance et point de sortie.
// ---------------------------------------------------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSFSharedDepositTest, "Spellforge.Mining.Deposit.PickaxeAndDrill", SFMiningTests::Flags)

bool FSFSharedDepositTest::RunTest(const FString& Parameters)
{
	SFMiningTests::FTestWorld TestWorld;
	ASFDeposit* Deposit = TestWorld.World->SpawnActor<ASFDeposit>();
	if (!TestNotNull(TEXT("Gisement"), Deposit))
	{
		return false;
	}
	const float MaxHealth = Deposit->GetMaxHealth();
	ASFDrill* Drill = TestWorld.World->SpawnActor<ASFDrill>(FVector(5000.f, 0.f, 0.f), FRotator::ZeroRotator);
	if (!TestNotNull(TEXT("Foreuse"), Drill))
	{
		return false;
	}
	Deposit->HPPerGeode = MaxHealth * 0.25f;

	// La pioche entame (chance 0), la foreuse franchit le seuil (chance 1).
	TestFalse(TEXT("Pioche : pas encore de géode"), ISFMineable::Execute_ApplyMiningDamage(Deposit, MaxHealth * 0.15f, 0.f, nullptr));
	TestTrue(TEXT("La foreuse franchit le seuil"), ISFMineable::Execute_ApplyMiningDamage(Deposit, MaxHealth * 0.15f, 1.f, Drill));

	TArray<ASFGeode*> Geodes;
	for (TActorIterator<ASFGeode> It(TestWorld.World); It; ++It)
	{
		Geodes.Add(*It);
	}
	if (!TestEqual(TEXT("1 géode"), Geodes.Num(), 1))
	{
		return false;
	}
	TestTrue(TEXT("Brillance de la foreuse"), ISFSellable::Execute_GetOreInstance(Geodes[0]).bShiny);
	TestTrue(TEXT("Sort à la foreuse"), FVector::Dist(Geodes[0]->GetActorLocation(), Drill->GetActorLocation()) < 1000.f);
	ASFGeode* DrillGeode = Geodes[0];

	// La foreuse entame (chance 1), la pioche franchit le seuil (chance 0).
	ISFMineable::Execute_ApplyMiningDamage(Deposit, MaxHealth * 0.1f, 1.f, Drill);
	TestTrue(TEXT("La pioche franchit le seuil"), ISFMineable::Execute_ApplyMiningDamage(Deposit, MaxHealth * 0.15f, 0.f, nullptr));
	for (TActorIterator<ASFGeode> It(TestWorld.World); It; ++It)
	{
		if (*It != DrillGeode)
		{
			TestFalse(TEXT("Brillance de la pioche"), ISFSellable::Execute_GetOreInstance(*It).bShiny);
			TestTrue(TEXT("Sort au gisement"), FVector::Dist(It->GetActorLocation(), Deposit->GetActorLocation()) < 1000.f);
		}
	}
	TestEqual(TEXT("PV communs"), Deposit->GetHealth(), MaxHealth * 0.45f);
	return true;
}

// ---------------------------------------------------------------------------------------------------------------------
// La foreuse détecte le gisement, s'arrête s'il est épuisé et reprend à la reformation.
// ---------------------------------------------------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSFDrillTest, "Spellforge.Mining.Drill.DetectionAndReformation", SFMiningTests::Flags)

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

	Drill->PerformDrillHit();
	TestFalse(TEXT("Rien sous la foreuse"), Drill->IsMining());

	Deposit->GetMesh()->SetStaticMesh(Cube);
	Drill->PerformDrillHit();
	TestTrue(TEXT("Gisement détecté"), Drill->IsMining());
	TestTrue(TEXT("Gisement entamé"), Deposit->GetHealth() < Deposit->GetMaxHealth());

	ISFMineable::Execute_ApplyMiningDamage(Deposit, Deposit->GetMaxHealth(), 0.f, nullptr);
	TestFalse(TEXT("Épuisé : aucune géode"), Drill->PerformDrillHit());
	TestFalse(TEXT("Épuisé : ne mine plus"), Drill->IsMining());

	Deposit->AdvanceReformation(60.f);
	Drill->PerformDrillHit();
	TestTrue(TEXT("Reprend à la reformation"), Drill->IsMining());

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
// Dégâts, épuisement et minuteur survivent à la sauvegarde ; une sauvegarde vierge remet à neuf.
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
	const float MaxHealth = Deposit->GetMaxHealth();

	ISFMineable::Execute_ApplyMiningDamage(Deposit, MaxHealth * 0.25f, 0.f, nullptr);
	USFSaveGame* Damaged = NewObject<USFSaveGame>();
	ISFSaveable::Execute_WriteToSave(Deposit, Damaged);

	ISFMineable::Execute_ApplyMiningDamage(Deposit, MaxHealth, 0.f, nullptr);
	Deposit->AdvanceReformation(40.f);
	USFSaveGame* Depleted = NewObject<USFSaveGame>();
	ISFSaveable::Execute_WriteToSave(Deposit, Depleted);

	ISFSaveable::Execute_ReadFromSave(Deposit, NewObject<USFSaveGame>());
	TestFalse(TEXT("Sauvegarde vierge : actif"), Deposit->IsDepleted());
	TestEqual(TEXT("Sauvegarde vierge : intact"), Deposit->GetHealth(), MaxHealth);

	ISFSaveable::Execute_ReadFromSave(Deposit, Damaged);
	TestEqual(TEXT("PV restaurés"), Deposit->GetHealth(), MaxHealth * 0.75f);

	ISFSaveable::Execute_ReadFromSave(Deposit, Depleted);
	TestTrue(TEXT("Épuisement restauré"), Deposit->IsDepleted());
	Deposit->AdvanceReformation(19.f);
	TestTrue(TEXT("Minuteur restauré : 59 s"), Deposit->IsDepleted());
	Deposit->AdvanceReformation(1.f);
	TestFalse(TEXT("Reformé à 60 s"), Deposit->IsDepleted());
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
