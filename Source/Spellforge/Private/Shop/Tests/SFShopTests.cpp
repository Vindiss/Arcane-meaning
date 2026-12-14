// SpellForge - tests d'automatisation de la boutique (sf-05).
// Lancer : Session Frontend > Automation > « Spellforge.Shop ».

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Core/SFDataTableRows.h"
#include "Core/SFEconomySubsystem.h"
#include "Core/SFGameplayTags.h"
#include "Core/SFProgressionSubsystem.h"
#include "Engine/DataTable.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "SFShopTestOre.h"
#include "Shop/SFDeliveryZone.h"
#include "Shop/SFPurchaseZone.h"
#include "Shop/SFShopDisplay.h"
#include "Shop/SFShopItem.h"
#include "Shop/SFShopScroll.h"
#include "UObject/Package.h"

namespace SFShopTests
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;

	/** Prix de l'article d'étage 2 dans la table de test. */
	constexpr int64 Price = 100;

	/** Monde transitoire avec une boutique complète et des subsystems isolés (aucune sauvegarde). */
	struct FFixture
	{
		UWorld* World = nullptr;
		USFEconomySubsystem* Economy = nullptr;
		USFProgressionSubsystem* Progression = nullptr;
		UDataTable* Items = nullptr;
		ASFDeliveryZone* Delivery = nullptr;
		ASFPurchaseZone* Purchase = nullptr;
		ASFShopDisplay* Display = nullptr;

		/** Construit la table (étage 2 : deux charbons de pureté 5) et place la boutique. */
		FFixture()
		{
			World = UWorld::CreateWorld(EWorldType::Game, false);
			GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
			World->InitializeActorsForPlay(FURL());

			UGameInstance* GameInstance = NewObject<UGameInstance>(GetTransientPackage(), NAME_None, RF_Transient);
			Economy = NewObject<USFEconomySubsystem>(GameInstance, NAME_None, RF_Transient);
			Progression = NewObject<USFProgressionSubsystem>(GameInstance, NAME_None, RF_Transient);

			Items = NewObject<UDataTable>(GetTransientPackage(), NAME_None, RF_Transient);
			Items->RowStruct = FSFShopItemRow::StaticStruct();
			FSFShopItemRow Floor2;
			Floor2.Price = static_cast<int32>(Price);
			Floor2.UnlockObjective.OreType = SFGameplayTags::Ore_Coal;
			Floor2.UnlockObjective.Quantity = 2;
			Floor2.UnlockObjective.MinPurity = 5;
			Floor2.GrantedUpgradeTag = SFGameplayTags::Upgrade_Floor_2;
			Floor2.GrantedUpgradeLevel = 1;
			Items->AddRow(TEXT("Floor2"), Floor2);
			Progression->RegisterObjectivesFromTable(Items);

			Delivery = World->SpawnActor<ASFDeliveryZone>(FVector::ZeroVector, FRotator::ZeroRotator);
			Delivery->SetProgression(Progression);
			Purchase = World->SpawnActor<ASFPurchaseZone>(FVector(1000.f, 0.f, 0.f), FRotator::ZeroRotator);
			Purchase->SetSubsystems(Economy, Progression);
			Display = World->SpawnActor<ASFShopDisplay>(FVector(2000.f, 0.f, 0.f), FRotator::ZeroRotator);
			Display->ArticleRow.DataTable = Items;
			Display->ArticleRow.RowName = TEXT("Floor2");
			Display->SetProgression(Progression);
			Display->RefreshDisplay();
		}

		/** Détruit le monde transitoire. */
		~FFixture()
		{
			Display->SetProgression(nullptr);
			GEngine->DestroyWorldContext(World);
			World->DestroyWorld(false);
		}

		/**
		 * Pose un charbon dans la zone de livraison.
		 * @param Purity  Pureté.
		 * @return Minerai créé.
		 */
		ASFShopTestOre* SpawnCoal(int32 Purity)
		{
			ASFShopTestOre* Ore = World->SpawnActor<ASFShopTestOre>(Delivery->GetActorLocation(), FRotator::ZeroRotator);
			Ore->Ore = FSFOreInstance(SFGameplayTags::Ore_Coal, Purity);
			return Ore;
		}

		/**
		 * Ajoute une ligne à la table et enregistre son objectif (quantité 0 : débloquée d'office).
		 * @param RowName  Nom de la ligne.
		 * @param Row      Contenu.
		 */
		void AddRow(FName RowName, const FSFShopItemRow& Row)
		{
			Items->AddRow(RowName, Row);
			Progression->RegisterObjectivesFromTable(Items);
		}

		/**
		 * Crée l'article physique d'une ligne, comme le ferait un présentoir.
		 * @param RowName  Nom de la ligne.
		 * @return Article créé.
		 */
		ASFShopItem* SpawnItem(FName RowName)
		{
			ASFShopItem* Item = World->SpawnActor<ASFShopItem>(FVector(3000.f, 0.f, 0.f), FRotator::ZeroRotator);
			FDataTableRowHandle Handle;
			Handle.DataTable = Items;
			Handle.RowName = RowName;
			Item->InitializeItem(Handle, nullptr);
			return Item;
		}
	};
}

