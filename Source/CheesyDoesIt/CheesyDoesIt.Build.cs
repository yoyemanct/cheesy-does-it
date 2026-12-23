using UnrealBuildTool;

public class CheesyDoesIt : ModuleRules
{
	public CheesyDoesIt(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput" });
		PrivateDependencyModuleNames.AddRange(new string[] { "ApplicationCore", "Slate", "SlateCore", "Json" });
		// RCCore, RCGame y RCUI se incluyen desde la carpeta del módulo
		PublicIncludePaths.Add(ModuleDirectory);
	}
}
