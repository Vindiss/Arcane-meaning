// Fill out your copyright notice in the Description page of Project Settings.

using UnrealBuildTool;

public class Spellforge : ModuleRules
{
	public Spellforge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore",
			"EnhancedInput", "UMG", "GameplayTags", "Niagara" });

		PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore", "PhysicsCore", "ProceduralMeshComponent" });

		// Outils réservés à l'éditeur, pour la migration des Blueprints (SFMigrateCommandlet).
		if (Target.bBuildEditor)
		{
			PrivateDependencyModuleNames.AddRange(new string[] { "UnrealEd", "BlueprintGraph", "UMGEditor", "AssetRegistry" });
		}
	}
}