// ---------------------------------------------------------------------------------------------------------------------
// La livraison respecte la pureté, ignore un minerai tenu, ne consomme rien et ne compte qu'une fois.
// ---------------------------------------------------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSFShopDeliveryTest, "Spellforge.Shop.Delivery", SFShopTests::Flags)

bool FSFShopDeliveryTest::RunTest(const FString& Parameters)
{
	SFShopTests::FFixture Fixture;
	ASFShopTestOre* Poor = Fixture.SpawnCoal(4);
	ASFShopTestOre* Held = Fixture.SpawnCoal(6);
	Held->bHeld = true;
	ASFShopTestOre* Good = Fixture.SpawnCoal(5);

	Fixture.Delivery->ProcessZone();
	Fixture.Delivery->ProcessZone();
	TestEqual(TEXT("Seul le charbon posé et assez pur compte, une fois"), Fixture.Progression->GetObjectiveProgress(TEXT("Floor2")), 1);
	TestTrue(TEXT("Le minerai n'est pas consommé"), IsValid(Good) && IsValid(Poor));
	TestNull(TEXT("Pas d'article avant le déblocage"), Fixture.Display->GetSpawnedItem());

	Held->bHeld = false;
	Fixture.Delivery->ProcessZone();
	TestTrue(TEXT("Objectif atteint"), Fixture.Progression->IsItemUnlocked(TEXT("Floor2")));
	TestNotNull(TEXT("L'article apparaît sur le présentoir"), Fixture.Display->GetSpawnedItem());
	return true;
}

// ---------------------------------------------------------------------------------------------------------------------
// Refus sans argent, puis achat qui débloque l'étage 2 une seule fois.
// ---------------------------------------------------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSFShopPurchaseTest, "Spellforge.Shop.Purchase", SFShopTests::Flags)

bool FSFShopPurchaseTest::RunTest(const FString& Parameters)
{
	SFShopTests::FFixture Fixture;
	Fixture.Progression->UnlockItem(TEXT("Floor2"));
	ASFShopItem* Item = Fixture.Display->GetSpawnedItem();
	if (!TestNotNull(TEXT("Article présent"), Item))
	{
		return false;
	}

	Fixture.Economy->AddMoney(SFShopTests::Price - 1);
	TestTrue(TEXT("Refus : pas assez d'argent"), Fixture.Purchase->TryPurchase(Item) == ESFPurchaseResult::NotEnoughMoney);
	TestEqual(TEXT("Rien n'est débité"), Fixture.Economy->GetMoney(), SFShopTests::Price - 1);
	TestTrue(TEXT("L'article reste"), IsValid(Item));

	Fixture.Economy->AddMoney(1);
	Item->SetActorLocation(Fixture.Purchase->GetActorLocation(), false, nullptr, ETeleportType::TeleportPhysics);
	Fixture.Purchase->ProcessZone();
	TestEqual(TEXT("Débité"), Fixture.Economy->GetMoney(), static_cast<int64>(0));
	TestEqual(TEXT("Étage 2 débloqué"), Fixture.Progression->GetUpgradeLevel(SFGameplayTags::Upgrade_Floor_2), 1);
	TestFalse(TEXT("L'article est consommé"), IsValid(Item));

	Fixture.Display->RefreshDisplay();
	TestNull(TEXT("Une amélioration ne se rachète pas"), Fixture.Display->GetSpawnedItem());
	return true;
}

// ---------------------------------------------------------------------------------------------------------------------
// Le parchemin est toujours utilisable et s'ouvre par l'interaction.
// ---------------------------------------------------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSFShopScrollTest, "Spellforge.Shop.Scroll", SFShopTests::Flags)

bool FSFShopScrollTest::RunTest(const FString& Parameters)
{
	SFShopTests::FFixture Fixture;
	ASFShopScroll* Scroll = Fixture.World->SpawnActor<ASFShopScroll>();

	TestFalse(TEXT("Fermée au départ"), Scroll->IsShopOpened());
	TestTrue(TEXT("Utilisable"), ISFInteractable::Execute_CanInteract(Scroll, nullptr));
	TestFalse(TEXT("Texte d'interaction présent"), ISFInteractable::Execute_GetInteractionText(Scroll).IsEmpty());

	ISFInteractable::Execute_Interact(Scroll, nullptr);
	TestTrue(TEXT("Ouverte par l'interaction"), Scroll->IsShopOpened());
	TestTrue(TEXT("Reste utilisable"), ISFInteractable::Execute_CanInteract(Scroll, nullptr));
	return true;
}

// ---------------------------------------------------------------------------------------------------------------------
// Un article avec ItemClass est livré, rachetable, et son prix suit le multiplicateur.
// ---------------------------------------------------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSFShopRepeatableTest, "Spellforge.Shop.Repeatable", SFShopTests::Flags)

