using UnrealBuildTool;

public class Pearl : ModuleRules
{
    public Pearl(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore", "ProceduralMeshComponent", "Json", "ImageCore" });
        PrivateDependencyModuleNames.AddRange(new[] { "Slate", "SlateCore", "CinematicCamera" });
        RuntimeDependencies.Add("$(ProjectDir)/Docs/Toyota-RAV4-XA50.mp4", StagedFileType.NonUFS);
        if (target.Platform == UnrealTargetPlatform.Win64)
            PublicSystemLibraries.AddRange(new[] { "shell32.lib", "ole32.lib", "uuid.lib" });
    }
}
