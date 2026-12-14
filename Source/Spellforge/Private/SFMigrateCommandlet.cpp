#include "SFMigrateCommandlet.h"

/** Autorise le chargement des mondes et l'affichage des messages. */
USFMigrateCommandlet::USFMigrateCommandlet()
{
	IsClient = false;
	IsServer = false;
	IsEditor = true;
	LogToConsole = true;
}

#if WITH_EDITOR

#include "SFBasicQuarry.h"
#include "SFBuildBase.h"
#include "SFCharacter.h"
#include "SFCoalMineral.h"
#include "SFDepositDebris.h"
#include "SFDepositV2.h"
#include "SFElevator.h"
#include "SFFloor.h"
#include "SFGameInstance.h"
#include "SFGameMode.h"
#include "SFGisementBase.h"
#include "SFHudWidget.h"
#include "SFIngotBase.h"
#include "SFIronIngot.h"
#include "SFIronMineral.h"
#include "SFItemBase.h"
#include "SFMagicCooler.h"
#include "SFMagicFan.h"
#include "SFMagicFire.h"
#include "SFMagicShop.h"
#include "SFMineralBase.h"
#include "SFNewGameMenuWidget.h"
#include "SFPauseMenuWidget.h"
#include "SFPickaxe.h"
#include "SFPlayerCameraManager.h"
#include "SFPlayerController.h"
#include "SFPortal.h"
#include "SFRuneDoor.h"
#include "SFShopArtefactWidget.h"
#include "SFShopListWidgets.h"
#include "SFShopUpgradeWidget.h"
#include "SFShopWidget.h"
#include "SFSmeltingDamage.h"
#include "SFSpatialBag.h"
#include "SFToolBase.h"
#include "SFTorch.h"
#include "SFVoidTrashCan.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "Components/StaticMeshComponent.h"
#include "Curves/CurveFloat.h"
#include "EdGraph/EdGraph.h"
#include "EdGraphSchema_K2.h"
#include "Engine/Blueprint.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "Engine/InheritableComponentHandler.h"
#include "Engine/LevelScriptBlueprint.h"
#include "Engine/SCS_Node.h"
#include "Engine/SimpleConstructionScript.h"
#include "Engine/TimelineTemplate.h"
#include "Engine/World.h"
#include "K2Node_FunctionEntry.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/PackageName.h"
#include "Modules/ModuleManager.h"
#include "UObject/SavePackage.h"
#include "WidgetBlueprint.h"
#include "Blueprint/WidgetBlueprintGeneratedClass.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Widget.h"

DEFINE_LOG_CATEGORY_STATIC(LogSFMigrate, Log, All);

namespace SFMigrate
{
	/** Blueprint à migrer et classe C++ à lui donner comme parent (nullptr : on garde son parent). */
	struct FEntry
	{
		const TCHAR* Path;
		UClass* NativeClass;
	};

	/** Un composant tel qu'il doit exister après migration. */
	struct FNodeSpec
	{
		FName Name;
		FName Parent;
		FName Socket;
		UClass* Class = nullptr;
		UActorComponent* Template = nullptr;
		bool bInherited = false;
	};

	/** Tout ce qu'on mémorise d'un Blueprint avant de le modifier. */
	struct FRecord
	{
		UBlueprint* Blueprint = nullptr;
		UClass* NativeClass = nullptr;
		int32 Depth = 0;
		bool bFlatten = false;
		TMap<FName, FString> Values;
		TArray<TMap<FName, FString>> Artefacts;
		TArray<TMap<FName, FString>> Upgrades;
		TArray<FNodeSpec> Nodes;
		TMap<FName, FString> ComponentSnapshot;
		TMap<FName, FRuntimeFloatCurve> Curves;
		TMap<FName, float> Floats;
		/** Réglages des widgets posés dans ce Widget Blueprint. */
		TMap<FName, TMap<FName, FString>> WidgetValues;
		UStaticMesh* ChainMesh = nullptr;
		TArray<UMaterialInterface*> ChainMaterials;
		FName ChainProfile;
	};

	/** Composant d'un acteur placé dans un niveau. */
	struct FPlacedComponent
	{
		FTransform Relative;
		UStaticMesh* Mesh = nullptr;
	};

	/** Acteur placé dans un niveau : réglages propres à cet exemplaire. */
	struct FPlacedActor
	{
		FTransform Transform;
		TMap<FName, FString> Values;
		TMap<FName, FPlacedComponent> Components;
	};

	/** Liste des Blueprints concernés. */
	static TArray<FEntry> BuildEntries()
	{
#define SF_ITEMS TEXT("/Game/20_Systems/Items/")
		return {
			{ SF_ITEMS TEXT("BP_ItemBase"), ASFItemBase::StaticClass() },
			{ SF_ITEMS TEXT("BP_Floor"), ASFFloor::StaticClass() },
			{ SF_ITEMS TEXT("Build_Items/BP_BuildBase"), ASFBuildBase::StaticClass() },
			{ SF_ITEMS TEXT("Build_Items/Build_Children/BP_BasicQuarry"), ASFBasicQuarry::StaticClass() },
			{ SF_ITEMS TEXT("Build_Items/Build_Children/BP_MagicCooler"), ASFMagicCooler::StaticClass() },
			{ SF_ITEMS TEXT("Build_Items/Build_Children/BP_MagicFan"), ASFMagicFan::StaticClass() },
			{ SF_ITEMS TEXT("Build_Items/Build_Children/BP_MagicFire"), ASFMagicFire::StaticClass() },
			{ SF_ITEMS TEXT("Build_Items/Build_Children/BP_BuildBase_MagicFire"), ASFMagicFire::StaticClass() },
			{ SF_ITEMS TEXT("Build_Items/Build_Children/BP_Portal"), ASFPortal::StaticClass() },
			{ SF_ITEMS TEXT("Build_Items/Build_Children/BP_Torch"), ASFTorch::StaticClass() },
			{ SF_ITEMS TEXT("Build_Items/Build_Children/BP_VoidTrashCan"), ASFVoidTrashCan::StaticClass() },
			{ SF_ITEMS TEXT("Build_Items/Build_Children/Build_related/BP_SmeltingDamage"), USFSmeltingDamage::StaticClass() },
			{ SF_ITEMS TEXT("Tools_Items/BP_ToolBase"), ASFToolBase::StaticClass() },
			{ SF_ITEMS TEXT("Tools_Items/Children/BP_BasicPickaxe"), ASFPickaxe::StaticClass() },
			{ SF_ITEMS TEXT("Tools_Items/Children/BP_SpatialBag"), ASFSpatialBag::StaticClass() },
			{ SF_ITEMS TEXT("Mineral_Items/BP_Mineral_Base"), ASFMineralBase::StaticClass() },
			{ SF_ITEMS TEXT("Mineral_Items/Mineral_Children/BP_Mineral_Coal"), ASFCoalMineral::StaticClass() },
			{ SF_ITEMS TEXT("Mineral_Items/Mineral_Children/BP_Mineral_Iron"), ASFIronMineral::StaticClass() },
			{ SF_ITEMS TEXT("Mineral_Items/BP_IngotBase"), ASFIngotBase::StaticClass() },
			{ SF_ITEMS TEXT("Mineral_Items/Ingot_Children/BP_Iron_Ingot"), ASFIronIngot::StaticClass() },
			{ SF_ITEMS TEXT("Mineral_Items/OLD_BP/BP_GisementBase"), ASFGisementBase::StaticClass() },
			{ SF_ITEMS TEXT("Mineral_Items/OLD_BP/BP_Gisement_Coal"), nullptr },
			{ SF_ITEMS TEXT("Mineral_Items/OLD_BP/BP_Gisement_Iron"), nullptr },
			{ SF_ITEMS TEXT("Mineral_Items/Gisement/BP_Deposit_V2"), ASFDepositV2::StaticClass() },
			{ SF_ITEMS TEXT("Mineral_Items/Gisement/BP_DepositDebris"), ASFDepositDebris::StaticClass() },
			{ TEXT("/Game/20_Systems/Elavetor/BP_Ascenseur"), ASFElevator::StaticClass() },
			{ TEXT("/Game/20_Systems/Porte/BP_PorteRunes"), ASFRuneDoor::StaticClass() },
			{ TEXT("/Game/20_Systems/Parcho/BP_MagicShop"), ASFMagicShop::StaticClass() },
			{ TEXT("/Game/00_core/BP_GameInstance"), USFGameInstance::StaticClass() },
			{ TEXT("/Game/FirstPerson/Blueprints/BP_FirstPersonGameMode"), ASFGameMode::StaticClass() },
			{ TEXT("/Game/FirstPerson/Blueprints/BP_FirstPersonPlayerController"), ASFPlayerController::StaticClass() },
			{ TEXT("/Game/FirstPerson/Blueprints/BP_FirstPersonCameraManager"), ASFPlayerCameraManager::StaticClass() },
			{ TEXT("/Game/FirstPerson/Blueprints/BP_FirstPersonCharacter"), ASFCharacter::StaticClass() },
			{ TEXT("/Game/20_Systems/Menu/WBP_HUDPlayer"), USFHudWidget::StaticClass() },
			{ TEXT("/Game/20_Systems/Menu/WBP_MenuPause"), USFPauseMenuWidget::StaticClass() },
			{ TEXT("/Game/20_Systems/Menu/Shop/WBP_Shop"), USFShopWidget::StaticClass() },
			{ TEXT("/Game/20_Systems/Menu/Shop/Amelioration/WBP_Amelioration"), USFShopUpgradeWidget::StaticClass() },
			{ TEXT("/Game/20_Systems/Menu/Shop/Amelioration/WBP_ListeAmelioration"), USFShopUpgradeListWidget::StaticClass() },
			{ TEXT("/Game/20_Systems/Menu/Shop/Artefacte/WBP_Artefacte"), USFShopArtefactWidget::StaticClass() },
			{ TEXT("/Game/20_Systems/Menu/Shop/Artefacte/WBP_ListeArtefacte"), USFShopArtefactListWidget::StaticClass() },
			{ TEXT("/Game/UI/WBP_NewGameMenu"), USFNewGameMenuWidget::StaticClass() },
		};
#undef SF_ITEMS
	}