bool FSFShopRepeatableTest::RunTest(const FString& Parameters)
{
	SFShopTests::FFixture Fixture;
	FSFShopItemRow Machine;
	Machine.Price = 10;
	Machine.PricePerPurchaseMultiplier = 2.f;
	Machine.ItemClass = ASFShopTestOre::StaticClass();
	Fixture.AddRow(TEXT("Machine"), Machine);
	Fixture.Economy->AddMoney(30);

	TestTrue(TEXT("Premier achat"), Fixture.Purchase->TryPurchase(Fixture.SpawnItem(TEXT("Machine"))) == ESFPurchaseResult::Success);
	TestEqual(TEXT("Premier prix : 10"), Fixture.Economy->GetMoney(), static_cast<int64>(20));
	TestTrue(TEXT("Second achat"), Fixture.Purchase->TryPurchase(Fixture.SpawnItem(TEXT("Machine"))) == ESFPurchaseResult::Success);
	TestEqual(TEXT("Second prix : 20"), Fixture.Economy->GetMoney(), static_cast<int64>(0));
	TestEqual(TEXT("Deux achats comptés"), Fixture.Progression->GetPurchaseCount(TEXT("Machine")), 2);

	int32 Delivered = 0;
	for (TActorIterator<ASFShopTestOre> It(Fixture.World); It; ++It)
	{
		++Delivered;
	}
	TestEqual(TEXT("Deux acteurs livrés"), Delivered, 2);
	return true;
}

// ---------------------------------------------------------------------------------------------------------------------
// Le niveau 2 d'une amélioration n'est achetable qu'après le niveau 1.
// ---------------------------------------------------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSFShopPreviousLevelTest, "Spellforge.Shop.PreviousLevel", SFShopTests::Flags)

bool FSFShopPreviousLevelTest::RunTest(const FString& Parameters)
{
	SFShopTests::FFixture Fixture;
	FSFShopItemRow Level1;
	Level1.Price = 10;
	Level1.GrantedUpgradeTag = SFGameplayTags::Upgrade_Pickaxe_Damage;
	Level1.GrantedUpgradeLevel = 1;
	FSFShopItemRow Level2 = Level1;
	Level2.GrantedUpgradeLevel = 2;
	Fixture.AddRow(TEXT("Level1"), Level1);
	Fixture.AddRow(TEXT("Level2"), Level2);
	Fixture.Economy->AddMoney(20);

	TestTrue(TEXT("Niveau précédent requis"),
		USFShopLibrary::GetOfferState(Level2, TEXT("Level2"), Fixture.Progression) == ESFShopOfferState::NeedsPreviousLevel);
	TestTrue(TEXT("Niveau 2 refusé"), Fixture.Purchase->TryPurchase(Fixture.SpawnItem(TEXT("Level2"))) == ESFPurchaseResult::Unavailable);
	TestEqual(TEXT("Rien n'est débité"), Fixture.Economy->GetMoney(), static_cast<int64>(20));

	TestTrue(TEXT("Niveau 1 acheté"), Fixture.Purchase->TryPurchase(Fixture.SpawnItem(TEXT("Level1"))) == ESFPurchaseResult::Success);
	TestTrue(TEXT("Niveau 2 acheté ensuite"), Fixture.Purchase->TryPurchase(Fixture.SpawnItem(TEXT("Level2"))) == ESFPurchaseResult::Success);
	TestEqual(TEXT("Niveau final"), Fixture.Progression->GetUpgradeLevel(SFGameplayTags::Upgrade_Pickaxe_Damage), 2);
	return true;
}

// ---------------------------------------------------------------------------------------------------------------------
// Une ligne sans tag ni classe, ou avec un tag sans niveau, est indisponible et jamais débitée.
// ---------------------------------------------------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSFShopUnavailableRowTest, "Spellforge.Shop.UnavailableRow", SFShopTests::Flags)

bool FSFShopUnavailableRowTest::RunTest(const FString& Parameters)
{
	SFShopTests::FFixture Fixture;
	FSFShopItemRow Empty;
	Empty.Price = 10;
	FSFShopItemRow NoLevel = Empty;
	NoLevel.GrantedUpgradeTag = SFGameplayTags::Upgrade_Pickaxe_Damage;
	Fixture.AddRow(TEXT("Empty"), Empty);
	Fixture.AddRow(TEXT("NoLevel"), NoLevel);
	Fixture.Economy->AddMoney(100);

	for (const FName RowName : { FName(TEXT("Empty")), FName(TEXT("NoLevel")) })
	{
		ASFShopItem* Item = Fixture.SpawnItem(RowName);
		TestTrue(TEXT("Achat refusé"), Fixture.Purchase->TryPurchase(Item) == ESFPurchaseResult::Unavailable);
		TestTrue(TEXT("L'article reste"), IsValid(Item));

		Fixture.Display->ArticleRow.RowName = RowName;
		Fixture.Display->RefreshDisplay();
		TestNull(TEXT("Aucun article sur le présentoir"), Fixture.Display->GetSpawnedItem());
	}
	TestEqual(TEXT("Rien n'est débité"), Fixture.Economy->GetMoney(), static_cast<int64>(100));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
