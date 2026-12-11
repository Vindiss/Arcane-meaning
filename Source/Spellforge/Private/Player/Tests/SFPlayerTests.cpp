// SpellForge - tests d'automatisation du joueur (sf-02).
// Lancer : Session Frontend > Automation > « Spellforge.Player ».

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/BoxComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Player/SFCharacter.h"
#include "Player/SFGrabComponent.h"
#include "Player/SFInteractionComponent.h"
#include "Player/SFPickaxe.h"
#include "Player/SFPlayerStatics.h"
#include "SFPlayerTestActors.h"

namespace SFPlayerTests
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;

	/** Monde de jeu temporaire avec scène physique, détruit à la sortie de portée. */
	struct FScopedWorld
	{
		/** Monde créé. */
		UWorld* World = nullptr;

		/** Crée le monde et prépare les acteurs. */
		FScopedWorld()
		{
			World = UWorld::CreateWorld(EWorldType::Game, /*bInformEngineOfWorld*/ false);
			GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
			World->InitializeActorsForPlay(FURL());
		}

		/** Détruit le monde. */
		~FScopedWorld()
		{
			GEngine->DestroyWorldContext(World);
			World->DestroyWorld(/*bInformEngineOfWorld*/ false);
		}

		/**
		 * Fait apparaître un acteur.
		 * @param Location  Position.
		 * @return Acteur créé.
		 */
		template <typename TActor>
		TActor* Spawn(const FVector& Location)
		{
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			return World->SpawnActor<TActor>(TActor::StaticClass(), Location, FRotator::ZeroRotator, Params);
		}
	};

	/**
	 * Construit un résultat de trace touchant un acteur.
	 * @param Actor      Acteur touché.
	 * @param Component  Composant touché, peut être nul.
	 * @return Résultat de trace.
	 */
	static FHitResult MakeHit(AActor* Actor, UPrimitiveComponent* Component = nullptr)
	{
		return FHitResult(Actor, Component, FVector::ZeroVector, FVector::UpVector);
	}
}

// ---------------------------------------------------------------------------------------------------------------------
// Valeurs par niveau et vitesse de lancer (amélioration, charge, masse).
// ---------------------------------------------------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSFPlayerStatsTest, "Spellforge.Player.Stats", SFPlayerTests::Flags)

bool FSFPlayerStatsTest::RunTest(const FString& Parameters)
{
	const TArray<float> Values = { 25.f, 50.f, 100.f };
	TestEqual(TEXT("Niveau 0"), SFPlayer::ValueForLevel(Values, 0, -1.f), 25.f);
	TestEqual(TEXT("Niveau 2"), SFPlayer::ValueForLevel(Values, 2, -1.f), 100.f);
	TestEqual(TEXT("Au-delà : dernière valeur"), SFPlayer::ValueForLevel(Values, 9, -1.f), 100.f);
	TestEqual(TEXT("Tableau vide : repli"), SFPlayer::ValueForLevel(TArray<float>(), 1, -1.f), -1.f);

	USFGrabComponent* Grab = NewObject<USFGrabComponent>();
	Grab->MinThrowSpeed = 500.f;
	Grab->MaxThrowSpeed = 1500.f;
	Grab->ThrowPowerByUpgradeLevel = { 1.f, 2.f };
	Grab->ReferenceMass = 1.f;
	Grab->MassInfluence = 0.5f;
	TestEqual(TEXT("Charge nulle"), Grab->ComputeThrowSpeed(0.f, 0, 1.f), 500.f);
	TestEqual(TEXT("Charge maximale"), Grab->ComputeThrowSpeed(1.f, 0, 1.f), 1500.f);
	TestEqual(TEXT("Charge bornée"), Grab->ComputeThrowSpeed(5.f, 0, 1.f), 1500.f);
	TestEqual(TEXT("Amélioration"), Grab->ComputeThrowSpeed(1.f, 1, 1.f), 3000.f);
	TestEqual(TEXT("Objet léger : pas de bonus"), Grab->ComputeThrowSpeed(1.f, 0, 0.5f), 1500.f);
	TestEqual(TEXT("Objet lourd (x4) : vitesse divisée par 2"), Grab->ComputeThrowSpeed(1.f, 0, 4.f), 750.f);
	return true;
}

// ---------------------------------------------------------------------------------------------------------------------
// Prise, lâcher bref, lancer chargé et refus, via ISFGrabbable.
// ---------------------------------------------------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSFPlayerGrabTest, "Spellforge.Player.Grab", SFPlayerTests::Flags)