	/** Réglages à recopier : nom de la variable Blueprint -> nom de la propriété C++. */
	static TMap<FName, FName> BuildNameMap()
	{
		TMap<FName, FName> Map;
		const TCHAR* Same[] = {
			TEXT("Money"), TEXT("AllMoneyInGame"), TEXT("TimerComboMax"), TEXT("HeightElevation"), TEXT("ChainLocation"),
			TEXT("ItemMesh"), TEXT("ObjectState"), TEXT("TargetDrillSpeed"), TEXT("Acceleration"), TEXT("Power"),
			TEXT("CoolingPower"), TEXT("WindForceFalloff"), TEXT("SmeltPower"), TEXT("Cooldown"), TEXT("Cooldown2"),
			TEXT("StartRotation"), TEXT("EndRotation"), TEXT("InventorySize"), TEXT("Value"), TEXT("HP"), TEXT("Weight"),
			TEXT("Friction"), TEXT("MeltingValue"), TEXT("MeltingPoint"), TEXT("MeltedIngot"), TEXT("bShiny"),
			TEXT("OreType"), TEXT("bFriable"), TEXT("Purity"), TEXT("CurrentHeat"), TEXT("FinalVal"), TEXT("TotalHP"),
			TEXT("GeodeEveryHP"), TEXT("RespawnDelay"), TEXT("OuterLayerMinPercent"), TEXT("IntermediateLayerMinPercent"),
			TEXT("PurityOuter"), TEXT("PurityIntermediate"), TEXT("PurityCore"), TEXT("PurityJitter"),
			TEXT("PickaxeShinyChance"), TEXT("DrillShinyChance"), TEXT("DebrisCount"), TEXT("MeshOuter"),
			TEXT("MeshIntermediate"), TEXT("MeshCore"), TEXT("DebrisMeshes"), TEXT("EjectSpeed"), TEXT("MineralClass"),
			TEXT("CurrentMineral"), TEXT("DamagePerMineral"), TEXT("RotateSpeed"), TEXT("SprintSpeed"), TEXT("WalkSpeed"),
			TEXT("JumpForce"), TEXT("MaxThrowForce"), TEXT("MinThrowForce"), TEXT("MaxHoldReleasedTime"),
			TEXT("RotateYawSpeed"), TEXT("RotatePitchSpeed"), TEXT("RotateWheelStep"), TEXT("RotateSensMul"),
			TEXT("ThrowTapTime"), TEXT("StepStride"), TEXT("HoldDistance"), TEXT("GameplayTags"),
			TEXT("TouchControlsWidgetClass"), TEXT("NewGameLevel"), TEXT("ScrollActor"), TEXT("SheetY"), TEXT("SheetZ"),
			TEXT("LayoutScale"), TEXT("StartScale"), TEXT("LightGap"), TEXT("FlightStart"), TEXT("FlightStagger"),
			TEXT("FlightDuration"), TEXT("ImpactTime"), TEXT("CrackStart"), TEXT("CrackDuration"), TEXT("DissolveStart"),
			TEXT("DissolveDuration"), TEXT("EndTime"), TEXT("WanderAmplitude"), TEXT("ScrollOpenDelay")
		};
		for (const TCHAR* Name : Same)
		{
			Map.Add(FName(Name), FName(Name));
		}
		const TPair<const TCHAR*, const TCHAR*> Renamed[] = {
			{ TEXT("TimerComboCoeffDiminition"), TEXT("TimerComboCoeffDiminution") }, { TEXT("Name"), TEXT("ItemName") },
			{ TEXT("Description"), TEXT("ItemDescription") }, { TEXT("Equippable?"), TEXT("bEquippable") },
			{ TEXT("LocationOffSet"), TEXT("LocationOffset") }, { TEXT("RotationOffSet"), TEXT("RotationOffset") },
			{ TEXT("IsActive?"), TEXT("bIsActive") }, { TEXT("pushStrenghFan"), TEXT("PushStrength") },
			{ TEXT("Meltable"), TEXT("bMeltable") }, { TEXT("Survival Time"), TEXT("SurvivalTime") },
			{ TEXT("Is breakable"), TEXT("bBreakable") }, { TEXT("Max HP"), TEXT("MaxHP") },
			{ TEXT("Refresh Time"), TEXT("RefreshTime") },
			{ TEXT("Touch Controls Widget Class"), TEXT("TouchControlsWidgetClass") },
			{ TEXT("Force Touch Controls"), TEXT("bForceTouchControls") }
		};
		for (const TPair<const TCHAR*, const TCHAR*>& Pair : Renamed)
		{
			Map.Add(FName(Pair.Key), FName(Pair.Value));
		}
		return Map;
	}

