// SpellForge - tests d'automatisation du socle (sf-01-core).
// Lancer : Session Frontend > Automation > « Spellforge.Core », ou en ligne de commande -ExecCmds="Automation RunTests Spellforge.Core".

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Core/SFCollision.h"
#include "Core/SFCoreSettings.h"
#include "Core/SFCoreTypes.h"
#include "Core/SFDataTableRows.h"
#include "Core/SFEconomySubsystem.h"
#include "Core/SFGameplayTags.h"
#include "Core/SFOreLibrary.h"
#include "Core/SFProgressionSubsystem.h"
#include "Core/SFSaveGame.h"
#include "Core/SFSaveSubsystem.h"
#include "Curves/CurveFloat.h"
#include "Engine/DataTable.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/ScopeExit.h"
#include "SFCoreTestListener.h"
#include "UObject/Package.h"

namespace SFCoreTests
{
	// Les deux canaux objet SpellForge doivent rester distincts (voir Config/DefaultEngine.ini).
	static_assert(SFCollision::Channel_Grabbable != SFCollision::Channel_Ore, "Canaux de collision SpellForge en conflit");

	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;

	/**
	 * Crée une GameInstance transitoire, non initialisée, qui sert d'Outer aux subsystems testés.
	 * UGameInstanceSubsystem est déclaré Within = GameInstance : tout autre Outer déclenche un ensure (éditeur) ou un check.
	 * @return GameInstance transitoire.
	 */
	static UGameInstance* MakeTestGameInstance()
	{
		return NewObject<UGameInstance>(GetTransientPackage(), NAME_None, RF_Transient);
	}

	/**
	 * Crée un subsystem de GameInstance hors collection, sans appeler Initialize (aucun asset ni réglage projet lu).
	 * @param GameInstance  Outer obligatoire.
	 * @return Subsystem prêt à l'emploi.
	 */
	template <typename TSubsystem>
	static TSubsystem* MakeSubsystem(UGameInstance* GameInstance)
	{
		return NewObject<TSubsystem>(GameInstance, NAME_None, RF_Transient);
	}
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
	UGameInstance* GameInstance = SFCoreTests::MakeTestGameInstance();
	USFEconomySubsystem* Economy = SFCoreTests::MakeSubsystem<USFEconomySubsystem>(GameInstance);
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

	Economy->OnMoneyChanged.RemoveAll(Listener);
	return true;
}

// ---------------------------------------------------------------------------------------------------------------------
// Prix de vente : BasePrice × courbe de pureté × multiplicateur de brillance, arrondi ; 0 pour un minerai inconnu.
// ---------------------------------------------------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSFEconomySellValueTest, "Spellforge.Core.Economy.ComputeSellValue", SFCoreTests::Flags)

