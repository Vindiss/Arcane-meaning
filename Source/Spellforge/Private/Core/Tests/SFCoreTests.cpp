// SpellForge - tests d'automatisation du socle (sf-01-core).
// Lancer : Session Frontend > Automation > « Spellforge.Core », ou en ligne de commande -ExecCmds="Automation RunTests Spellforge.Core".

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Core/SFCollision.h"
#include "Core/SFCoreTypes.h"
#include "Core/SFEconomySubsystem.h"
#include "Core/SFGameplayTags.h"
#include "Core/SFOreLibrary.h"
#include "Core/SFProgressionSubsystem.h"
#include "SFCoreTestListener.h"
#include "UObject/Package.h"

namespace SFCoreTests
{
	// Les deux canaux objet SpellForge doivent rester distincts (voir Config/DefaultEngine.ini).
	static_assert(SFCollision::Channel_Grabbable != SFCollision::Channel_Ore, "Canaux de collision SpellForge en conflit");

	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;
}

// ---------------------------------------------------------------------------------------------------------------------
// La pureté est toujours ramenée dans [0, 10], quelle que soit la façon de créer l'instance.
// ---------------------------------------------------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSFPurityClampTest, "Spellforge.Core.OreInstance.PurityClamp", SFCoreTests::Flags)

bool FSFPurityClampTest::RunTest(const FString& Parameters)
{
	const FGameplayTag Coal = SFGameplayTags::Ore_Coal;
	TestTrue(TEXT("Le tag natif Ore.Coal est valide"), Coal.IsValid());

	TestEqual(TEXT("MakeOreInstance(-3) -> 0"), USFOreLibrary::MakeOreInstance(Coal, -3).Purity, 0);
	TestEqual(TEXT("MakeOreInstance(15) -> 10"), USFOreLibrary::MakeOreInstance(Coal, 15).Purity, 10);
	TestEqual(TEXT("MakeOreInstance(7) -> 7"), USFOreLibrary::MakeOreInstance(Coal, 7).Purity, 7);
	TestEqual(TEXT("Bornes incluses : 0"), USFOreLibrary::MakeOreInstance(Coal, 0).Purity, 0);
	TestEqual(TEXT("Bornes incluses : 10"), USFOreLibrary::MakeOreInstance(Coal, 10).Purity, 10);

	TestEqual(TEXT("Constructeur : 99 -> 10"), FSFOreInstance(Coal, 99).Purity, 10);
	TestEqual(TEXT("ClampPurity(MIN_int32) -> 0"), USFOreLibrary::ClampPurity(MIN_int32), 0);

	FSFOreInstance Ore(Coal, 5);
	Ore.SetPurity(-1);
	TestEqual(TEXT("SetPurity(-1) -> 0"), Ore.Purity, 0);

	// Champ modifié sans clamp (cas d'un Blueprint) : la lecture protégée reste bornée.
	Ore.Purity = 42;
	TestEqual(TEXT("GetClampedPurity d'un champ brut à 42 -> 10"), Ore.GetClampedPurity(), 10);

	const FSFOreInstance Shiny = USFOreLibrary::MakeOreInstance(Coal, 4, /*bShiny*/ true, 120.f);
	TestTrue(TEXT("La brillance est conservée"), Shiny.bShiny);
	TestEqual(TEXT("La température est conservée"), Shiny.Temperature, 120.f);
	return true;
}

// ---------------------------------------------------------------------------------------------------------------------
// L'argent s'additionne, une dépense impossible ne change rien, et OnMoneyChanged suit chaque variation.
// ---------------------------------------------------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSFEconomyAddSpendTest, "Spellforge.Core.Economy.AddMoneyTrySpend", SFCoreTests::Flags)

bool FSFEconomyAddSpendTest::RunTest(const FString& Parameters)
{
	USFEconomySubsystem* Economy = NewObject<USFEconomySubsystem>(GetTransientPackage());
	USFCoreTestListener* Listener = NewObject<USFCoreTestListener>(GetTransientPackage());
	Economy->OnMoneyChanged.AddDynamic(Listener, &USFCoreTestListener::HandleMoneyChanged);

	TestEqual(TEXT("Solde initial"), Economy->GetMoney(), int64(0));

	Economy->AddMoney(100);
	TestEqual(TEXT("AddMoney(100)"), Economy->GetMoney(), int64(100));
	TestEqual(TEXT("Délégué : nouveau solde"), Listener->LastNewMoney, int64(100));
	TestEqual(TEXT("Délégué : delta"), Listener->LastDelta, int64(100));

	Economy->AddMoney(50);
	TestEqual(TEXT("Les gains s'additionnent"), Economy->GetMoney(), int64(150));

	Economy->AddMoney(-20);
	Economy->AddMoney(0);
	TestEqual(TEXT("AddMoney négatif ou nul ignoré"), Economy->GetMoney(), int64(150));
	TestEqual(TEXT("Pas de délégué pour un AddMoney ignoré"), Listener->MoneyChangedCount, 2);

	TestTrue(TEXT("TrySpend(30) réussit"), Economy->TrySpend(30));
	TestEqual(TEXT("Solde après dépense"), Economy->GetMoney(), int64(120));
	TestEqual(TEXT("Délégué : delta négatif"), Listener->LastDelta, int64(-30));

	TestFalse(TEXT("TrySpend(1000) échoue"), Economy->TrySpend(1000));
	TestEqual(TEXT("Solde inchangé après refus"), Economy->GetMoney(), int64(120));
	TestFalse(TEXT("TrySpend(-5) échoue"), Economy->TrySpend(-5));
	TestEqual(TEXT("Pas de délégué pour un refus"), Listener->MoneyChangedCount, 3);

	TestTrue(TEXT("TrySpend du solde exact réussit"), Economy->TrySpend(120));
	TestEqual(TEXT("Solde à zéro"), Economy->GetMoney(), int64(0));
	TestTrue(TEXT("TrySpend(0) réussit sans délégué"), Economy->TrySpend(0));
	TestEqual(TEXT("Nombre total de diffusions"), Listener->MoneyChangedCount, 4);

	TestEqual(TEXT("Total gagné = somme des AddMoney valides"), Economy->GetTotalMoneyEarned(), int64(150));
	TestEqual(TEXT("Minerai invalide : valeur 0"), Economy->ComputeSellValue(FSFOreInstance()), int64(0));

	Economy->OnMoneyChanged.RemoveAll(Listener);
	return true;
}