bool FSFPlayerGrabTest::RunTest(const FString& Parameters)
{
	SFPlayerTests::FScopedWorld Scope;
	ASFCharacter* Character = Scope.Spawn<ASFCharacter>(FVector::ZeroVector);
	ASFTestGrabbable* Item = Scope.Spawn<ASFTestGrabbable>(FVector(200.f, 0.f, 60.f));
	if (!TestNotNull(TEXT("Personnage"), Character) || !TestNotNull(TEXT("Objet"), Item))
	{
		return false;
	}
	USFGrabComponent* Grab = Character->GetGrabComponent();

	Item->bAcceptsGrab = false;
	TestFalse(TEXT("CanBeGrabbed false : refus"), Grab->TryGrab(Item->Box));
	TestEqual(TEXT("Aucune notification"), Item->GrabCount, 0);
	Item->bAcceptsGrab = true;

	TestTrue(TEXT("Prise"), Grab->TryGrab(Item->Box));
	TestTrue(TEXT("Main occupée"), Grab->IsCarryingObject());
	TestEqual(TEXT("OnGrabbed appelé"), Item->GrabCount, 1);
	TestEqual(TEXT("Le joueur est ignoré"), Item->Box->GetCollisionResponseToChannel(ECC_Pawn), ECR_Ignore);

	// Appui bref : simple lâcher.
	Grab->StartThrowCharge();
	Grab->AdvanceThrowCharge(0.05f);
	Grab->FinishThrowCharge();
	TestFalse(TEXT("Main libre"), Grab->IsCarryingObject());
	TestEqual(TEXT("OnGrabReleased appelé"), Item->ReleaseCount, 1);
	TestTrue(TEXT("Lâcher : vitesse nulle"), Item->LastVelocity.IsZero());
	TestEqual(TEXT("Collision rétablie"), Item->Box->GetCollisionResponseToChannel(ECC_Pawn), ECR_Block);

	// Appui long : lancer à pleine charge.
	TestTrue(TEXT("Seconde prise"), Grab->TryGrab(Item->Box));
	Grab->StartThrowCharge();
	Grab->AdvanceThrowCharge(Grab->TapDuration + Grab->FullChargeDuration + 1.f);
	TestTrue(TEXT("En charge"), Grab->IsChargingThrow());
	TestEqual(TEXT("Charge maximale"), Grab->GetThrowChargeRatio(), 1.f);
	const float ExpectedSpeed = Grab->ComputeThrowSpeed(1.f, 0, Item->Box->GetMass());
	Grab->FinishThrowCharge();
	TestEqual(TEXT("Vitesse du lancer"), static_cast<float>(Item->LastVelocity.Size()), ExpectedSpeed, 1.f);

	// Annulation : l'objet reste en main.
	TestTrue(TEXT("Troisième prise"), Grab->TryGrab(Item->Box));
	Grab->StartThrowCharge();
	Grab->AdvanceThrowCharge(1.f);
	Grab->CancelThrowCharge();
	TestTrue(TEXT("Annulation : toujours tenu"), Grab->IsCarryingObject());

	// Objet détruit en main (vendu, consommé) : la main se libère au tick suivant.
	const int32 ReleasesBeforeDestroy = Item->ReleaseCount;
	Item->Destroy();
	Grab->TickComponent(0.016f, LEVELTICK_All, nullptr);
	TestFalse(TEXT("Objet détruit : main libre"), Grab->IsCarryingObject());
	TestEqual(TEXT("Objet détruit : pas de notification à l'objet"), Item->ReleaseCount, ReleasesBeforeDestroy);
	return true;
}

// ---------------------------------------------------------------------------------------------------------------------
// ISFInteractable : appel seulement si CanInteract, avec le pion en auteur.
// ---------------------------------------------------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSFPlayerInteractionTest, "Spellforge.Player.Interaction", SFPlayerTests::Flags)

bool FSFPlayerInteractionTest::RunTest(const FString& Parameters)
{
	SFPlayerTests::FScopedWorld Scope;
	ASFCharacter* Character = Scope.Spawn<ASFCharacter>(FVector::ZeroVector);
	ASFTestInteractable* Lever = Scope.Spawn<ASFTestInteractable>(FVector(200.f, 0.f, 0.f));
	if (!TestNotNull(TEXT("Personnage"), Character) || !TestNotNull(TEXT("Levier"), Lever))
	{
		return false;
	}
	USFInteractionComponent* Interaction = Character->GetInteractionComponent();

	Lever->bAccepts = false;
	TestFalse(TEXT("Refus"), Interaction->InteractWithHit(SFPlayerTests::MakeHit(Lever)));
	TestEqual(TEXT("Interact non appelée"), Lever->InteractCount, 0);

	Lever->bAccepts = true;
	TestTrue(TEXT("Interaction"), Interaction->InteractWithHit(SFPlayerTests::MakeHit(Lever)));
	TestEqual(TEXT("Interact appelée une fois"), Lever->InteractCount, 1);
	TestTrue(TEXT("Auteur = personnage"), Lever->LastInteractingActor.Get() == Character);
	TestFalse(TEXT("Rien touché"), Interaction->InteractWithHit(FHitResult()));
	return true;
}