bool FSFEconomySellValueTest::RunTest(const FString& Parameters)
{
	UGameInstance* GameInstance = SFCoreTests::MakeTestGameInstance();
	USFEconomySubsystem* Economy = SFCoreTests::MakeSubsystem<USFEconomySubsystem>(GameInstance);

	// Table transitoire : charbon à 10, fer à 2.5 (pour vérifier l'arrondi).
	UDataTable* Table = NewObject<UDataTable>(GetTransientPackage(), NAME_None, RF_Transient);
	Table->RowStruct = FSFOreDefinition::StaticStruct();
	FSFOreDefinition CoalRow;
	CoalRow.BasePrice = 10.f;
	Table->AddRow(SFGameplayTags::Ore_Coal.GetTag().GetTagName(), CoalRow);
	FSFOreDefinition IronRow;
	IronRow.BasePrice = 2.5f;
	Table->AddRow(SFGameplayTags::Ore_Iron.GetTag().GetTagName(), IronRow);

	// Courbe linéaire : pureté 0 -> ×1, 5 -> ×3, 10 -> ×5.
	UCurveFloat* Curve = NewObject<UCurveFloat>(GetTransientPackage(), NAME_None, RF_Transient);
	Curve->FloatCurve.AddKey(0.f, 1.f);
	Curve->FloatCurve.AddKey(5.f, 3.f);
	Curve->FloatCurve.AddKey(10.f, 5.f);

	Economy->SetSellValueSources(Table, Curve);

	const FGameplayTag Coal = SFGameplayTags::Ore_Coal;
	const double Shiny = GetDefault<USFCoreSettings>()->ShinyMultiplier;

	TestEqual(TEXT("Charbon pureté 0 : 10 × 1"), Economy->ComputeSellValue(USFOreLibrary::MakeOreInstance(Coal, 0)), int64(10));
	TestEqual(TEXT("Charbon pureté 5 : 10 × 3"), Economy->ComputeSellValue(USFOreLibrary::MakeOreInstance(Coal, 5)), int64(30));
	TestEqual(TEXT("Charbon pureté 10 : 10 × 5"), Economy->ComputeSellValue(USFOreLibrary::MakeOreInstance(Coal, 10)), int64(50));
	TestEqual(TEXT("Charbon pureté 5 brillant : 10 × 3 × ShinyMultiplier"),
		Economy->ComputeSellValue(USFOreLibrary::MakeOreInstance(Coal, 5, true)), FMath::RoundToInt64(10.0 * 3.0 * Shiny));

	FSFOreInstance OutOfRange(Coal, 0);
	OutOfRange.Purity = 99; // champ brut hors bornes : la pureté est clampée avant lecture de la courbe
	TestEqual(TEXT("Pureté brute 99 lue comme 10"), Economy->ComputeSellValue(OutOfRange), int64(50));

	TestEqual(TEXT("Lingot absent de la table : 0"), Economy->ComputeSellValue(USFOreLibrary::MakeOreInstance(SFGameplayTags::Item_Ingot_Iron, 5)), int64(0));
	TestEqual(TEXT("Minerai invalide : 0"), Economy->ComputeSellValue(FSFOreInstance()), int64(0));

	Economy->SetSellValueSources(Table, nullptr);
	TestEqual(TEXT("Sans courbe : facteur 1"), Economy->ComputeSellValue(USFOreLibrary::MakeOreInstance(Coal, 7)), int64(10));
	TestEqual(TEXT("Arrondi : 2.5 -> 3"), Economy->ComputeSellValue(USFOreLibrary::MakeOreInstance(SFGameplayTags::Ore_Iron, 7)), int64(3));

	Economy->SetSellValueSources(nullptr, nullptr);
	TestEqual(TEXT("Sans table : 0"), Economy->ComputeSellValue(USFOreLibrary::MakeOreInstance(Coal, 5)), int64(0));
	return true;
}

// ---------------------------------------------------------------------------------------------------------------------
// Une livraison ne compte que si le type correspond et que la pureté atteint le minimum ; l'article se débloque à la quantité.
// ---------------------------------------------------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSFObjectiveMinPurityTest, "Spellforge.Core.Progression.ObjectiveMinPurity", SFCoreTests::Flags)