// ---------------------------------------------------------------------------------------------------------------------
// Une livraison ne compte que si le type correspond et que la pureté atteint le minimum ; l'article se débloque à la quantité.
// ---------------------------------------------------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSFObjectiveMinPurityTest, "Spellforge.Core.Progression.ObjectiveMinPurity", SFCoreTests::Flags)

bool FSFObjectiveMinPurityTest::RunTest(const FString& Parameters)
{
	USFProgressionSubsystem* Progression = NewObject<USFProgressionSubsystem>(GetTransientPackage());
	USFCoreTestListener* Listener = NewObject<USFCoreTestListener>(GetTransientPackage());
	Progression->OnItemUnlocked.AddDynamic(Listener, &USFCoreTestListener::HandleItemUnlocked);
	Progression->OnObjectiveProgressChanged.AddDynamic(Listener, &USFCoreTestListener::HandleObjectiveProgressChanged);

	const FName ItemId(TEXT("Test_Pickaxe"));
	FSFDeliveryObjective Objective;
	Objective.OreType = SFGameplayTags::Ore_Iron;
	Objective.Quantity = 3;
	Objective.MinPurity = 5;
	Progression->RegisterObjective(ItemId, Objective);

	const FName FreeItemId(TEXT("Test_Free"));
	Progression->RegisterObjective(FreeItemId, FSFDeliveryObjective());
	TestTrue(TEXT("Objectif sans livraison : débloqué d'office"), Progression->IsItemUnlocked(FreeItemId));
	TestEqual(TEXT("Déblocage d'office sans délégué"), Listener->UnlockedItems.Num(), 0);

	TestFalse(TEXT("Article verrouillé au départ"), Progression->IsItemUnlocked(ItemId));

	TestEqual(TEXT("Fer pureté 4 (< 5) : non compté"), Progression->RegisterDelivery(USFOreLibrary::MakeOreInstance(SFGameplayTags::Ore_Iron, 4)), 0);
	TestEqual(TEXT("Charbon pureté 10 : mauvais type, non compté"), Progression->RegisterDelivery(USFOreLibrary::MakeOreInstance(SFGameplayTags::Ore_Coal, 10)), 0);
	TestEqual(TEXT("Minerai invalide : non compté"), Progression->RegisterDelivery(FSFOreInstance()), 0);
	TestEqual(TEXT("Progression toujours à 0"), Progression->GetObjectiveProgress(ItemId), 0);
	TestEqual(TEXT("Pas de diffusion de progression"), Listener->ProgressChangedCount, 0);

	TestEqual(TEXT("Fer pureté 5 (= minimum) : compté"), Progression->RegisterDelivery(USFOreLibrary::MakeOreInstance(SFGameplayTags::Ore_Iron, 5)), 1);
	TestEqual(TEXT("Fer pureté 10 brillant : compté"), Progression->RegisterDelivery(USFOreLibrary::MakeOreInstance(SFGameplayTags::Ore_Iron, 10, true)), 1);
	TestEqual(TEXT("Progression à 2"), Progression->GetObjectiveProgress(ItemId), 2);
	TestEqual(TEXT("Délégué : livrés"), Listener->LastDelivered, 2);
	TestEqual(TEXT("Délégué : demandés"), Listener->LastRequired, 3);
	TestFalse(TEXT("Toujours verrouillé à 2/3"), Progression->IsItemUnlocked(ItemId));

	TestEqual(TEXT("Fer pureté 7 : compté"), Progression->RegisterDelivery(USFOreLibrary::MakeOreInstance(SFGameplayTags::Ore_Iron, 7)), 1);
	TestTrue(TEXT("Débloqué à 3/3"), Progression->IsItemUnlocked(ItemId));
	TestEqual(TEXT("OnItemUnlocked diffusé une fois"), Listener->UnlockedItems.Num(), 1);
	TestTrue(TEXT("OnItemUnlocked porte le bon article"), Listener->UnlockedItems.Num() == 1 && Listener->UnlockedItems[0] == ItemId);

	TestEqual(TEXT("Après déblocage : plus compté"), Progression->RegisterDelivery(USFOreLibrary::MakeOreInstance(SFGameplayTags::Ore_Iron, 9)), 0);
	TestEqual(TEXT("Progression figée à 3"), Progression->GetObjectiveProgress(ItemId), 3);
	TestEqual(TEXT("Pas de second OnItemUnlocked"), Listener->UnlockedItems.Num(), 1);

	TestEqual(TEXT("Article inconnu : progression 0"), Progression->GetObjectiveProgress(TEXT("Inconnu")), 0);
	TestFalse(TEXT("Article inconnu : verrouillé"), Progression->IsItemUnlocked(TEXT("Inconnu")));

	Progression->OnItemUnlocked.RemoveAll(Listener);
	Progression->OnObjectiveProgressChanged.RemoveAll(Listener);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
