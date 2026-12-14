// SpellForge - tests d'automatisation de l'ascenseur (sf-04).
// Lancer : Session Frontend > Automation > « Spellforge.Elevator ».
// Les objets sont attachés à l'ascenseur pour simuler le transport : la physique elle-même se vérifie en jeu.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Core/SFDataTableRows.h"
#include "Core/SFEconomySubsystem.h"
#include "Core/SFEventsSubsystem.h"
#include "Core/SFGameplayTags.h"
#include "Core/SFProgressionSubsystem.h"
#include "Elevator/SFElevator.h"
#include "Elevator/SFElevatorLever.h"
#include "Elevator/SFElevatorStop.h"
#include "Engine/DataTable.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "SFElevatorTestSellable.h"
#include "UObject/Package.h"

namespace SFElevatorTests
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;

	/** Prix de base du charbon dans la table de test. */
	constexpr int64 CoalPrice = 10;

	/** Monde transitoire avec deux étages, une surface, un ascenseur et des subsystems isolés (aucune sauvegarde). */
	struct FFixture
	{
		UWorld* World = nullptr;
		USFEconomySubsystem* Economy = nullptr;
		USFProgressionSubsystem* Progression = nullptr;
		ASFElevator* Elevator = nullptr;
		ASFElevatorStop* Floor1 = nullptr;
		ASFElevatorStop* Floor2 = nullptr;

		/**
		 * Construit le décor et initialise l'ascenseur.
		 * @param bUnlockFloor2    Débloque l'étage 2 avant l'initialisation.
		 * @param bStartAtSurface  Fait démarrer l'ascenseur à la surface ; sinon à l'étage débloqué le plus profond.
		 */
		explicit FFixture(bool bUnlockFloor2, bool bStartAtSurface = false)
		{
			World = UWorld::CreateWorld(EWorldType::Game, false);
			GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
			// Sans acteurs initialisés, AActor::ProcessEvent ignore les appels d'interface (Interact, GetOreInstance).
			World->InitializeActorsForPlay(FURL());

			UGameInstance* GameInstance = NewObject<UGameInstance>(GetTransientPackage(), NAME_None, RF_Transient);
			Economy = NewObject<USFEconomySubsystem>(GameInstance, NAME_None, RF_Transient);
			Progression = NewObject<USFProgressionSubsystem>(GameInstance, NAME_None, RF_Transient);
			USFEventsSubsystem* Events = NewObject<USFEventsSubsystem>(GameInstance, NAME_None, RF_Transient);

			UDataTable* Ores = NewObject<UDataTable>(GetTransientPackage(), NAME_None, RF_Transient);
			Ores->RowStruct = FSFOreDefinition::StaticStruct();
			FSFOreDefinition Coal;
			Coal.BasePrice = static_cast<float>(CoalPrice);
			Ores->AddRow(SFGameplayTags::Ore_Coal.GetTag().GetTagName(), Coal);
			Economy->SetSellValueSources(Ores, nullptr);

			Floor2 = SpawnStop(0.f, 2);
			Floor2->UnlockTag = SFGameplayTags::Upgrade_Floor_2;
			Floor1 = SpawnStop(1000.f, 1);
			SpawnStop(2000.f, 0)->bIsSurface = true;

			if (bUnlockFloor2)
			{
				Progression->SetUpgradeLevel(SFGameplayTags::Upgrade_Floor_2, 1);
			}

			Elevator = World->SpawnActor<ASFElevator>();
			Elevator->SetSubsystems(Economy, Events, Progression);
			// Fixé par le test : la valeur par défaut du jeu ne doit pas changer les scénarios.
			Elevator->bStartAtSurface = bStartAtSurface;
			Elevator->InitializeElevator();
		}

		/** Détruit le monde transitoire. */
		~FFixture()
		{
			GEngine->DestroyWorldContext(World);
			World->DestroyWorld(false);
		}

		/**
		 * Place un arrêt.
		 * @param Height  Altitude de l'arrêt.
		 * @param Floor   Numéro d'étage.
		 * @return Arrêt créé.
		 */
		ASFElevatorStop* SpawnStop(float Height, int32 Floor)
		{
			ASFElevatorStop* Stop = World->SpawnActor<ASFElevatorStop>(FVector(0.f, 0.f, Height), FRotator::ZeroRotator);
			Stop->FloorNumber = Floor;
			return Stop;
		}

		/**
		 * Dépose une géode de charbon dans la cabine et l'y attache.
		 * @return Géode créée.
		 */
		ASFElevatorTestSellable* SpawnCoalInside()
		{
			const FVector Location = Elevator->GetActorLocation() + FVector(0.f, 0.f, 50.f);
			ASFElevatorTestSellable* Item = World->SpawnActor<ASFElevatorTestSellable>(Location, FRotator::ZeroRotator);
			Item->Ore = FSFOreInstance(SFGameplayTags::Ore_Coal, 0);
			Item->AttachToActor(Elevator, FAttachmentTransformRules::KeepWorldTransform);
			return Item;
		}

		/**
		 * Simule le cycle par pas de 0,1 s.
		 * @param Seconds  Durée simulée.
		 */
		void Advance(float Seconds)
		{
			for (int32 Step = FMath::RoundToInt(Seconds * 10.f); Step > 0; --Step)
			{
				Elevator->AdvanceElevator(0.1f);
			}
		}

		/**
		 * Simule jusqu'à un état donné à un étage donné (60 s au plus).
		 * @param State  État attendu.
		 * @param Floor  Étage courant attendu (-1 : surface).
		 * @return true si la situation a été atteinte.
		 */
		bool AdvanceUntil(ESFElevatorState State, int32 Floor)
		{
			for (int32 Step = 0; Step < 600; ++Step)
			{
				if (Elevator->GetElevatorState() == State && Elevator->GetCurrentFloor() == Floor)
				{
					return true;
				}
				Elevator->AdvanceElevator(0.1f);
			}
			return false;
		}
	};
}