	/** Sons, matériaux, effets et classes qui étaient écrits dans les graphes. */
	static void AssignAssets(UObject* Target, int32& Errors)
	{
		struct FAsset
		{
			UClass* Owner;
			const TCHAR* Property;
			const TCHAR* Path;
		};
#define SF_RBX TEXT("/Game/Asset/Audio/Roblox/")
#define SF_INPUT TEXT("/Game/00_core/Input/Actions/")
#define SF_SHOP TEXT("/Game/20_Systems/Menu/Shop/")
		const FAsset Assets[] = {
			{ ASFElevator::StaticClass(), TEXT("SuccessSound"), TEXT("/Game/Asset/Sound/Minerai/success.success") },
			{ ASFElevator::StaticClass(), TEXT("FailureSound"), TEXT("/Game/Asset/Sound/Minerai/failure.failure") },
			{ ASFElevator::StaticClass(), TEXT("MoveSound"), TEXT("/Game/Asset/Sound/Ascenseur/move_asc.move_asc") },
			{ ASFElevator::StaticClass(), TEXT("MoneySound"), TEXT("/Game/Asset/Sound/Ascenseur/money.money") },
			{ ASFBuildBase::StaticClass(), TEXT("FreezeSound"), TEXT("/Game/Asset/Sound/Outils/object_freeze.object_freeze") },
			{ ASFBasicQuarry::StaticClass(), TEXT("MachineAttenuation"), SF_RBX TEXT("ATT_Rbx_Machine.ATT_Rbx_Machine") },
			{ ASFBasicQuarry::StaticClass(), TEXT("RockChips"), TEXT("/Game/Asset/3D_Mesh/MiningDebris/FX/NS_RockChips.NS_RockChips") },
			{ ASFBasicQuarry::StaticClass(), TEXT("RockDust"), TEXT("/Game/Asset/3D_Mesh/MiningDebris/FX/NS_RockDust.NS_RockDust") },
			{ ASFBasicQuarry::StaticClass(), TEXT("PistonSound"), SF_RBX TEXT("SFX_Rbx_DrillPiston.SFX_Rbx_DrillPiston") },
			{ ASFBasicQuarry::StaticClass(), TEXT("PopSound"), SF_RBX TEXT("SFX_Rbx_Pop.SFX_Rbx_Pop") },
			{ ASFBasicQuarry::StaticClass(), TEXT("PowerOnSound"), SF_RBX TEXT("SFX_Rbx_PowerOn.SFX_Rbx_PowerOn") },
			{ ASFBasicQuarry::StaticClass(), TEXT("PowerOffSound"), SF_RBX TEXT("SFX_Rbx_PowerOff.SFX_Rbx_PowerOff") },
			{ ASFBasicQuarry::StaticClass(), TEXT("RockHitSound"), SF_RBX TEXT("SFX_Rbx_RockHit.SFX_Rbx_RockHit") },
			{ ASFMagicFan::StaticClass(), TEXT("LoopSound"), SF_RBX TEXT("SFX_Rbx_FanLoop.SFX_Rbx_FanLoop") },
			{ ASFMagicFan::StaticClass(), TEXT("PowerOnSound"), SF_RBX TEXT("SFX_Rbx_PowerOn.SFX_Rbx_PowerOn") },
			{ ASFMagicFan::StaticClass(), TEXT("PowerOffSound"), SF_RBX TEXT("SFX_Rbx_PowerOff.SFX_Rbx_PowerOff") },
			{ ASFMagicFan::StaticClass(), TEXT("MachineAttenuation"), SF_RBX TEXT("ATT_Rbx_Machine.ATT_Rbx_Machine") },
			{ ASFMagicCooler::StaticClass(), TEXT("SplashFX"), TEXT("/Game/Asset/3D_Mesh/MagicCooler/FX/NS_MagicCooler_Splash.NS_MagicCooler_Splash") },
			{ ASFMagicCooler::StaticClass(), TEXT("SteamFX"), TEXT("/Game/Asset/3D_Mesh/MagicCooler/FX/NS_MagicCooler_Steam.NS_MagicCooler_Steam") },
			{ ASFIngotBase::StaticClass(), TEXT("HeatMaterial"), TEXT("/Game/Asset/3D_Mesh/IronIngot/Materials/M_IngotHeat.M_IngotHeat") },
			{ ASFDepositV2::StaticClass(), TEXT("DebrisClass"), TEXT("/Game/20_Systems/Items/Mineral_Items/Gisement/BP_DepositDebris.BP_DepositDebris_C") },
			{ ASFDepositV2::StaticClass(), TEXT("PopSound"), SF_RBX TEXT("SFX_Rbx_Pop.SFX_Rbx_Pop") },
			{ ASFDepositV2::StaticClass(), TEXT("PopAttenuation"), SF_RBX TEXT("ATT_Rbx_Machine.ATT_Rbx_Machine") },
			{ ASFPickaxe::StaticClass(), TEXT("ImpactSound"), TEXT("/Game/Asset/Sound/Outils/Pick/pickaxe-blow.pickaxe-blow") },
			{ ASFPickaxe::StaticClass(), TEXT("RockChips"), TEXT("/Game/Asset/3D_Mesh/MiningDebris/FX/NS_RockChips.NS_RockChips") },
			{ ASFPickaxe::StaticClass(), TEXT("RockDust"), TEXT("/Game/Asset/3D_Mesh/MiningDebris/FX/NS_RockDust.NS_RockDust") },
			{ USFShopEntryWidget::StaticClass(), TEXT("SuccessSound"), TEXT("/Game/Asset/Sound/Shop/positif.positif") },
			{ USFShopEntryWidget::StaticClass(), TEXT("FailSound"), TEXT("/Game/Asset/Sound/Shop/negatif.negatif") },
			{ USFShopWidget::StaticClass(), TEXT("ArtefactListClass"), SF_SHOP TEXT("Artefacte/WBP_ListeArtefacte.WBP_ListeArtefacte_C") },
			{ USFShopWidget::StaticClass(), TEXT("UpgradeListClass"), SF_SHOP TEXT("Amelioration/WBP_ListeAmelioration.WBP_ListeAmelioration_C") },
			{ USFShopArtefactListWidget::StaticClass(), TEXT("EntryClass"), SF_SHOP TEXT("Artefacte/WBP_Artefacte.WBP_Artefacte_C") },
			{ USFShopUpgradeListWidget::StaticClass(), TEXT("EntryClass"), SF_SHOP TEXT("Amelioration/WBP_Amelioration.WBP_Amelioration_C") },
			{ ASFMagicShop::StaticClass(), TEXT("ScrollAnimation"), TEXT("/Game/Asset/3D_Mesh/MagicScroll/SK_MagicScroll_Anim.SK_MagicScroll_Anim") },
			{ ASFRuneDoor::StaticClass(), TEXT("ImpactSound"), TEXT("/Game/Asset/Audio/SFX_CrystalBreak.SFX_CrystalBreak") },
			{ ASFRuneDoor::StaticClass(), TEXT("DissolveFX"), TEXT("/Game/Asset/3D_Mesh/MagicDoor/FX/NS_DoorDissolve.NS_DoorDissolve") },
			{ ASFPlayerController::StaticClass(), TEXT("DefaultMappingContext"), TEXT("/Game/00_core/Input/IMC_Default.IMC_Default") },
			{ ASFPlayerController::StaticClass(), TEXT("MouseLookMappingContext"), TEXT("/Game/00_core/Input/IMC_MouseLook.IMC_MouseLook") },
			{ ASFCharacter::StaticClass(), TEXT("LookAction"), SF_INPUT TEXT("IA_Look.IA_Look") },
			{ ASFCharacter::StaticClass(), TEXT("MouseLookAction"), SF_INPUT TEXT("IA_MouseLook.IA_MouseLook") },
			{ ASFCharacter::StaticClass(), TEXT("MoveAction"), SF_INPUT TEXT("IA_Move.IA_Move") },
			{ ASFCharacter::StaticClass(), TEXT("JumpAction"), SF_INPUT TEXT("IA_Jump.IA_Jump") },
			{ ASFCharacter::StaticClass(), TEXT("LeftClickAction"), SF_INPUT TEXT("IA_LMB.IA_LMB") },
			{ ASFCharacter::StaticClass(), TEXT("RightClickAction"), SF_INPUT TEXT("IA_RMB.IA_RMB") },
			{ ASFCharacter::StaticClass(), TEXT("EquipAction"), SF_INPUT TEXT("IA_EquipItem.IA_EquipItem") },
			{ ASFCharacter::StaticClass(), TEXT("SprintAction"), SF_INPUT TEXT("IA_Sprint.IA_Sprint") },
			{ ASFCharacter::StaticClass(), TEXT("ActivateBuildAction"), SF_INPUT TEXT("IA_ActivateBuild.IA_ActivateBuild") },
			{ ASFCharacter::StaticClass(), TEXT("PrecisionBuildAction"), SF_INPUT TEXT("IA_PrecisionBuild.IA_PrecisionBuild") },
			{ ASFCharacter::StaticClass(), TEXT("ReleaseAction"), SF_INPUT TEXT("IA_Release.IA_Release") },
			{ ASFCharacter::StaticClass(), TEXT("RotateModeAction"), SF_INPUT TEXT("IA_RotateMode.IA_RotateMode") },
			{ ASFCharacter::StaticClass(), TEXT("HUDWidgetClass"), TEXT("/Game/20_Systems/Menu/WBP_HUDPlayer.WBP_HUDPlayer_C") },
			{ ASFCharacter::StaticClass(), TEXT("PauseMenuWidgetClass"), TEXT("/Game/20_Systems/Menu/WBP_MenuPause.WBP_MenuPause_C") },
			{ ASFCharacter::StaticClass(), TEXT("ShopWidgetClass"), TEXT("/Game/20_Systems/Menu/Shop/WBP_Shop.WBP_Shop_C") },
			{ ASFCharacter::StaticClass(), TEXT("ThrowChargeShake"), TEXT("/Game/FirstPerson/Blueprints/BPCS_ThrowCharge.BPCS_ThrowCharge_C") },
			{ ASFCharacter::StaticClass(), TEXT("PickupSound"), SF_RBX TEXT("SFX_Rbx_Pickup.SFX_Rbx_Pickup") },
			{ ASFCharacter::StaticClass(), TEXT("EquipSound"), SF_RBX TEXT("SFX_Rbx_Equip.SFX_Rbx_Equip") },
			{ ASFCharacter::StaticClass(), TEXT("ChargeTickSound"), SF_RBX TEXT("SFX_Rbx_ChargeTick.SFX_Rbx_ChargeTick") },
			{ ASFCharacter::StaticClass(), TEXT("ThrowSound"), SF_RBX TEXT("SFX_Rbx_Throw.SFX_Rbx_Throw") },
			{ ASFCharacter::StaticClass(), TEXT("StepSound"), SF_RBX TEXT("SFX_Rbx_Step.SFX_Rbx_Step") },
			{ ASFCharacter::StaticClass(), TEXT("PrecisionValidMaterial"), TEXT("/Game/20_Systems/Items/Build_Items/Precision/M_PrecisionValid.M_PrecisionValid") },
			{ ASFCharacter::StaticClass(), TEXT("PrecisionBlockedMaterial"), TEXT("/Game/20_Systems/Items/Build_Items/Precision/M_PrecisionBlocked.M_PrecisionBlocked") },
		};
#undef SF_RBX
#undef SF_INPUT
#undef SF_SHOP
		for (const FAsset& Asset : Assets)
		{
			if (!Target->IsA(Asset.Owner))
			{
				continue;
			}
			FObjectPropertyBase* Property = CastField<FObjectPropertyBase>(Target->GetClass()->FindPropertyByName(Asset.Property));
			UObject* Value = StaticLoadObject(UObject::StaticClass(), nullptr, Asset.Path);
			if (!Property || !Value)
			{
				UE_LOG(LogSFMigrate, Error, TEXT("Asset non affecté : %s.%s <- %s"), *Target->GetClass()->GetName(),
					Asset.Property, Asset.Path);
				++Errors;
				continue;
			}
			Property->SetObjectPropertyValue_InContainer(Target, Value);
		}
	}