bool FSFObjectiveMinPurityTest::RunTest(const FString& Parameters)
{
	UGameInstance* GameInstance = SFCoreTests::MakeTestGameInstance();
	USFProgressionSubsystem* Progression = SFCoreTests::MakeSubsystem<USFProgressionSubsystem>(GameInstance);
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

// ---------------------------------------------------------------------------------------------------------------------
// Un écouteur peut rappeler RegisterObjective et RegisterDelivery pendant la diffusion sans casser le comptage.
// ---------------------------------------------------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSFReentrantDeliveryTest, "Spellforge.Core.Progression.ReentrantDelivery", SFCoreTests::Flags)

bool FSFReentrantDeliveryTest::RunTest(const FString& Parameters)
{
	UGameInstance* GameInstance = SFCoreTests::MakeTestGameInstance();
	USFProgressionSubsystem* Progression = SFCoreTests::MakeSubsystem<USFProgressionSubsystem>(GameInstance);
	USFCoreTestListener* Listener = NewObject<USFCoreTestListener>(GetTransientPackage());
	Progression->OnObjectiveProgressChanged.AddDynamic(Listener, &USFCoreTestListener::HandleObjectiveProgressChanged);

	const FSFOreInstance Iron = USFOreLibrary::MakeOreInstance(SFGameplayTags::Ore_Iron, 5);
	FSFDeliveryObjective Objective;
	Objective.OreType = SFGameplayTags::Ore_Iron;
	Objective.Quantity = 5;
	Progression->RegisterObjective(TEXT("Test_Main"), Objective);

	Listener->ReentrantTarget = Progression;
	Listener->ReentrantOre = Iron;
	Listener->ReentrantCallsLeft = 1;

	// 1 livraison externe + 1 livraison rappelée par l'écouteur, qui ajoute aussi un objectif pendant la diffusion.
	TestEqual(TEXT("La livraison externe crédite 1 objectif"), Progression->RegisterDelivery(Iron), 1);
	TestEqual(TEXT("Objectif principal : 2 livraisons comptées"), Progression->GetObjectiveProgress(TEXT("Test_Main")), 2);
	TestEqual(TEXT("Objectif ajouté pendant la diffusion : 1 livraison"), Progression->GetObjectiveProgress(TEXT("Test_Reentrant_0")), 1);
	TestEqual(TEXT("3 diffusions de progression"), Listener->ProgressChangedCount, 3);

	Progression->OnObjectiveProgressChanged.RemoveAll(Listener);
	return true;
}

// ---------------------------------------------------------------------------------------------------------------------
// Prix d'un article : Price × PricePerPurchaseMultiplier ^ exemplaires déjà achetés.
// ---------------------------------------------------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSFShopItemPriceTest, "Spellforge.Core.Shop.ItemPrice", SFCoreTests::Flags)

bool FSFShopItemPriceTest::RunTest(const FString& Parameters)
{
	FSFShopItemRow Drill;
	Drill.Price = 225;
	Drill.PricePerPurchaseMultiplier = 2.f;
	TestEqual(TEXT("1er exemplaire : 225"), USFOreLibrary::ComputeShopItemPrice(Drill, 0), int64(225));
	TestEqual(TEXT("2e exemplaire : 450"), USFOreLibrary::ComputeShopItemPrice(Drill, 1), int64(450));
	TestEqual(TEXT("3e exemplaire : 900"), USFOreLibrary::ComputeShopItemPrice(Drill, 2), int64(900));
	TestEqual(TEXT("Nombre d'achats négatif traité comme 0"), USFOreLibrary::ComputeShopItemPrice(Drill, -4), int64(225));
	TestTrue(TEXT("Très grand nombre d'achats : pas de dépassement"), USFOreLibrary::ComputeShopItemPrice(Drill, 200) > 0);

	FSFShopItemRow Plate;
	Plate.Price = 9;
	TestEqual(TEXT("Multiplicateur par défaut 1.0 : prix fixe"), USFOreLibrary::ComputeShopItemPrice(Plate, 7), int64(9));
	TestFalse(TEXT("Pas d'amélioration par défaut"), Plate.GrantsUpgrade());

	Plate.GrantedUpgradeTag = SFGameplayTags::Upgrade_Build_Grid;
	Plate.GrantedUpgradeLevel = 1;
	TestTrue(TEXT("Amélioration renseignée"), Plate.GrantsUpgrade());
	return true;
}

// ---------------------------------------------------------------------------------------------------------------------
// Aller-retour WriteToSave / ReadFromSave des subsystems, et remise à zéro par une sauvegarde vierge (nouvelle partie).
// ---------------------------------------------------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSFSubsystemSaveRoundTripTest, "Spellforge.Core.Save.SubsystemRoundTrip", SFCoreTests::Flags)

bool FSFSubsystemSaveRoundTripTest::RunTest(const FString& Parameters)
{
	UGameInstance* GameInstance = SFCoreTests::MakeTestGameInstance();
	USFSaveGame* Save = NewObject<USFSaveGame>(GetTransientPackage(), NAME_None, RF_Transient);
	USFCoreTestListener* Listener = NewObject<USFCoreTestListener>(GetTransientPackage());

	// --- Économie ---
	USFEconomySubsystem* EconomyA = SFCoreTests::MakeSubsystem<USFEconomySubsystem>(GameInstance);
	EconomyA->AddMoney(500);
	EconomyA->TrySpend(120);
	ISFSaveable::Execute_WriteToSave(EconomyA, Save);
	TestEqual(TEXT("Save : argent"), Save->Money, int64(380));
	TestEqual(TEXT("Save : total gagné"), Save->TotalMoneyEarned, int64(500));

	USFEconomySubsystem* EconomyB = SFCoreTests::MakeSubsystem<USFEconomySubsystem>(GameInstance);
	EconomyB->OnMoneyChanged.AddDynamic(Listener, &USFCoreTestListener::HandleMoneyChanged);
	ISFSaveable::Execute_ReadFromSave(EconomyB, Save);
	TestEqual(TEXT("Relu : argent"), EconomyB->GetMoney(), int64(380));
	TestEqual(TEXT("Relu : total gagné"), EconomyB->GetTotalMoneyEarned(), int64(500));
	TestEqual(TEXT("OnMoneyChanged au chargement"), Listener->LastDelta, int64(380));

	// --- Progression ---
	const FName Pickaxe(TEXT("Test_Pickaxe"));
	const FName Free(TEXT("Test_Free"));
	const FName Bonus(TEXT("Test_Bonus"));
	FSFDeliveryObjective Objective;
	Objective.OreType = SFGameplayTags::Ore_Coal;
	Objective.Quantity = 10;

	USFProgressionSubsystem* ProgressionA = SFCoreTests::MakeSubsystem<USFProgressionSubsystem>(GameInstance);
	ProgressionA->RegisterObjective(Pickaxe, Objective);
	ProgressionA->RegisterObjective(Free, FSFDeliveryObjective());
	ProgressionA->RegisterDelivery(USFOreLibrary::MakeOreInstance(SFGameplayTags::Ore_Coal, 3));
	ProgressionA->RegisterDelivery(USFOreLibrary::MakeOreInstance(SFGameplayTags::Ore_Coal, 8));
	ProgressionA->UnlockItem(Bonus);
	ProgressionA->RegisterPurchase(Bonus);
	TestEqual(TEXT("RegisterPurchase renvoie le nouveau total"), ProgressionA->RegisterPurchase(Bonus), 2);
	ProgressionA->SetUpgradeLevel(SFGameplayTags::Upgrade_Pickaxe_Damage, 2);
	ISFSaveable::Execute_WriteToSave(ProgressionA, Save);

	USFProgressionSubsystem* ProgressionB = SFCoreTests::MakeSubsystem<USFProgressionSubsystem>(GameInstance);
	ProgressionB->RegisterObjective(Pickaxe, Objective);
	ProgressionB->RegisterObjective(Free, FSFDeliveryObjective());
	ProgressionB->OnUpgradeChanged.AddDynamic(Listener, &USFCoreTestListener::HandleUpgradeChanged);
	ISFSaveable::Execute_ReadFromSave(ProgressionB, Save);

	TestEqual(TEXT("Relu : progression"), ProgressionB->GetObjectiveProgress(Pickaxe), 2);
	TestTrue(TEXT("Relu : article débloqué à la main"), ProgressionB->IsItemUnlocked(Bonus));
	TestTrue(TEXT("Relu : article gratuit débloqué"), ProgressionB->IsItemUnlocked(Free));
	TestFalse(TEXT("Relu : article en cours reste verrouillé"), ProgressionB->IsItemUnlocked(Pickaxe));
	TestEqual(TEXT("Relu : achats"), ProgressionB->GetPurchaseCount(Bonus), 2);
	TestEqual(TEXT("Relu : amélioration"), ProgressionB->GetUpgradeLevel(SFGameplayTags::Upgrade_Pickaxe_Damage), 2);
	TestEqual(TEXT("OnUpgradeChanged au chargement"), Listener->ReceivedUpgradeLevels.FindRef(SFGameplayTags::Upgrade_Pickaxe_Damage), 2);

	// --- Nouvelle partie : une sauvegarde vierge remet tout à zéro ---
	USFSaveGame* Blank = NewObject<USFSaveGame>(GetTransientPackage(), NAME_None, RF_Transient);
	ISFSaveable::Execute_ReadFromSave(EconomyB, Blank);
	ISFSaveable::Execute_ReadFromSave(ProgressionB, Blank);

	TestEqual(TEXT("Vierge : argent à 0"), EconomyB->GetMoney(), int64(0));
	TestEqual(TEXT("Vierge : total gagné à 0"), EconomyB->GetTotalMoneyEarned(), int64(0));
	TestEqual(TEXT("Vierge : progression à 0"), ProgressionB->GetObjectiveProgress(Pickaxe), 0);
	TestFalse(TEXT("Vierge : article débloqué à la main reverrouillé"), ProgressionB->IsItemUnlocked(Bonus));
	TestTrue(TEXT("Vierge : article gratuit toujours débloqué"), ProgressionB->IsItemUnlocked(Free));
	TestEqual(TEXT("Vierge : achats à 0"), ProgressionB->GetPurchaseCount(Bonus), 0);
	TestEqual(TEXT("Vierge : amélioration à 0"), ProgressionB->GetUpgradeLevel(SFGameplayTags::Upgrade_Pickaxe_Damage), 0);
	TestEqual(TEXT("OnUpgradeChanged signale le retour à 0"), Listener->ReceivedUpgradeLevels.FindRef(SFGameplayTags::Upgrade_Pickaxe_Damage), 0);

	EconomyB->OnMoneyChanged.RemoveAll(Listener);
	ProgressionB->OnUpgradeChanged.RemoveAll(Listener);
	return true;
}

// ---------------------------------------------------------------------------------------------------------------------
// Emplacements de sauvegarde : nouvelle partie sans écraser, effacement, fermeture depuis le menu.
// ---------------------------------------------------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSFSaveSlotsTest, "Spellforge.Core.Save.Slots", SFCoreTests::Flags)

bool FSFSaveSlotsTest::RunTest(const FString& Parameters)
{
	// Noms de fichiers propres au test : les sauvegardes du joueur ne sont jamais touchées.
	USFCoreSettings* Settings = GetMutableDefault<USFCoreSettings>();
	const FString OldName = Settings->SaveSlotName;
	const int32 OldCount = Settings->SaveSlotCount;
	Settings->SaveSlotName = TEXT("SpellForge_TestSlots");
	Settings->SaveSlotCount = 3;

	USFSaveSubsystem* Save = SFCoreTests::MakeSubsystem<USFSaveSubsystem>(SFCoreTests::MakeTestGameInstance());
	auto DeleteTestFiles = [Save, Settings]()
	{
		for (int32 Index = 0; Index < 3; ++Index)
		{
			UGameplayStatics::DeleteGameInSlot(Save->GetSlotName(Index), Settings->SaveUserIndex);
		}
	};
	DeleteTestFiles();
	ON_SCOPE_EXIT
	{
		DeleteTestFiles();
		Settings->SaveSlotName = OldName;
		Settings->SaveSlotCount = OldCount;
	};

	TestEqual(TEXT("Le 1er emplacement garde le nom historique"), Save->GetSlotName(0), FString(TEXT("SpellForge_TestSlots")));
	TestEqual(TEXT("Le 2e ajoute _2"), Save->GetSlotName(1), FString(TEXT("SpellForge_TestSlots_2")));
	TestFalse(TEXT("Aucune sauvegarde au départ"), Save->HasAnySaveGame());

	TestTrue(TEXT("Nouvelle partie"), Save->StartNewGame());
	TestEqual(TEXT("... dans l'emplacement 0"), Save->GetActiveSlotIndex(), 0);
	Save->GetCurrentSave()->Money = 123;
	TestTrue(TEXT("Écriture"), Save->SaveGame());

	TestTrue(TEXT("2e nouvelle partie"), Save->StartNewGame());
	TestEqual(TEXT("... dans l'emplacement 1"), Save->GetActiveSlotIndex(), 1);
	TestEqual(TEXT("... qui repart de zéro"), Save->GetCurrentSave()->Money, int64(0));
	Save->SaveGame();
	TestEqual(TEXT("La 1re partie est intacte"), Save->GetSlotInfo(0).Money, int64(123));

	Save->StartNewGame();
	Save->SaveGame();
	TestFalse(TEXT("Plus d'emplacement libre"), Save->StartNewGame());

	TestTrue(TEXT("Effacer l'emplacement 1"), Save->DeleteSlot(1));
	TestFalse(TEXT("... il est libre"), Save->GetSlotInfo(1).bExists);
	TestTrue(TEXT("... et les autres restent"), Save->GetSlotInfo(0).bExists);
	// Le refus d'un numéro invalide écrit un avertissement : il est attendu, le test reste vert.
	AddExpectedError(TEXT("emplacement 7 inexistant"), EAutomationExpectedErrorFlags::Contains, 1);
	TestFalse(TEXT("Numéro invalide refusé"), Save->OpenSlot(7));

	Save->OpenSlot(0);
	TestEqual(TEXT("Rouvrir relit la 1re partie"), Save->GetCurrentSave()->Money, int64(123));
	Save->CloseActiveSlot();
	TestFalse(TEXT("Partie fermée : aucune écriture"), Save->SaveGame());
	return true;
}

// ---------------------------------------------------------------------------------------------------------------------
// Enregistrements génériques et sérialisation des propriétés SaveGame.
// ---------------------------------------------------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSFSaveRecordsTest, "Spellforge.Core.Save.RecordsAndSerialization", SFCoreTests::Flags)

bool FSFSaveRecordsTest::RunTest(const FString& Parameters)
{
	USFSaveGame* Save = NewObject<USFSaveGame>(GetTransientPackage(), NAME_None, RF_Transient);

	FSFSaveRecord Unnamed;
	TestFalse(TEXT("SetRecord sans identifiant refusé"), Save->SetRecord(Unnamed));

	FSFSaveRecord PlateA;
	PlateA.RecordId = TEXT("Plate_A");
	PlateA.Category = TEXT("Building");
	PlateA.Transform.SetLocation(FVector(100.0, 0.0, 0.0));
	PlateA.Values.Add(TEXT("Rotation"), TEXT("90"));
	FSFSaveRecord PlateB = PlateA;
	PlateB.RecordId = TEXT("Plate_B");
	FSFSaveRecord Geode;
	Geode.RecordId = TEXT("Geode_1");
	Geode.Category = TEXT("Ore");

	TestTrue(TEXT("SetRecord A"), Save->SetRecord(PlateA));
	TestTrue(TEXT("SetRecord B"), Save->SetRecord(PlateB));
	TestTrue(TEXT("SetRecord géode"), Save->SetRecord(Geode));

	FSFSaveRecord Found;
	TestTrue(TEXT("FindRecord A"), Save->FindRecord(TEXT("Plate_A"), Found));
	TestEqual(TEXT("Transform conservé"), Found.Transform.GetLocation().X, 100.0);
	TestEqual(TEXT("Valeur conservée"), Found.Values.FindRef(TEXT("Rotation")), FString(TEXT("90")));
	TestFalse(TEXT("FindRecord inconnu"), Save->FindRecord(TEXT("Inconnu"), Found));

	TestEqual(TEXT("2 enregistrements Building"), Save->GetRecordsInCategory(TEXT("Building")).Num(), 2);
	TestEqual(TEXT("RemoveRecordsInCategory renvoie 2"), Save->RemoveRecordsInCategory(TEXT("Building")), 2);
	TestEqual(TEXT("Il reste la géode"), Save->Records.Num(), 1);
	TestTrue(TEXT("RemoveRecord géode"), Save->RemoveRecord(TEXT("Geode_1")));
	TestFalse(TEXT("RemoveRecord déjà supprimé"), Save->RemoveRecord(TEXT("Geode_1")));

	TestEqual(TEXT("MakeActorRecordId(nullptr)"), USFSaveGame::MakeActorRecordId(nullptr), FName(NAME_None));

	// --- Propriétés SaveGame ---
	USFCoreTestSaveable* Source = NewObject<USFCoreTestSaveable>(GetTransientPackage());
	Source->SavedInt = 42;
	Source->SavedString = TEXT("Forge");
	Source->SavedTag = SFGameplayTags::Ore_Iron;
	Source->NotSaved = 7;

	const TArray<uint8> Payload = USFSaveGame::SerializeSaveGameProperties(Source);
	TestTrue(TEXT("Payload non vide"), Payload.Num() > 0);

	USFCoreTestSaveable* Target = NewObject<USFCoreTestSaveable>(GetTransientPackage());
	TestTrue(TEXT("Désérialisation réussie"), USFSaveGame::DeserializeSaveGameProperties(Target, Payload));
	TestEqual(TEXT("Entier SaveGame restauré"), Target->SavedInt, 42);
	TestEqual(TEXT("Texte SaveGame restauré"), Target->SavedString, FString(TEXT("Forge")));
	TestTrue(TEXT("Tag SaveGame restauré"), Target->SavedTag == SFGameplayTags::Ore_Iron.GetTag());
	TestEqual(TEXT("Propriété sans SaveGame ignorée"), Target->NotSaved, 0);

	TestFalse(TEXT("Payload vide refusé"), USFSaveGame::DeserializeSaveGameProperties(Target, TArray<uint8>()));
	TestFalse(TEXT("Objet nul refusé"), USFSaveGame::DeserializeSaveGameProperties(nullptr, Payload));
	TestEqual(TEXT("Objet nul : payload vide"), USFSaveGame::SerializeSaveGameProperties(nullptr).Num(), 0);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