// ---------------------------------------------------------------------------------------------------------------------
// Un objet sorti du volume avant l'arrivée en haut n'est pas vendu.
// ---------------------------------------------------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSFElevatorSellOnlyInsideTest, "Spellforge.Elevator.SellOnlyWhatIsStillInside", SFElevatorTests::Flags)

bool FSFElevatorSellOnlyInsideTest::RunTest(const FString& Parameters)
{
	SFElevatorTests::FFixture Fixture(false);
	ASFElevatorTestSellable* Kept = Fixture.SpawnCoalInside();
	ASFElevatorTestSellable* Fallen = Fixture.SpawnCoalInside();

	TestTrue(TEXT("Le levier de l'étage 1 lance le départ"), Fixture.Elevator->UseLever(Fixture.Floor1) == ESFElevatorLeverAction::Depart);
	Fixture.Advance(5.f);
	TestTrue(TEXT("En montée à mi-course"), Fixture.Elevator->GetElevatorState() == ESFElevatorState::GoingUp);
	TestEqual(TEXT("Rien n'est vendu pendant la montée"), Fixture.Economy->GetMoney(), static_cast<int64>(0));

	Fallen->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	Fallen->SetActorLocation(FVector(5000.f, 0.f, 0.f));

	TestTrue(TEXT("Arrive en haut et vend"), Fixture.AdvanceUntil(ESFElevatorState::Selling, ASFElevatorStop::SurfaceFloor));
	TestEqual(TEXT("Seul l'objet resté dedans est payé"), Fixture.Economy->GetMoney(), SFElevatorTests::CoalPrice);
	TestFalse(TEXT("L'objet vendu est détruit"), IsValid(Kept));
	TestTrue(TEXT("L'objet tombé existe toujours"), IsValid(Fallen));

	TestTrue(TEXT("Redescend à l'étage 1"), Fixture.AdvanceUntil(ESFElevatorState::Receiving, 1));
	return true;
}

// ---------------------------------------------------------------------------------------------------------------------
// Étages verrouillés, appels sans vente, appel mémorisé, retour à l'étage débloqué le plus profond.
// ---------------------------------------------------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSFElevatorCallsTest, "Spellforge.Elevator.CallsAndFloors", SFElevatorTests::Flags)