	/** Vrai si la propriété a été déclarée dans un Blueprint. */
	static bool IsBlueprintProperty(const FProperty* Property)
	{
		return Cast<UBlueprintGeneratedClass>(Property->GetOwnerClass()) != nullptr;
	}

	/** Valeur d'une propriété sous forme de texte. */
	static FString ExportValue(const FProperty* Property, const void* Container, UObject* Owner)
	{
		FString Text;
		Property->ExportTextItem_Direct(Text, Property->ContainerPtrToValuePtr<void>(Container), nullptr, Owner, PPF_None);
		return Text;
	}

	/** Écrit un texte dans une propriété désignée par son nom. */
	static void ImportValue(UObject* Target, FName PropertyName, const FString& Text, int32& Errors)
	{
		FProperty* Property = Target->GetClass()->FindPropertyByName(PropertyName);
		if (!Property)
		{
			return;
		}
		if (Text.IsEmpty())
		{
			return;
		}
		if (!Property->ImportText_Direct(*Text, Property->ContainerPtrToValuePtr<void>(Target), Target, PPF_None))
		{
			UE_LOG(LogSFMigrate, Error, TEXT("Réglage non recopié : %s.%s = %s"), *Target->GetName(),
				*PropertyName.ToString(), *Text);
			++Errors;
		}
	}

	/** Lit un tableau d'articles de boutique fait avec l'ancienne structure Blueprint. */
	static TArray<TMap<FName, FString>> CaptureItems(UObject* Object, const TCHAR* PropertyName)
	{
		TArray<TMap<FName, FString>> Result;
		const FArrayProperty* Array = CastField<FArrayProperty>(Object->GetClass()->FindPropertyByName(PropertyName));
		const FStructProperty* Inner = Array ? CastField<FStructProperty>(Array->Inner) : nullptr;
		if (!Inner)
		{
			return Result;
		}
		FScriptArrayHelper Helper(Array, Array->ContainerPtrToValuePtr<void>(Object));
		for (int32 Index = 0; Index < Helper.Num(); ++Index)
		{
			TMap<FName, FString> Item;
			for (TFieldIterator<FProperty> It(Inner->Struct); It; ++It)
			{
				// Les champs d'une structure Blueprint s'appellent « Nom_2_GUID » : on garde « Nom ».
				FString Name = It->GetName();
				int32 Underscore = INDEX_NONE;
				if (Name.FindChar(TEXT('_'), Underscore))
				{
					Name.LeftInline(Underscore);
				}
				Item.Add(FName(*Name), ExportValue(*It, Helper.GetRawPtr(Index), Object));
			}
			Result.Add(MoveTemp(Item));
		}
		return Result;
	}

	/** Remplit un tableau d'articles C++ à partir de la copie mémorisée. */
	static void ApplyItems(UObject* Owner, TArray<FSFShopItem>& Target, const TArray<TMap<FName, FString>>& Source, int32& Errors)
	{
		Target.Reset();
		for (const TMap<FName, FString>& Fields : Source)
		{
			FSFShopItem& Item = Target.AddDefaulted_GetRef();
			for (const TPair<FName, FString>& Field : Fields)
			{
				FProperty* Property = FSFShopItem::StaticStruct()->FindPropertyByName(Field.Key);
				if (!Property)
				{
					UE_LOG(LogSFMigrate, Error, TEXT("Champ de boutique inconnu : %s"), *Field.Key.ToString());
					++Errors;
				}
				else if (!Field.Value.IsEmpty() && !Property->ImportText_Direct(*Field.Value,
					Property->ContainerPtrToValuePtr<void>(&Item), Owner, PPF_None))
				{
					UE_LOG(LogSFMigrate, Error, TEXT("Champ de boutique non recopié : %s = %s"), *Field.Key.ToString(),
						*Field.Value);
					++Errors;
				}
			}
		}
	}

	/** Profondeur d'héritage Blueprint (0 : parent C++). */
	static int32 BlueprintDepth(const UBlueprint* Blueprint)
	{
		int32 Depth = 0;
		for (const UClass* Class = Blueprint->ParentClass; Cast<UBlueprintGeneratedClass>(Class); Class = Class->GetSuperClass())
		{
			++Depth;
		}
		return Depth;
	}