// ---------------------------------------------------------------------------------------------------------------------
// Pioche : objet saisissable tenu comme un outil, un seul objet à la fois, minage, lâcher et reprise.
// ---------------------------------------------------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSFPlayerPickaxeTest, "Spellforge.Player.Pickaxe", SFPlayerTests::Flags)

bool FSFPlayerPickaxeTest::RunTest(const FString& Parameters)
{
	SFPlayerTests::FScopedWorld Scope;
	ASFCharacter* Character = Scope.Spawn<ASFCharacter>(FVector::ZeroVector);
	ASFPickaxe* Pickaxe = Scope.Spawn<ASFPickaxe>(FVector(200.f, 0.f, 0.f));
	ASFPickaxe* Second = Scope.Spawn<ASFPickaxe>(FVector(200.f, 200.f, 0.f));
	ASFTestMineable* Deposit = Scope.Spawn<ASFTestMineable>(FVector(200.f, -200.f, 0.f));
	ASFTestGrabbable* Item = Scope.Spawn<ASFTestGrabbable>(FVector(200.f, 400.f, 60.f));
	if (!TestNotNull(TEXT("Personnage"), Character) || !TestNotNull(TEXT("Pioche"), Pickaxe))
	{
		return false;
	}
	USFGrabComponent* Grab = Character->GetGrabComponent();
	UPrimitiveComponent* PickaxeMesh = Cast<UPrimitiveComponent>(Pickaxe->GetRootComponent());

	TestFalse(TEXT("Au départ : mains vides"), Grab->IsCarryingObject());
	TestNull(TEXT("Au départ : pas de pioche"), Character->GetPickaxe());
	TestFalse(TEXT("Pas de coup sans porteur"), Pickaxe->Swing());

	TestTrue(TEXT("Ramassage par la prise d'objet"), Grab->TryGrab(PickaxeMesh));
	TestTrue(TEXT("Pioche en main"), Character->GetPickaxe() == Pickaxe);
	TestTrue(TEXT("Tenue comme un outil"), Grab->IsCarryingTool());
	TestNotNull(TEXT("Attachée au personnage"), Pickaxe->GetRootComponent()->GetAttachParent());
	TestFalse(TEXT("Jamais masquée"), Pickaxe->IsHidden());
	TestFalse(TEXT("Un seul objet : pas de second ramassage"), Grab->TryGrab(Item->Box));
	TestFalse(TEXT("Un seul objet : pas de seconde pioche"), Grab->TryGrab(Cast<UPrimitiveComponent>(Second->GetRootComponent())));
	TestEqual(TEXT("L'autre objet n'est pas prévenu"), Item->GrabCount, 0);

	TestTrue(TEXT("Coup sur le gisement"), Pickaxe->ApplyHit(SFPlayerTests::MakeHit(Deposit)));
	TestEqual(TEXT("Un coup reçu"), Deposit->HitCount, 1);
	TestEqual(TEXT("Dégâts de base"), Deposit->LastDamage, 25.f);
	TestEqual(TEXT("Brillance de base"), Deposit->LastShinyChance, 0.05f);
	TestTrue(TEXT("Source = personnage"), Deposit->LastSource.Get() == Character);

	TestTrue(TEXT("Premier coup"), Pickaxe->Swing());
	TestFalse(TEXT("Délai entre deux coups"), Pickaxe->Swing());

	// Appui long sur A : aucune charge avec un outil, la pioche est seulement lâchée.
	Character->StartReleaseInput();
	Grab->AdvanceThrowCharge(2.f);
	TestFalse(TEXT("Pas de lancer de la pioche"), Grab->IsChargingThrow());
	Character->StopReleaseInput();
	TestNull(TEXT("A : pioche lâchée"), Character->GetPickaxe());
	TestFalse(TEXT("Pioche libre"), Pickaxe->IsEquipped());
	TestNull(TEXT("Détachée"), Pickaxe->GetRootComponent()->GetAttachParent());
	TestTrue(TEXT("Collision rétablie"), PickaxeMesh->GetCollisionEnabled() == ECollisionEnabled::QueryAndPhysics);

	TestTrue(TEXT("Main libre : on prend l'autre objet"), Grab->TryGrab(Item->Box));
	TestFalse(TEXT("Objet en main : pas de pioche"), Grab->TryGrab(PickaxeMesh));
	Grab->DropObject();
	TestTrue(TEXT("La pioche se reprend"), Grab->TryGrab(PickaxeMesh));
	TestTrue(TEXT("De nouveau en main"), Character->GetPickaxe() == Pickaxe);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