bool FSFElevatorCallsTest::RunTest(const FString& Parameters)
{
	{
		SFElevatorTests::FFixture Locked(false);
		TestEqual(TEXT("Étage 2 verrouillé : départ à l'étage 1"), Locked.Elevator->GetCurrentFloor(), 1);
		TestTrue(TEXT("Levier d'un étage verrouillé inopérant"), Locked.Elevator->UseLever(Locked.Floor2) == ESFElevatorLeverAction::Unavailable);
	}

	SFElevatorTests::FFixture Fixture(true);
	TestEqual(TEXT("Démarre à l'étage débloqué le plus profond"), Fixture.Elevator->GetCurrentFloor(), 2);

	// Appel : l'ascenseur vient sans rien vendre.
	Fixture.SpawnCoalInside();
	TestTrue(TEXT("Appel depuis l'étage 1"), Fixture.Elevator->UseLever(Fixture.Floor1) == ESFElevatorLeverAction::Call);
	TestTrue(TEXT("Il monte"), Fixture.Elevator->GetElevatorState() == ESFElevatorState::GoingUp);
	TestTrue(TEXT("Il arrive à l'étage 1"), Fixture.AdvanceUntil(ESFElevatorState::Receiving, 1));
	TestEqual(TEXT("Un appel ne vend rien"), Fixture.Economy->GetMoney(), static_cast<int64>(0));

	// Appel pendant un trajet : mémorisé, puis servi après la vente.
	Fixture.Elevator->UseLever(Fixture.Floor1);
	TestTrue(TEXT("Appel de l'étage 2 mémorisé"), Fixture.Elevator->UseLever(Fixture.Floor2) == ESFElevatorLeverAction::QueueCall);
	TestTrue(TEXT("Pas de doublon"), Fixture.Elevator->UseLever(Fixture.Floor2) == ESFElevatorLeverAction::AlreadyQueued);
	TestTrue(TEXT("Appel de l'étage quitté mémorisé aussi"), Fixture.Elevator->UseLever(Fixture.Floor1) == ESFElevatorLeverAction::QueueCall);
	TestTrue(TEXT("Sert d'abord l'étage 2"), Fixture.AdvanceUntil(ESFElevatorState::Receiving, 2));
	TestEqual(TEXT("La vente a eu lieu"), Fixture.Economy->GetMoney(), SFElevatorTests::CoalPrice);
	Fixture.Advance(1.f);
	TestTrue(TEXT("Marque une pause avant l'appel suivant"), Fixture.Elevator->GetElevatorState() == ESFElevatorState::Receiving);
	TestTrue(TEXT("Puis sert l'étage 1"), Fixture.AdvanceUntil(ESFElevatorState::Receiving, 1));

	// Sans appel, retour à l'étage le plus profond.
	Fixture.Elevator->UseLever(Fixture.Floor1);
	TestTrue(TEXT("Retour à l'étage 2"), Fixture.AdvanceUntil(ESFElevatorState::Receiving, 2));
	return true;
}

// ---------------------------------------------------------------------------------------------------------------------
// Le levier joue son va-et-vient avant de solliciter l'ascenseur.
// ---------------------------------------------------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSFElevatorLeverTest, "Spellforge.Elevator.LeverSwingsThenActs", SFElevatorTests::Flags)

bool FSFElevatorLeverTest::RunTest(const FString& Parameters)
{
	SFElevatorTests::FFixture Fixture(false);
	ASFElevatorLever* Lever = Fixture.World->SpawnActor<ASFElevatorLever>();
	Lever->Elevator = Fixture.Elevator;
	Lever->Stop = Fixture.Floor1;

	ISFInteractable::Execute_Interact(Lever, nullptr);
	TestFalse(TEXT("Levier bloqué pendant son animation"), ISFInteractable::Execute_CanInteract(Lever, nullptr));
	Lever->AdvanceLever(Lever->SwingDuration * 0.5f);
	TestTrue(TEXT("Pas de départ avant la fin du va-et-vient"), Fixture.Elevator->GetElevatorState() == ESFElevatorState::Receiving);
	Lever->AdvanceLever(Lever->SwingDuration);
	TestTrue(TEXT("Départ à la fin du va-et-vient"), Fixture.Elevator->GetElevatorState() == ESFElevatorState::GoingUp);
	TestTrue(TEXT("Le levier reste actionnable pendant le trajet"), ISFInteractable::Execute_CanInteract(Lever, nullptr));
	TestEqual(TEXT("Texte explicatif pendant le trajet"),
		ISFInteractable::Execute_GetInteractionText(Lever).ToString(), Lever->QueueCallText.ToString());
	return true;
}

// ---------------------------------------------------------------------------------------------------------------------
// Démarrage à la surface : le levier d'un étage appelle l'ascenseur, sans rien vendre.
// ---------------------------------------------------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSFElevatorStartAtSurfaceTest, "Spellforge.Elevator.StartsAtSurface", SFElevatorTests::Flags)

/**
 * Vérifie le démarrage à la surface puis le premier appel depuis l'étage 1.
 * @param Parameters  Paramètres du test (non utilisés).
 * @return true quand le scénario a été joué en entier.
 */
bool FSFElevatorStartAtSurfaceTest::RunTest(const FString& Parameters)
{
	SFElevatorTests::FFixture Fixture(false, true);
	TestEqual(TEXT("Attend à la surface"), Fixture.Elevator->GetCurrentFloor(), ASFElevatorStop::SurfaceFloor);
	TestTrue(TEXT("Le levier de l'étage 1 l'appelle"), Fixture.Elevator->UseLever(Fixture.Floor1) == ESFElevatorLeverAction::Call);
	TestTrue(TEXT("Il descend"), Fixture.Elevator->GetElevatorState() == ESFElevatorState::GoingDown);
	TestTrue(TEXT("Il arrive à l'étage 1"), Fixture.AdvanceUntil(ESFElevatorState::Receiving, 1));
	TestEqual(TEXT("Rien n'est vendu"), Fixture.Economy->GetMoney(), static_cast<int64>(0));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