	/** Liste complète des composants d'un Blueprint, hérités compris, avec leurs réglages effectifs. */
	static TArray<FNodeSpec> CollectNodes(UBlueprint* Blueprint)
	{
		TArray<FNodeSpec> Result;
		UBlueprintGeneratedClass* OwnClass = Cast<UBlueprintGeneratedClass>(Blueprint->GeneratedClass);
		TArray<UBlueprintGeneratedClass*> Chain;
		for (UBlueprintGeneratedClass* Class = OwnClass; Class; Class = Cast<UBlueprintGeneratedClass>(Class->GetSuperClass()))
		{
			Chain.Insert(Class, 0);
		}
		FName Root = NAME_None;
		for (UBlueprintGeneratedClass* Class : Chain)
		{
			USimpleConstructionScript* Script = Class->SimpleConstructionScript;
			if (!Script)
			{
				continue;
			}
			for (USCS_Node* Node : Script->GetAllNodes())
			{
				UActorComponent* Template = Node->GetActualComponentTemplate(OwnClass);
				if (!Template || Node == Script->GetDefaultSceneRootNode())
				{
					continue;
				}
				FNodeSpec Spec;
				Spec.Name = Node->GetVariableName();
				Spec.Class = Template->GetClass();
				Spec.Socket = Node->AttachToName;
				Spec.bInherited = Class != OwnClass;
				// On lit le modèle d'origine sans le dupliquer : la duplication fait planter l'éditeur.
				Spec.Template = Template;
				if (const USCS_Node* Parent = Script->FindParentNode(Node))
				{
					Spec.Parent = Parent->GetVariableName();
				}
				else
				{
					Spec.Parent = Node->ParentComponentOrVariableName;
				}
				if (Spec.Class->IsChildOf(USceneComponent::StaticClass()))
				{
					if (Root.IsNone() && Spec.Parent.IsNone())
					{
						Root = Spec.Name;
					}
					else if (Spec.Parent.IsNone() && Spec.Name != Root && !Node->bIsParentComponentNative)
					{
						Spec.Parent = Root;
					}
				}
				Result.Add(Spec);
			}
		}
		return Result;
	}

	/** Résumé comparable des composants d'un Blueprint. */
	static TMap<FName, FString> Snapshot(UBlueprint* Blueprint)
	{
		TMap<FName, FString> Result;
		for (const FNodeSpec& Spec : CollectNodes(Blueprint))
		{
			FString Text = Spec.Class->GetName() + TEXT(" parent=") + Spec.Parent.ToString();
			if (const USceneComponent* Scene = Cast<USceneComponent>(Spec.Template))
			{
				Text += TEXT(" ") + Scene->GetRelativeTransform().ToString();
			}
			if (const UStaticMeshComponent* Mesh = Cast<UStaticMeshComponent>(Spec.Template))
			{
				Text += TEXT(" mesh=") + GetPathNameSafe(Mesh->GetStaticMesh());
			}
			if (const UPrimitiveComponent* Primitive = Cast<UPrimitiveComponent>(Spec.Template))
			{
				Text += TEXT(" collision=") + Primitive->GetCollisionProfileName().ToString();
			}
			Result.Add(Spec.Name, Text);
		}
		return Result;
	}

	/** Mémorise courbes des timelines et composants créés par les graphes, avant de vider ceux-ci. */
	static void CaptureGraphData(FRecord& Record)
	{
		for (const UTimelineTemplate* Timeline : Record.Blueprint->Timelines)
		{
			if (!Timeline || Timeline->FloatTracks.Num() == 0 || !Timeline->FloatTracks[0].CurveFloat)
			{
				continue;
			}
			FRuntimeFloatCurve Curve;
			Curve.EditorCurveData = Timeline->FloatTracks[0].CurveFloat->FloatCurve;
			if (Record.NativeClass == ASFPickaxe::StaticClass())
			{
				Record.Curves.Add(TEXT("MineCurve"), Curve);
				Record.Floats.Add(TEXT("MineLength"), Timeline->TimelineLength);
				if (Timeline->EventTracks.Num() > 0 && Timeline->EventTracks[0].CurveKeys
					&& Timeline->EventTracks[0].CurveKeys->FloatCurve.Keys.Num() > 0)
				{
					Record.Floats.Add(TEXT("ImpactTime"), Timeline->EventTracks[0].CurveKeys->FloatCurve.Keys[0].Time);
				}
			}
			else if (Record.NativeClass == ASFBasicQuarry::StaticClass())
			{
				Record.Curves.Add(TEXT("DrillCurve"), Curve);
				Record.Floats.Add(TEXT("DrillLength"), Timeline->TimelineLength);
			}
			else if (Record.NativeClass == ASFElevator::StaticClass())
			{
				Record.Curves.Add(TEXT("MoveCurve"), Curve);
				Record.Floats.Add(TEXT("MoveLength"), Timeline->TimelineLength);
			}
			UE_LOG(LogSFMigrate, Display, TEXT("%s : timeline %s (%d piste(s), %.2f s)"), *Record.Blueprint->GetName(),
				*Timeline->GetVariableName().ToString(), Timeline->FloatTracks.Num(), Timeline->TimelineLength);
		}
		if (Record.NativeClass == ASFElevator::StaticClass())
		{
			for (const UActorComponent* Component : Record.Blueprint->ComponentTemplates)
			{
				if (const UStaticMeshComponent* Mesh = Cast<UStaticMeshComponent>(Component))
				{
					Record.ChainMesh = Mesh->GetStaticMesh();
					for (UMaterialInterface* Material : Mesh->OverrideMaterials)
					{
						Record.ChainMaterials.Add(Material);
					}
					Record.ChainProfile = Mesh->GetCollisionProfileName();
					break;
				}
			}
		}
	}

	/** Supprime toute la logique d'un Blueprint (graphes, timelines, interfaces, liaisons d'interface). */
	static void ClearLogic(UBlueprint* Blueprint)
	{
		for (int32 Index = Blueprint->ImplementedInterfaces.Num() - 1; Index >= 0; --Index)
		{
			if (const UClass* Interface = Blueprint->ImplementedInterfaces[Index].Interface)
			{
				FBlueprintEditorUtils::RemoveInterface(Blueprint, Interface->GetClassPathName(), false);
			}
		}
		for (UEdGraph* Graph : TArray<UEdGraph*>(Blueprint->UbergraphPages))
		{
			for (UEdGraphNode* Node : TArray<UEdGraphNode*>(Graph->Nodes))
			{
				FBlueprintEditorUtils::RemoveNode(Blueprint, Node, true);
			}
		}
		for (UEdGraph* Graph : TArray<UEdGraph*>(Blueprint->FunctionGraphs))
		{
			if (Graph->GetFName() == UEdGraphSchema_K2::FN_UserConstructionScript)
			{
				for (UEdGraphNode* Node : TArray<UEdGraphNode*>(Graph->Nodes))
				{
					if (!Node->IsA<UK2Node_FunctionEntry>())
					{
						FBlueprintEditorUtils::RemoveNode(Blueprint, Node, true);
					}
				}
			}
			else
			{
				FBlueprintEditorUtils::RemoveGraph(Blueprint, Graph, EGraphRemoveFlags::MarkTransient);
			}
		}
		for (UEdGraph* Graph : TArray<UEdGraph*>(Blueprint->MacroGraphs))
		{
			FBlueprintEditorUtils::RemoveGraph(Blueprint, Graph, EGraphRemoveFlags::MarkTransient);
		}
		for (UEdGraph* Graph : TArray<UEdGraph*>(Blueprint->DelegateSignatureGraphs))
		{
			FBlueprintEditorUtils::RemoveGraph(Blueprint, Graph, EGraphRemoveFlags::MarkTransient);
		}
		Blueprint->Timelines.Empty();
		Blueprint->ComponentTemplates.Empty();
		if (UWidgetBlueprint* Widget = Cast<UWidgetBlueprint>(Blueprint))
		{
			Widget->Bindings.Empty();
		}
	}

	/** Recopie les réglages d'un modèle de composant, propriété par propriété (sans sérialisation). */
	static void CopyTemplate(const UActorComponent* Source, UActorComponent* Target)
	{
		for (TFieldIterator<FProperty> It(Source->GetClass()); It; ++It)
		{
			const FProperty* Property = *It;
			if (Property->HasAnyPropertyFlags(CPF_Transient))
			{
				continue;
			}
			// Les sous-objets propres au composant ne peuvent pas être partagés : on les signale.
			if (Property->HasAnyPropertyFlags(CPF_InstancedReference | CPF_ContainsInstancedReference))
			{
				if (!Property->Identical_InContainer(Source, Source->GetClass()->GetDefaultObject()))
				{
					UE_LOG(LogSFMigrate, Warning, TEXT("Sous-objet non recopié : %s.%s"), *Source->GetName(),
						*Property->GetName());
				}
				continue;
			}
			Property->CopyCompleteValue_InContainer(Target, Source);
		}
	}

	/** Recrée dans un Blueprint les composants qu'il héritait, et remet la hiérarchie. */
	static void RebuildComponents(FRecord& Record)
	{
		UBlueprint* Blueprint = Record.Blueprint;
		USimpleConstructionScript* Script = Blueprint->SimpleConstructionScript;
		if (!Script)
		{
			return;
		}
		UBlueprintGeneratedClass* Class = Cast<UBlueprintGeneratedClass>(Blueprint->GeneratedClass);
		Blueprint->InheritableComponentHandler = nullptr;
		if (Class)
		{
			Class->InheritableComponentHandler = nullptr;
		}

		for (const FNodeSpec& Spec : Record.Nodes)
		{
			if (!Spec.bInherited)
			{
				continue;
			}
			// Libère le nom encore pris par une ancienne surcharge du composant hérité.
			const FString TemplateName = Spec.Name.ToString() + TEXT("_GEN_VARIABLE");
			if (UObject* Old = StaticFindObjectFast(UObject::StaticClass(), Class, FName(*TemplateName)))
			{
				Old->Rename(nullptr, GetTransientPackage(), REN_DontCreateRedirectors | REN_NonTransactional);
			}
			UE_LOG(LogSFMigrate, Display, TEXT("%s : recopie du composant %s (%s)"), *Blueprint->GetName(),
				*Spec.Name.ToString(), *Spec.Class->GetName());
			USCS_Node* Node = Script->CreateNode(Spec.Class);
			Node->SetVariableName(Spec.Name, true);
			Node->AttachToName = Spec.Socket;
			CopyTemplate(Spec.Template, Node->ComponentTemplate);
			Script->AddNode(Node);
		}

		for (const FNodeSpec& Spec : Record.Nodes)
		{
			USCS_Node* Node = Script->FindSCSNode(Spec.Name);
			if (!Node || Spec.Parent.IsNone())
			{
				continue;
			}
			USCS_Node* Parent = Script->FindSCSNode(Spec.Parent);
			if (!Parent || Script->FindParentNode(Node) == Parent)
			{
				continue;
			}
			Script->RemoveNode(Node, false);
			Node->bIsParentComponentNative = false;
			Node->ParentComponentOrVariableName = NAME_None;
			Node->ParentComponentOwnerClassName = NAME_None;
			Parent->AddChildNode(Node);
		}
		Script->ValidateSceneRootNodes();
	}

	/** Change le parent d'un Blueprint et le recompile. */
	static void Reparent(FRecord& Record, int32& Errors)
	{
		UBlueprint* Blueprint = Record.Blueprint;
		if (Record.NativeClass)
		{
			Blueprint->ParentClass = Record.NativeClass;
			if (Record.bFlatten)
			{
				RebuildComponents(Record);
			}
		}
		FBlueprintEditorUtils::RefreshAllNodes(Blueprint);
		FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);
		FKismetEditorUtilities::CompileBlueprint(Blueprint, EBlueprintCompileOptions::SkipGarbageCollection);
		if (Blueprint->Status == BS_Error)
		{
			UE_LOG(LogSFMigrate, Error, TEXT("%s ne compile pas"), *Blueprint->GetPathName());
			++Errors;
		}
	}

	/** Vrai si la propriété est un réglage C++ du projet (pas un composant ni un état temporaire). */
	static bool IsProjectSetting(const FProperty* Property)
	{
		const UClass* Owner = Property->GetOwnerClass();
		if (!Owner || Owner->GetOutermost()->GetName() != TEXT("/Script/Spellforge"))
		{
			return false;
		}
		if (!Property->HasAnyPropertyFlags(CPF_Edit | CPF_BlueprintVisible)
			|| Property->HasAnyPropertyFlags(CPF_Transient | CPF_InstancedReference | CPF_ContainsInstancedReference))
		{
			return false;
		}
		const FObjectPropertyBase* Object = CastField<FObjectPropertyBase>(Property);
		return !Object || !Object->PropertyClass->IsChildOf(UActorComponent::StaticClass());
	}

	/** Remet les réglages d'un objet placé sur ceux de sa classe : il gardait les valeurs vides d'avant la recopie. */
	static void ResetToClassDefaults(UObject* Object)
	{
		const UObject* Defaults = Object->GetClass()->GetDefaultObject();
		for (TFieldIterator<FProperty> It(Object->GetClass()); It; ++It)
		{
			if (IsProjectSetting(*It))
			{
				It->CopyCompleteValue_InContainer(Object, Defaults);
			}
		}
	}

	/** Liste dans le journal les réglages d'un objet placé qui diffèrent de ceux de sa classe. */
	static void LogOverrides(UObject* Object, const FString& Where)
	{
		const UObject* Defaults = Object->GetClass()->GetDefaultObject();
		for (TFieldIterator<FProperty> It(Object->GetClass()); It; ++It)
		{
			if (IsProjectSetting(*It) && !It->Identical_InContainer(Object, Defaults))
			{
				UE_LOG(LogSFMigrate, Display, TEXT("Réglage propre à %s.%s : %s"), *Where, *Object->GetName(),
					*It->GetName());
			}
		}
	}

	/** Mémorise les réglages propres aux widgets posés dans un Widget Blueprint. */
	static void CaptureWidgets(FRecord& Record, const TSet<UBlueprint*>& Migrated, const TMap<FName, FName>& Names)
	{
		UWidgetBlueprint* Widget = Cast<UWidgetBlueprint>(Record.Blueprint);
		if (!Widget || !Widget->WidgetTree)
		{
			return;
		}
		Widget->WidgetTree->ForEachWidget([&](UWidget* Child)
		{
			if (!Migrated.Contains(Cast<UBlueprint>(Child->GetClass()->ClassGeneratedBy)))
			{
				return;
			}
			const UObject* Defaults = Child->GetClass()->GetDefaultObject();
			for (TFieldIterator<FProperty> It(Child->GetClass()); It; ++It)
			{
				if (IsBlueprintProperty(*It) && Names.Contains(It->GetFName())
					&& !It->Identical_InContainer(Child, Defaults))
				{
					Record.WidgetValues.FindOrAdd(Child->GetFName()).Add(It->GetFName(), ExportValue(*It, Child, Child));
				}
			}
		});
	}

	/** Corrige les widgets posés dans un Widget Blueprint, dans la source et dans la classe compilée. */
	static void ApplyWidgets(const FRecord& Record, const TSet<UBlueprint*>& Migrated, const TMap<FName, FName>& Names,
		int32& Errors)
	{
		UWidgetBlueprint* Widget = Cast<UWidgetBlueprint>(Record.Blueprint);
		if (!Widget)
		{
			return;
		}
		TArray<UWidgetTree*> Trees;
		Trees.Add(Widget->WidgetTree);
		if (const UWidgetBlueprintGeneratedClass* Class = Cast<UWidgetBlueprintGeneratedClass>(Widget->GeneratedClass))
		{
			Trees.Add(Class->GetWidgetTreeArchetype());
		}
		for (UWidgetTree* Tree : Trees)
		{
			if (!Tree)
			{
				continue;
			}
			Tree->ForEachWidget([&](UWidget* Child)
			{
				if (!Migrated.Contains(Cast<UBlueprint>(Child->GetClass()->ClassGeneratedBy)))
				{
					return;
				}
				ResetToClassDefaults(Child);
				if (const TMap<FName, FString>* Values = Record.WidgetValues.Find(Child->GetFName()))
				{
					for (const TPair<FName, FString>& Value : *Values)
					{
						ImportValue(Child, Names.FindChecked(Value.Key), Value.Value, Errors);
					}
				}
				LogOverrides(Child, Widget->GetName());
			});
		}
	}

	/** Écrit les réglages mémorisés dans les valeurs par défaut du Blueprint. */
	static void ApplyDefaults(const FRecord& Record, const TMap<FName, FName>& Names, int32& Errors)
	{
		UObject* Defaults = Record.Blueprint->GeneratedClass->GetDefaultObject();
		AssignAssets(Defaults, Errors);
		for (const TPair<FName, FString>& Value : Record.Values)
		{
			if (const FName* Native = Names.Find(Value.Key))
			{
				ImportValue(Defaults, *Native, Value.Value, Errors);
			}
		}
		for (const TPair<FName, FRuntimeFloatCurve>& Curve : Record.Curves)
		{
			if (FStructProperty* Property = CastField<FStructProperty>(Defaults->GetClass()->FindPropertyByName(Curve.Key)))
			{
				*Property->ContainerPtrToValuePtr<FRuntimeFloatCurve>(Defaults) = Curve.Value;
			}
		}
		for (const TPair<FName, float>& Float : Record.Floats)
		{
			if (FFloatProperty* Property = CastField<FFloatProperty>(Defaults->GetClass()->FindPropertyByName(Float.Key)))
			{
				Property->SetPropertyValue_InContainer(Defaults, Float.Value);
			}
		}
		if (ASFElevator* Elevator = Cast<ASFElevator>(Defaults))
		{
			Elevator->ChainMesh = Record.ChainMesh;
			Elevator->ChainMaterials.Reset();
			for (UMaterialInterface* Material : Record.ChainMaterials)
			{
				Elevator->ChainMaterials.Add(Material);
			}
			if (!Record.ChainProfile.IsNone())
			{
				Elevator->ChainCollisionProfile = Record.ChainProfile;
			}
		}
		if (USFGameInstance* Game = Cast<USFGameInstance>(Defaults))
		{
			ApplyItems(Game, Game->ShopArtefacts, Record.Artefacts, Errors);
			ApplyItems(Game, Game->ShopUpgrades, Record.Upgrades, Errors);
		}
		FBlueprintEditorUtils::MarkBlueprintAsModified(Record.Blueprint);
	}

	/** Enregistre le package d'un asset ou d'un niveau. */
	static bool SaveAsset(UObject* Asset, UPackage* Package, int32& Errors)
	{
		const FString Extension = Cast<UWorld>(Asset) ? FPackageName::GetMapPackageExtension()
			: FPackageName::GetAssetPackageExtension();
		const FString File = FPackageName::LongPackageNameToFilename(Package->GetName(), Extension);
		FSavePackageArgs Args;
		Args.TopLevelFlags = RF_Public | RF_Standalone;
		if (!UPackage::SavePackage(Package, Asset, *File, Args))
		{
			UE_LOG(LogSFMigrate, Error, TEXT("Enregistrement impossible : %s"), *File);
			++Errors;
			return false;
		}
		return true;
	}

	/** Charge un niveau prêt à être modifié. */
	static UWorld* OpenMap(const FString& PackageName)
	{
		UPackage* Package = LoadPackage(nullptr, *PackageName, LOAD_None);
		UWorld* World = Package ? UWorld::FindWorldInPackage(Package) : nullptr;
		if (!World)
		{
			return nullptr;
		}
		World->WorldType = EWorldType::Editor;
		World->AddToRoot();
		if (!World->bIsWorldInitialized)
		{
			UWorld::InitializationValues Values;
			Values.RequiresHitProxies(false).ShouldSimulatePhysics(false).EnableTraceCollision(false)
				.CreateNavigation(false).CreateAISystem(false).AllowAudioPlayback(false);
			World->InitWorld(Values);
		}
		World->UpdateWorldComponents(true, false);
		return World;
	}

	/** Libère un niveau chargé. */
	static void CloseMap(UWorld* World)
	{
		World->CleanupWorld();
		World->RemoveFromRoot();
		CollectGarbage(GARBAGE_COLLECTION_KEEPFLAGS);
	}

	/** Mémorise les réglages propres aux acteurs placés dans un niveau. */
	static TMap<FName, FPlacedActor> CaptureMap(UWorld* World, const TSet<UBlueprint*>& Migrated, const TMap<FName, FName>& Names)
	{
		TMap<FName, FPlacedActor> Result;
		for (AActor* Actor : World->PersistentLevel->Actors)
		{
			if (!Actor || !Migrated.Contains(Cast<UBlueprint>(Actor->GetClass()->ClassGeneratedBy)))
			{
				continue;
			}
			FPlacedActor Placed;
			Placed.Transform = Actor->GetActorTransform();
			const UObject* Defaults = Actor->GetClass()->GetDefaultObject();
			for (TFieldIterator<FProperty> It(Actor->GetClass()); It; ++It)
			{
				if (IsBlueprintProperty(*It) && Names.Contains(It->GetFName())
					&& !It->Identical_InContainer(Actor, Defaults))
				{
					Placed.Values.Add(It->GetFName(), ExportValue(*It, Actor, Actor));
				}
			}
			for (UActorComponent* Component : Actor->GetComponents())
			{
				if (USceneComponent* Scene = Cast<USceneComponent>(Component))
				{
					FPlacedComponent Info;
					Info.Relative = Scene->GetRelativeTransform();
					if (const UStaticMeshComponent* Mesh = Cast<UStaticMeshComponent>(Scene))
					{
						Info.Mesh = Mesh->GetStaticMesh();
					}
					Placed.Components.Add(Scene->GetFName(), Info);
				}
			}
			Result.Add(Actor->GetFName(), MoveTemp(Placed));
		}
		return Result;
	}

	/** Remet les réglages des acteurs placés et enregistre le niveau. */
	static void ApplyMap(UWorld* World, const TMap<FName, FPlacedActor>& Placed, const TMap<FName, FName>& Names, int32& Errors)
	{
		TSet<FName> Found;
		TArray<UPackage*> External;
		for (AActor* Actor : World->PersistentLevel->Actors)
		{
			const FPlacedActor* Info = Actor ? Placed.Find(Actor->GetFName()) : nullptr;
			if (!Info)
			{
				continue;
			}
			Found.Add(Actor->GetFName());
			Actor->Modify();
			ResetToClassDefaults(Actor);
			for (const TPair<FName, FString>& Value : Info->Values)
			{
				ImportValue(Actor, Names.FindChecked(Value.Key), Value.Value, Errors);
			}
			Actor->RerunConstructionScripts();
			Actor->SetActorTransform(Info->Transform);
			for (UActorComponent* Component : Actor->GetComponents())
			{
				USceneComponent* Scene = Cast<USceneComponent>(Component);
				const FPlacedComponent* Before = Scene ? Info->Components.Find(Scene->GetFName()) : nullptr;
				if (!Before)
				{
					continue;
				}
				if (Scene != Actor->GetRootComponent() && !Scene->GetRelativeTransform().Equals(Before->Relative))
				{
					Scene->SetRelativeTransform(Before->Relative);
				}
				if (UStaticMeshComponent* Mesh = Cast<UStaticMeshComponent>(Scene))
				{
					if (Mesh->GetStaticMesh() != Before->Mesh)
					{
						UE_LOG(LogSFMigrate, Warning, TEXT("%s.%s : mesh rétabli"), *Actor->GetName(), *Scene->GetName());
						Mesh->SetStaticMesh(Before->Mesh);
					}
				}
			}
			LogOverrides(Actor, World->GetName());
			if (Actor->IsPackageExternal())
			{
				External.Add(Actor->GetExternalPackage());
			}
		}
		for (const TPair<FName, FPlacedActor>& Pair : Placed)
		{
			if (!Found.Contains(Pair.Key))
			{
				UE_LOG(LogSFMigrate, Error, TEXT("Acteur disparu dans %s : %s"), *World->GetName(), *Pair.Key.ToString());
				++Errors;
			}
		}
		for (UPackage* Package : External)
		{
			SaveAsset(nullptr, Package, Errors);
		}
		SaveAsset(World, World->GetOutermost(), Errors);
	}

	/** Enchaîne toutes les étapes de la migration. */
	static int32 Run()
	{
		int32 Errors = 0;
		IAssetRegistry& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get();
		Registry.SearchAllAssets(true);
		const TMap<FName, FName> Names = BuildNameMap();

		// 1. Charger les Blueprints.
		TArray<FRecord> Records;
		TSet<UBlueprint*> Migrated;
		for (const FEntry& Entry : BuildEntries())
		{
			UBlueprint* Blueprint = LoadObject<UBlueprint>(nullptr, Entry.Path);
			if (!Blueprint || !Blueprint->GeneratedClass)
			{
				UE_LOG(LogSFMigrate, Error, TEXT("Blueprint introuvable : %s"), Entry.Path);
				return 1;
			}
			if (Entry.NativeClass && Blueprint->ParentClass == Entry.NativeClass)
			{
				UE_LOG(LogSFMigrate, Error, TEXT("Migration déjà faite (%s) : rien n'a été modifié."), Entry.Path);
				return 1;
			}
			if (Migrated.Contains(Blueprint))
			{
				continue;
			}
			Migrated.Add(Blueprint);
			FRecord& Record = Records.AddDefaulted_GetRef();
			Record.Blueprint = Blueprint;
			Record.NativeClass = Entry.NativeClass;
			Record.Depth = BlueprintDepth(Blueprint);
			// Un enfant dont le parent est un Blueprint perdra ses composants hérités : il faudra les recopier.
			Record.bFlatten = Entry.NativeClass && Record.Depth > 0 && Entry.NativeClass->IsChildOf(AActor::StaticClass());
		}

		// 2. Tout mémoriser avant de toucher à quoi que ce soit.
		for (FRecord& Record : Records)
		{
			UObject* Defaults = Record.Blueprint->GeneratedClass->GetDefaultObject();
			for (TFieldIterator<FProperty> It(Record.Blueprint->GeneratedClass); It; ++It)
			{
				if (IsBlueprintProperty(*It) && Names.Contains(It->GetFName()))
				{
					Record.Values.Add(It->GetFName(), ExportValue(*It, Defaults, Defaults));
				}
			}
			Record.Artefacts = CaptureItems(Defaults, TEXT("Shop_Artefacte"));
			Record.Upgrades = CaptureItems(Defaults, TEXT("Shop_Amelioration"));
			CaptureGraphData(Record);
			CaptureWidgets(Record, Migrated, Names);
			if (Record.bFlatten)
			{
				Record.Nodes = CollectNodes(Record.Blueprint);
				for (const FNodeSpec& Spec : Record.Nodes)
				{
					// Les modèles doivent rester en mémoire jusqu'à leur recopie.
					Spec.Template->AddToRoot();
				}
			}
			if (Record.Blueprint->SimpleConstructionScript)
			{
				Record.ComponentSnapshot = Snapshot(Record.Blueprint);
			}
		}

		TArray<FAssetData> MapAssets;
		Registry.GetAssetsByClass(UWorld::StaticClass()->GetClassPathName(), MapAssets);
		TMap<FString, TMap<FName, FPlacedActor>> Maps;
		for (const FAssetData& Asset : MapAssets)
		{
			const FString PackageName = Asset.PackageName.ToString();
			if (!PackageName.StartsWith(TEXT("/Game/")))
			{
				continue;
			}
			UWorld* World = OpenMap(PackageName);
			if (!World)
			{
				UE_LOG(LogSFMigrate, Error, TEXT("Niveau illisible : %s"), *PackageName);
				return 1;
			}
			TMap<FName, FPlacedActor> Placed = CaptureMap(World, Migrated, Names);
			UE_LOG(LogSFMigrate, Display, TEXT("%s : %d acteur(s) concerné(s)"), *PackageName, Placed.Num());
			if (Placed.Num() > 0)
			{
				Maps.Add(PackageName, MoveTemp(Placed));
			}
			CloseMap(World);
		}

		// 3. Vider les graphes puis les variables.
		for (FRecord& Record : Records)
		{
			UE_LOG(LogSFMigrate, Display, TEXT("Vidage de %s"), *Record.Blueprint->GetName());
			ClearLogic(Record.Blueprint);
		}
		for (FRecord& Record : Records)
		{
			TArray<FName> Variables;
			for (const FBPVariableDescription& Variable : Record.Blueprint->NewVariables)
			{
				Variables.Add(Variable.VarName);
			}
			UE_LOG(LogSFMigrate, Display, TEXT("Variables de %s"), *Record.Blueprint->GetName());
			for (const FName Variable : Variables)
			{
				FBlueprintEditorUtils::RemoveMemberVariable(Record.Blueprint, Variable);
			}
		}

		// 4. Changer les parents, enfants d'abord pour ne pas perturber leurs frères.
		Records.StableSort([](const FRecord& A, const FRecord& B) { return A.Depth > B.Depth; });
		for (FRecord& Record : Records)
		{
			Reparent(Record, Errors);
		}
		Records.StableSort([](const FRecord& A, const FRecord& B) { return A.Depth < B.Depth; });
		for (FRecord& Record : Records)
		{
			FKismetEditorUtilities::CompileBlueprint(Record.Blueprint, EBlueprintCompileOptions::SkipGarbageCollection);
		}

		// 5. Recopier les réglages et comparer les composants.
		for (FRecord& Record : Records)
		{
			ApplyDefaults(Record, Names, Errors);
			if (!Record.Blueprint->SimpleConstructionScript)
			{
				continue;
			}
			const TMap<FName, FString> After = Snapshot(Record.Blueprint);
			for (const TPair<FName, FString>& Before : Record.ComponentSnapshot)
			{
				const FString* Now = After.Find(Before.Key);
				if (!Now)
				{
					UE_LOG(LogSFMigrate, Error, TEXT("%s : composant perdu %s"), *Record.Blueprint->GetName(),
						*Before.Key.ToString());
					++Errors;
				}
				else if (*Now != Before.Value)
				{
					UE_LOG(LogSFMigrate, Warning, TEXT("%s.%s diffère\n  avant : %s\n  après : %s"),
						*Record.Blueprint->GetName(), *Before.Key.ToString(), *Before.Value, **Now);
				}
			}
		}

		// Les widgets posés dans d'autres widgets : une fois toutes les valeurs par défaut écrites.
		for (const FRecord& Record : Records)
		{
			ApplyWidgets(Record, Migrated, Names, Errors);
		}

		if (Errors > 0)
		{
			UE_LOG(LogSFMigrate, Error, TEXT("%d erreur(s) : RIEN n'a été enregistré."), Errors);
			return 1;
		}

		// 6. Enregistrer les Blueprints puis les niveaux.
		for (FRecord& Record : Records)
		{
			SaveAsset(Record.Blueprint, Record.Blueprint->GetOutermost(), Errors);
		}
		for (const TPair<FString, TMap<FName, FPlacedActor>>& Map : Maps)
		{
			if (UWorld* World = OpenMap(Map.Key))
			{
				ApplyMap(World, Map.Value, Names, Errors);
				CloseMap(World);
			}
		}

		UE_LOG(LogSFMigrate, Display, TEXT("Migration terminée : %d Blueprints, %d niveau(x), %d erreur(s)."),
			Records.Num(), Maps.Num(), Errors);
		return Errors > 0 ? 1 : 0;
	}
}

#endif

/** Lance la migration ; renvoie 0 si tout s'est bien passé. */
int32 USFMigrateCommandlet::Main(const FString& Params)
{
#if WITH_EDITOR
	return SFMigrate::Run();
#else
	return 1;
#endif
}
