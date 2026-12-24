"""
Offline generator for Neon 4 PerfFab unified diffs:
  - Work/VisualPilot/Neon4/PerfFab/patches/OceanPhotorealisticAssets_PerfFab.patch
  - Work/VisualPilot/Neon4/PerfFab/patches/V16Shaders_PerfFab.patch

Strictly READ-ONLY against Source/. Writes ONLY inside Work/VisualPilot/Neon4/PerfFab/patches/.
"""

import difflib
import pathlib

ROOT = pathlib.Path(r"c:\Users\Admin\.gemini\antigravity\scratch\OceanSV")
PERF_DIR = ROOT / "Work/VisualPilot/Neon4/PerfFab"
PATCH_DIR = PERF_DIR / "patches"


def make_unified_diff(rel_path: str, old_text: str, new_text: str, is_new: bool = False) -> str:
    old_lines = [] if is_new else old_text.splitlines(keepends=True)
    new_lines = new_text.splitlines(keepends=True)
    fromfile = "/dev/null" if is_new else f"a/{rel_path}"
    tofile = f"b/{rel_path}"
    diff_lines = list(difflib.unified_diff(old_lines, new_lines, fromfile=fromfile, tofile=tofile, n=3))
    if not diff_lines:
        return ""
    header = [f"diff --git a/{rel_path} b/{rel_path}\n"]
    if is_new:
        header.append("new file mode 100644\n")
    return "".join(header + diff_lines)


def build_v16_shaders_patch() -> str:
    shader_names = [
        "LeafMask16.hlsl",
        "Coast16.hlsl",
        "LandscapeRVT.hlsl",
        "Flow16.hlsl",
        "Water16.hlsl",
        "VolumetricCloud16.hlsl",
        "Leaves16.hlsl",
        "Tropics16.hlsl",
        "Wind16.hlsl",
    ]
    chunks = []
    for name in shader_names:
        src = ROOT / "Source/OceanSurvivalEditor/Shading/V16" / name
        patched = PATCH_DIR / "V16" / name
        new_text = patched.read_text(encoding="utf-8")
        rel = f"Source/OceanSurvivalEditor/Shading/V16/{name}"
        if not src.exists():
            chunks.append(make_unified_diff(rel, "", new_text, is_new=True))
        else:
            old_text = src.read_text(encoding="utf-8")
            # Normalize CRLF to LF for clean git apply compatibility
            chunks.append(make_unified_diff(rel, old_text.replace("\r\n", "\n"), new_text.replace("\r\n", "\n")))
    return "".join(chunks)


def transform_ocean_photorealistic_assets(src_text: str) -> str:
    txt = src_text.replace("\r\n", "\n")

    # 1. Include CommandLine.h for toggle parsing
    anchor_inc = '#include "Misc/FileHelper.h"\n'
    assert anchor_inc in txt, "Missing FileHelper include"
    txt = txt.replace(
        anchor_inc,
        '#include "Misc/CommandLine.h"\n#include "Misc/FileHelper.h"\n',
        1,
    )

    # 2. Add FOceanPerfV16Flags and toggleable ReadV16Shader
    old_read = (
        "bool ReadV16Shader(const FString& Name, FString& Text)\n"
        "{\n"
        '    const FString Path = FPaths::ProjectDir() / TEXT("Source/OceanSurvivalEditor/Shading/V16") / (Name + TEXT(".hlsl"));\n'
        "    return FFileHelper::LoadFileToString(Text, *Path);\n"
        "}\n"
    )
    assert old_read in txt, "Missing ReadV16Shader"
    new_read = (
        "// Neon 4 PerfFab independent toggles (all OFF by default so baseline stays 100% untouched).\n"
        "// Pass flags when invoking PreparePhotorealisticAssets(true) to isolate each change A/B.\n"
        "struct FOceanPerfV16Flags\n"
        "{\n"
        "    bool bPackedCustomOutputs = false; // T1:  1 multi-output Custom node per material (AdditionalOutputs)\n"
        "    bool bLightweightLeafMask = false; // T1b: 25-line 5-input LeafMask16.hlsl for M_Leaves16 OpacityMask\n"
        "    bool bCoastOneSided       = false; // T2b: Mat->TwoSided = false on M_Coast16 closed heightfield\n"
        "    bool bCoastBranch         = false; // T2a: Coast16 + LandscapeRVT derivative-safe [branch] shader\n"
        "    bool bFlowBranch          = false; // T3a: Flow16 [branch] (skip SurfAtlas/noise on mist/splash/rain)\n"
        "    bool bWaterBranch         = false; // T3b: Water16 [branch] (skip faded wave/capillary SurfAtlas fetches)\n"
        "    bool bCloudBranch         = false; // T3c: VolumetricCloud16 horizon early-out + cirrus altitude guard\n"
        "    bool bLeavesBranch        = false; // T4a: Leaves16 mutually exclusive Canopy/Fern/BroadLeaf branches\n"
        "    bool bTropicsBranch       = false; // T4b: Tropics16 RVT blend height envelope [branch]\n"
        "    bool bWindBranch          = false; // T4c: Wind16 interactive parting radius [branch]\n"
        "\n"
        "    static FOceanPerfV16Flags Get()\n"
        "    {\n"
        "        FOceanPerfV16Flags F;\n"
        "        const TCHAR* Cmd = FCommandLine::Get();\n"
        "        const bool bAll = FParse::Param(Cmd, TEXT(\"OceanPerfV16All\"));\n"
        "        F.bPackedCustomOutputs = bAll || FParse::Param(Cmd, TEXT(\"OceanPerfV16Packed\"));\n"
        "        F.bLightweightLeafMask = bAll || FParse::Param(Cmd, TEXT(\"OceanPerfLeafMask\"));\n"
        "        F.bCoastOneSided       = bAll || FParse::Param(Cmd, TEXT(\"OceanPerfCoastOneSided\"));\n"
        "        F.bCoastBranch         = bAll || FParse::Param(Cmd, TEXT(\"OceanPerfCoastBranch\"));\n"
        "        F.bFlowBranch          = bAll || FParse::Param(Cmd, TEXT(\"OceanPerfFlowBranch\"));\n"
        "        F.bWaterBranch         = bAll || FParse::Param(Cmd, TEXT(\"OceanPerfWaterBranch\"));\n"
        "        F.bCloudBranch         = bAll || FParse::Param(Cmd, TEXT(\"OceanPerfCloudBranch\"));\n"
        "        F.bLeavesBranch        = bAll || FParse::Param(Cmd, TEXT(\"OceanPerfLeavesBranch\"));\n"
        "        F.bTropicsBranch       = bAll || FParse::Param(Cmd, TEXT(\"OceanPerfTropicsBranch\"));\n"
        "        F.bWindBranch          = bAll || FParse::Param(Cmd, TEXT(\"OceanPerfWindBranch\"));\n"
        "        return F;\n"
        "    }\n"
        "\n"
        "    bool UsePerfShader(const FString& Name) const\n"
        "    {\n"
        "        if (Name == TEXT(\"LeafMask16\"))       return bLightweightLeafMask;\n"
        "        if (Name == TEXT(\"Coast16\"))          return bCoastBranch;\n"
        "        if (Name == TEXT(\"LandscapeRVT\"))     return bCoastBranch;\n"
        "        if (Name == TEXT(\"Flow16\"))           return bFlowBranch;\n"
        "        if (Name == TEXT(\"Water16\"))          return bWaterBranch;\n"
        "        if (Name == TEXT(\"VolumetricCloud16\")) return bCloudBranch;\n"
        "        if (Name == TEXT(\"Leaves16\"))         return bLeavesBranch;\n"
        "        if (Name == TEXT(\"Tropics16\"))        return bTropicsBranch;\n"
        "        if (Name == TEXT(\"Wind16\"))           return bWindBranch;\n"
        "        return false;\n"
        "    }\n"
        "};\n"
        "\n"
        "bool ReadV16Shader(const FString& Name, FString& Text)\n"
        "{\n"
        "    const FOceanPerfV16Flags Flags = FOceanPerfV16Flags::Get();\n"
        "    if (Flags.UsePerfShader(Name))\n"
        "    {\n"
        "        const FString PerfPath = FPaths::ProjectDir() / TEXT(\"Work/VisualPilot/Neon4/PerfFab/patches/V16\") / (Name + TEXT(\".hlsl\"));\n"
        "        if (FPaths::FileExists(PerfPath) && FFileHelper::LoadFileToString(Text, *PerfPath))\n"
        "        {\n"
        "            UE_LOG(LogTemp, Display, TEXT(\"OceanV16 PerfFab: loaded toggleable shader %s\"), *PerfPath);\n"
        "            return true;\n"
        "        }\n"
        "    }\n"
        "    const FString Path = FPaths::ProjectDir() / TEXT(\"Source/OceanSurvivalEditor/Shading/V16\") / (Name + TEXT(\".hlsl\"));\n"
        "    return FFileHelper::LoadFileToString(Text, *Path);\n"
        "}\n"
    )
    txt = txt.replace(old_read, new_read, 1)

    # 3. Add ProgramPacked helper inside V16Graph (right after Program)
    old_prog_end = (
        "        return Shader;\n"
        "    }\n"
        "};\n"
    )
    assert old_prog_end in txt, "Missing V16Graph end"
    new_prog_end = (
        "        return Shader;\n"
        "    }\n"
        "\n"
        "    struct FPackedPin\n"
        "    {\n"
        "        const TCHAR* OutName;   // HLSL AdditionalOutput name (e.g. OutSlope, never shadows local Slope)\n"
        "        const TCHAR* LocalExpr; // Local variable in HLSL body (e.g. Slope)\n"
        "        bool bVector;           // true -> CMOT_Float3, false -> CMOT_Float1\n"
        "    };\n"
        "\n"
        "    // T1: Single multi-output UMaterialExpressionCustom via UE5 AdditionalOutputs + RebuildOutputs().\n"
        "    // Output index 0 = PrimaryExpr; Output index 1 + i = ExtraPins[i].OutName.\n"
        "    UMaterialExpressionCustom* ProgramPacked(const FString& Code, const FString& PrimaryExpr, bool PrimaryVector,\n"
        "                                             const TArray<FPackedPin>& ExtraPins, const TSet<FString>* OnlyKeys = nullptr)\n"
        "    {\n"
        "        auto* Shader = CastChecked<UMaterialExpressionCustom>(UMaterialEditingLibrary::CreateMaterialExpression(\n"
        "            Mat, UMaterialExpressionCustom::StaticClass(), -520, Output++ * 420));\n"
        "        Shader->Description = PrimaryExpr + TEXT(\"_Packed\");\n"
        "        Shader->OutputType = PrimaryVector ? CMOT_Float3 : CMOT_Float1;\n"
        "\n"
        "        FString Epilogue;\n"
        "        Shader->AdditionalOutputs.Reset(ExtraPins.Num());\n"
        "        for (const FPackedPin& Pin : ExtraPins)\n"
        "        {\n"
        "            FCustomOutput& Out = Shader->AdditionalOutputs.AddDefaulted_GetRef();\n"
        "            Out.OutputName = FName(Pin.OutName);\n"
        "            Out.OutputType = Pin.bVector ? CMOT_Float3 : CMOT_Float1;\n"
        "            Epilogue += FString::Printf(TEXT(\"%s = %s;\\n\"), Pin.OutName, Pin.LocalExpr);\n"
        "        }\n"
        "        Shader->RebuildOutputs();\n"
        "        Shader->Code = Code + TEXT(\"\\n\") + Epilogue + TEXT(\"return \") + PrimaryExpr + TEXT(\";\\n\");\n"
        "\n"
        "        Shader->Inputs.Reset();\n"
        "        for (const auto& Link : Links)\n"
        "        {\n"
        "            if (OnlyKeys && !OnlyKeys->Contains(Link.Key)) continue;\n"
        "            if (Link.Key == TEXT(\"Growth\") || Link.Key == TEXT(\"AnchorPhase\") || Link.Key == TEXT(\"PlantScale\")\n"
        "                || Link.Key == TEXT(\"PlayerLocation\") || Link.Key == TEXT(\"BendRadius\") || Link.Key == TEXT(\"BendStrength\") || Link.Key == TEXT(\"BendDown\")) continue;\n"
        "            auto& In = Shader->Inputs.AddDefaulted_GetRef();\n"
        "            In.InputName = FName(*Link.Key);\n"
        "            In.Input.Connect(Link.OutputIndex, Link.Expr);\n"
        "        }\n"
        "        return Shader;\n"
        "    }\n"
        "};\n"
    )
    txt = txt.replace(old_prog_end, new_prog_end, 1)

    # 4. Patch BuildLeaves16 (T1 packed outputs + T1b lightweight LeafMask16)
    old_leaves = (
        "    P->BaseColor.Connect(0, G.Program(Source, TEXT(\"SurfaceColor\"), true));\n"
        "    P->Normal.Connect(0, G.Program(Source, TEXT(\"Slope\"), true));\n"
        "    P->Roughness.Connect(0, G.Program(Source, TEXT(\"Gloss\"), false));\n"
        "    P->Specular.UseConstant = true;\n"
        "    P->Specular.Constant = 0.20f; // Spec 4.4: lock Specular = 0.2 to eliminate white shimmer from afar\n"
        "    P->SubsurfaceColor.Connect(0, G.Program(Source, TEXT(\"Transmission\"), true));\n"
        "    P->AmbientOcclusion.Connect(0, G.Program(Source, TEXT(\"AmbientOcc\"), false));\n"
        "\n"
        "    auto* Mask = G.Node<UMaterialExpressionShadowReplace>();\n"
        "    Mask->Default.Connect(0, G.Program(Source, TEXT(\"Coverage\"), false));\n"
        "    Mask->Shadow.Connect(0, G.Program(ShadowCode, TEXT(\"ShadowMask\"), false));\n"
        "    P->OpacityMask.Connect(0, Mask);\n"
    )
    assert old_leaves in txt, "Missing BuildLeaves16 outputs"
    new_leaves = (
        "    const FOceanPerfV16Flags PerfFlags = FOceanPerfV16Flags::Get();\n"
        "    P->Specular.UseConstant = true;\n"
        "    P->Specular.Constant = 0.20f; // Spec 4.4: lock Specular = 0.2 to eliminate white shimmer from afar\n"
        "    if (PerfFlags.bPackedCustomOutputs)\n"
        "    {\n"
        "        auto* Packed = G.ProgramPacked(Source, TEXT(\"SurfaceColor\"), true, {\n"
        "            { TEXT(\"OutSlope\"),        TEXT(\"Slope\"),        true  },\n"
        "            { TEXT(\"OutGloss\"),        TEXT(\"Gloss\"),        false },\n"
        "            { TEXT(\"OutTransmission\"), TEXT(\"Transmission\"), true  },\n"
        "            { TEXT(\"OutAmbientOcc\"),   TEXT(\"AmbientOcc\"),   false },\n"
        "        });\n"
        "        P->BaseColor.Connect(0, Packed);\n"
        "        P->Normal.Connect(FindOutputIndex(Packed, TEXT(\"OutSlope\")), Packed);\n"
        "        P->Roughness.Connect(FindOutputIndex(Packed, TEXT(\"OutGloss\")), Packed);\n"
        "        P->SubsurfaceColor.Connect(FindOutputIndex(Packed, TEXT(\"OutTransmission\")), Packed);\n"
        "        P->AmbientOcclusion.Connect(FindOutputIndex(Packed, TEXT(\"OutAmbientOcc\")), Packed);\n"
        "    }\n"
        "    else\n"
        "    {\n"
        "        P->BaseColor.Connect(0, G.Program(Source, TEXT(\"SurfaceColor\"), true));\n"
        "        P->Normal.Connect(0, G.Program(Source, TEXT(\"Slope\"), true));\n"
        "        P->Roughness.Connect(0, G.Program(Source, TEXT(\"Gloss\"), false));\n"
        "        P->SubsurfaceColor.Connect(0, G.Program(Source, TEXT(\"Transmission\"), true));\n"
        "        P->AmbientOcclusion.Connect(0, G.Program(Source, TEXT(\"AmbientOcc\"), false));\n"
        "    }\n"
        "\n"
        "    auto* Mask = G.Node<UMaterialExpressionShadowReplace>();\n"
        "    FString MaskCode;\n"
        "    if (PerfFlags.bLightweightLeafMask && ReadV16Shader(TEXT(\"LeafMask16\"), MaskCode))\n"
        "    {\n"
        "        static const TSet<FString> MaskOnlyKeys = { TEXT(\"Coord\"), TEXT(\"Attrib\"), TEXT(\"FernMask\"), TEXT(\"GrassMask\"), TEXT(\"CanopyMask\") };\n"
        "        Mask->Default.Connect(0, G.Program(MaskCode, TEXT(\"Coverage\"), false, false, &MaskOnlyKeys));\n"
        "    }\n"
        "    else\n"
        "    {\n"
        "        Mask->Default.Connect(0, G.Program(Source, TEXT(\"Coverage\"), false));\n"
        "    }\n"
        "    Mask->Shadow.Connect(0, G.Program(ShadowCode, TEXT(\"ShadowMask\"), false));\n"
        "    P->OpacityMask.Connect(0, Mask);\n"
    )
    txt = txt.replace(old_leaves, new_leaves, 1)

    # 5. Patch BuildTropics16 (T1 packed outputs)
    old_tropics = (
        "    P->BaseColor.Connect(0, G.Program(Source, TEXT(\"SurfaceColor\"), true));\n"
        "    P->Metallic.Connect(0, G.Program(Source, TEXT(\"Metal\"), false));\n"
        "    P->Normal.Connect(0, G.Program(Source, TEXT(\"Slope\"), true));\n"
        "    P->Roughness.Connect(0, G.Program(Source, TEXT(\"Gloss\"), false));\n"
        "    P->AmbientOcclusion.Connect(0, G.Program(Source, TEXT(\"AmbientOcc\"), false));\n"
    )
    assert old_tropics in txt, "Missing BuildTropics16 outputs"
    new_tropics = (
        "    if (FOceanPerfV16Flags::Get().bPackedCustomOutputs)\n"
        "    {\n"
        "        auto* Packed = G.ProgramPacked(Source, TEXT(\"SurfaceColor\"), true, {\n"
        "            { TEXT(\"OutMetal\"),      TEXT(\"Metal\"),      false },\n"
        "            { TEXT(\"OutSlope\"),      TEXT(\"Slope\"),      true  },\n"
        "            { TEXT(\"OutGloss\"),      TEXT(\"Gloss\"),      false },\n"
        "            { TEXT(\"OutAmbientOcc\"), TEXT(\"AmbientOcc\"), false },\n"
        "        });\n"
        "        P->BaseColor.Connect(0, Packed);\n"
        "        P->Metallic.Connect(FindOutputIndex(Packed, TEXT(\"OutMetal\")), Packed);\n"
        "        P->Normal.Connect(FindOutputIndex(Packed, TEXT(\"OutSlope\")), Packed);\n"
        "        P->Roughness.Connect(FindOutputIndex(Packed, TEXT(\"OutGloss\")), Packed);\n"
        "        P->AmbientOcclusion.Connect(FindOutputIndex(Packed, TEXT(\"OutAmbientOcc\")), Packed);\n"
        "    }\n"
        "    else\n"
        "    {\n"
        "        P->BaseColor.Connect(0, G.Program(Source, TEXT(\"SurfaceColor\"), true));\n"
        "        P->Metallic.Connect(0, G.Program(Source, TEXT(\"Metal\"), false));\n"
        "        P->Normal.Connect(0, G.Program(Source, TEXT(\"Slope\"), true));\n"
        "        P->Roughness.Connect(0, G.Program(Source, TEXT(\"Gloss\"), false));\n"
        "        P->AmbientOcclusion.Connect(0, G.Program(Source, TEXT(\"AmbientOcc\"), false));\n"
        "    }\n"
    )
    txt = txt.replace(old_tropics, new_tropics, 1)

    # 6. Patch BuildHandSkin16 (T1 packed outputs)
    old_hand = (
        "    P->BaseColor.Connect(0, G.Program(Source, TEXT(\"SurfaceColor\"), true));\n"
        "    P->Metallic.Connect(0, G.Program(Source, TEXT(\"Metal\"), false));\n"
        "    P->Normal.Connect(0, G.Program(Source, TEXT(\"Slope\"), true));\n"
        "    P->Roughness.Connect(0, G.Program(Source, TEXT(\"Gloss\"), false));\n"
        "    P->AmbientOcclusion.Connect(0, G.Program(Source, TEXT(\"AmbientOcc\"), false));\n"
        "    P->Specular.UseConstant = true;\n"
        "    P->Specular.Constant = 0.44f;\n"
        "    P->Opacity.Connect(0, G.Program(Source, TEXT(\"SubsurfaceOpacity\"), false));\n"
    )
    assert old_hand in txt, "Missing BuildHandSkin16 outputs"
    new_hand = (
        "    P->Specular.UseConstant = true;\n"
        "    P->Specular.Constant = 0.44f;\n"
        "    if (FOceanPerfV16Flags::Get().bPackedCustomOutputs)\n"
        "    {\n"
        "        auto* Packed = G.ProgramPacked(Source, TEXT(\"SurfaceColor\"), true, {\n"
        "            { TEXT(\"OutMetal\"),             TEXT(\"Metal\"),             false },\n"
        "            { TEXT(\"OutSlope\"),             TEXT(\"Slope\"),             true  },\n"
        "            { TEXT(\"OutGloss\"),             TEXT(\"Gloss\"),             false },\n"
        "            { TEXT(\"OutAmbientOcc\"),        TEXT(\"AmbientOcc\"),        false },\n"
        "            { TEXT(\"OutSubsurfaceOpacity\"), TEXT(\"SubsurfaceOpacity\"), false },\n"
        "        });\n"
        "        P->BaseColor.Connect(0, Packed);\n"
        "        P->Metallic.Connect(FindOutputIndex(Packed, TEXT(\"OutMetal\")), Packed);\n"
        "        P->Normal.Connect(FindOutputIndex(Packed, TEXT(\"OutSlope\")), Packed);\n"
        "        P->Roughness.Connect(FindOutputIndex(Packed, TEXT(\"OutGloss\")), Packed);\n"
        "        P->AmbientOcclusion.Connect(FindOutputIndex(Packed, TEXT(\"OutAmbientOcc\")), Packed);\n"
        "        P->Opacity.Connect(FindOutputIndex(Packed, TEXT(\"OutSubsurfaceOpacity\")), Packed);\n"
        "    }\n"
        "    else\n"
        "    {\n"
        "        P->BaseColor.Connect(0, G.Program(Source, TEXT(\"SurfaceColor\"), true));\n"
        "        P->Metallic.Connect(0, G.Program(Source, TEXT(\"Metal\"), false));\n"
        "        P->Normal.Connect(0, G.Program(Source, TEXT(\"Slope\"), true));\n"
        "        P->Roughness.Connect(0, G.Program(Source, TEXT(\"Gloss\"), false));\n"
        "        P->AmbientOcclusion.Connect(0, G.Program(Source, TEXT(\"AmbientOcc\"), false));\n"
        "        P->Opacity.Connect(0, G.Program(Source, TEXT(\"SubsurfaceOpacity\"), false));\n"
        "    }\n"
    )
    txt = txt.replace(old_hand, new_hand, 1)

    # 7. Patch BuildCoast16 (T2b OneSided + T1 packed outputs shared with RVT)
    old_coast_two = (
        "    Mat->PreEditChange(nullptr);\n"
        "    Mat->TwoSided = true;\n"
        "\n"
        "    V16Graph G(Mat);\n"
        "    G.Coords(TEXT(\"Coord\"), 0);\n"
        "    G.Coords(TEXT(\"Attrib\"), 1);\n"
        "    G.Coords(TEXT(\"Region\"), 3);\n"
    )
    assert old_coast_two in txt, "Missing BuildCoast16 TwoSided"
    new_coast_two = (
        "    Mat->PreEditChange(nullptr);\n"
        "    Mat->TwoSided = !FOceanPerfV16Flags::Get().bCoastOneSided;\n"
        "\n"
        "    V16Graph G(Mat);\n"
        "    G.Coords(TEXT(\"Coord\"), 0);\n"
        "    G.Coords(TEXT(\"Attrib\"), 1);\n"
        "    G.Coords(TEXT(\"Region\"), 3);\n"
    )
    txt = txt.replace(old_coast_two, new_coast_two, 1)

    old_coast_out = (
        "    auto* ColExpr = G.Program(Source, TEXT(\"SurfaceColor\"), true);\n"
        "    auto* NormExpr = G.Program(Source, TEXT(\"Slope\"), true);\n"
        "    auto* RoughExpr = G.Program(Source, TEXT(\"Gloss\"), false);\n"
        "    auto* SpecExpr = G.Program(Source, TEXT(\"SpecOut\"), false);\n"
        "    auto* AoExpr = G.Program(Source, TEXT(\"AmbientOcc\"), false);\n"
        "\n"
        "    auto* P = Mat->GetEditorOnlyData();\n"
        "    P->BaseColor.Connect(0, ColExpr);\n"
        "    P->Normal.Connect(0, NormExpr);\n"
        "    P->Roughness.Connect(0, RoughExpr);\n"
        "    P->Specular.Connect(0, SpecExpr);\n"
        "    P->AmbientOcclusion.Connect(0, AoExpr);\n"
        "\n"
        "    // Also output directly to RVT_Terrain_Color & RVT_Terrain_Height so rocks & bamboo on AOceanWorld blend into terrain!\n"
        "    auto* WorldPos = G.Node<UMaterialExpressionWorldPosition>();\n"
        "    WorldPos->WorldPositionShaderOffset = WPT_ExcludeAllShaderOffsets;\n"
        "    auto* HeightZ = CastChecked<UMaterialExpressionCustom>(UMaterialEditingLibrary::CreateMaterialExpression(\n"
        "        Mat, UMaterialExpressionCustom::StaticClass(), -220, 1450));\n"
        "    HeightZ->Description = TEXT(\"WorldZ\");\n"
        "    HeightZ->OutputType = CMOT_Float1;\n"
        "    HeightZ->Code = TEXT(\"return WorldPos.z;\");\n"
        "    HeightZ->Inputs.SetNum(1);\n"
        "    HeightZ->Inputs[0].InputName = TEXT(\"WorldPos\");\n"
        "    HeightZ->Inputs[0].Input.Connect(0, WorldPos);\n"
        "\n"
        "    auto* RvtOut = CastChecked<UMaterialExpressionRuntimeVirtualTextureOutput>(UMaterialEditingLibrary::CreateMaterialExpression(\n"
        "        Mat, UMaterialExpressionRuntimeVirtualTextureOutput::StaticClass(), 180, 720));\n"
        "    RvtOut->BaseColor.Connect(0, ColExpr);\n"
        "    RvtOut->Normal.Connect(0, NormExpr);\n"
        "    RvtOut->Roughness.Connect(0, RoughExpr);\n"
        "    RvtOut->Specular.Connect(0, SpecExpr);\n"
        "    RvtOut->WorldHeight.Connect(0, HeightZ);\n"
    )
    assert old_coast_out in txt, "Missing BuildCoast16 outputs"
    new_coast_out = (
        "    auto* P = Mat->GetEditorOnlyData();\n"
        "    auto* WorldPos = G.Node<UMaterialExpressionWorldPosition>();\n"
        "    WorldPos->WorldPositionShaderOffset = WPT_ExcludeAllShaderOffsets;\n"
        "    auto* HeightZ = CastChecked<UMaterialExpressionCustom>(UMaterialEditingLibrary::CreateMaterialExpression(\n"
        "        Mat, UMaterialExpressionCustom::StaticClass(), -220, 1450));\n"
        "    HeightZ->Description = TEXT(\"WorldZ\");\n"
        "    HeightZ->OutputType = CMOT_Float1;\n"
        "    HeightZ->Code = TEXT(\"return WorldPos.z;\");\n"
        "    HeightZ->Inputs.SetNum(1);\n"
        "    HeightZ->Inputs[0].InputName = TEXT(\"WorldPos\");\n"
        "    HeightZ->Inputs[0].Input.Connect(0, WorldPos);\n"
        "\n"
        "    auto* RvtOut = CastChecked<UMaterialExpressionRuntimeVirtualTextureOutput>(UMaterialEditingLibrary::CreateMaterialExpression(\n"
        "        Mat, UMaterialExpressionRuntimeVirtualTextureOutput::StaticClass(), 180, 720));\n"
        "    if (FOceanPerfV16Flags::Get().bPackedCustomOutputs)\n"
        "    {\n"
        "        auto* Packed = G.ProgramPacked(Source, TEXT(\"SurfaceColor\"), true, {\n"
        "            { TEXT(\"OutSlope\"),      TEXT(\"Slope\"),      true  },\n"
        "            { TEXT(\"OutGloss\"),      TEXT(\"Gloss\"),      false },\n"
        "            { TEXT(\"OutSpecOut\"),    TEXT(\"SpecOut\"),    false },\n"
        "            { TEXT(\"OutAmbientOcc\"), TEXT(\"AmbientOcc\"), false },\n"
        "        });\n"
        "        const int32 IdxSlope = FindOutputIndex(Packed, TEXT(\"OutSlope\"));\n"
        "        const int32 IdxGloss = FindOutputIndex(Packed, TEXT(\"OutGloss\"));\n"
        "        const int32 IdxSpec  = FindOutputIndex(Packed, TEXT(\"OutSpecOut\"));\n"
        "        const int32 IdxAO    = FindOutputIndex(Packed, TEXT(\"OutAmbientOcc\"));\n"
        "        P->BaseColor.Connect(0, Packed);\n"
        "        P->Normal.Connect(IdxSlope, Packed);\n"
        "        P->Roughness.Connect(IdxGloss, Packed);\n"
        "        P->Specular.Connect(IdxSpec, Packed);\n"
        "        P->AmbientOcclusion.Connect(IdxAO, Packed);\n"
        "        RvtOut->BaseColor.Connect(0, Packed);\n"
        "        RvtOut->Normal.Connect(IdxSlope, Packed);\n"
        "        RvtOut->Roughness.Connect(IdxGloss, Packed);\n"
        "        RvtOut->Specular.Connect(IdxSpec, Packed);\n"
        "    }\n"
        "    else\n"
        "    {\n"
        "        auto* ColExpr = G.Program(Source, TEXT(\"SurfaceColor\"), true);\n"
        "        auto* NormExpr = G.Program(Source, TEXT(\"Slope\"), true);\n"
        "        auto* RoughExpr = G.Program(Source, TEXT(\"Gloss\"), false);\n"
        "        auto* SpecExpr = G.Program(Source, TEXT(\"SpecOut\"), false);\n"
        "        auto* AoExpr = G.Program(Source, TEXT(\"AmbientOcc\"), false);\n"
        "        P->BaseColor.Connect(0, ColExpr);\n"
        "        P->Normal.Connect(0, NormExpr);\n"
        "        P->Roughness.Connect(0, RoughExpr);\n"
        "        P->Specular.Connect(0, SpecExpr);\n"
        "        P->AmbientOcclusion.Connect(0, AoExpr);\n"
        "        RvtOut->BaseColor.Connect(0, ColExpr);\n"
        "        RvtOut->Normal.Connect(0, NormExpr);\n"
        "        RvtOut->Roughness.Connect(0, RoughExpr);\n"
        "        RvtOut->Specular.Connect(0, SpecExpr);\n"
        "    }\n"
        "    RvtOut->WorldHeight.Connect(0, HeightZ);\n"
    )
    txt = txt.replace(old_coast_out, new_coast_out, 1)

    # 8. Patch BuildLandscapeRVT (T1 packed outputs)
    old_land_out = (
        "    auto* ColExpr = G.Program(Source, TEXT(\"SurfaceColor\"), true);\n"
        "    auto* NormExpr = G.Program(Source, TEXT(\"Slope\"), true);\n"
        "    auto* RoughExpr = G.Program(Source, TEXT(\"Gloss\"), false);\n"
        "    auto* SpecExpr = G.Program(Source, TEXT(\"SpecOut\"), false);\n"
        "    auto* AoExpr = G.Program(Source, TEXT(\"AmbientOcc\"), false);\n"
        "\n"
        "    auto* P = Mat->GetEditorOnlyData();\n"
        "    P->BaseColor.Connect(0, ColExpr);\n"
        "    P->Normal.Connect(0, NormExpr);\n"
        "    P->Roughness.Connect(0, RoughExpr);\n"
        "    P->Specular.Connect(0, SpecExpr);\n"
        "    P->AmbientOcclusion.Connect(0, AoExpr);\n"
        "\n"
        "    auto* HeightZ = CastChecked<UMaterialExpressionCustom>(UMaterialEditingLibrary::CreateMaterialExpression(\n"
        "        Mat, UMaterialExpressionCustom::StaticClass(), -220, 1450));\n"
        "    HeightZ->Description = TEXT(\"WorldZ\");\n"
        "    HeightZ->OutputType = CMOT_Float1;\n"
        "    HeightZ->Code = TEXT(\"return WorldPos.z;\");\n"
        "    HeightZ->Inputs.SetNum(1);\n"
        "    HeightZ->Inputs[0].InputName = TEXT(\"WorldPos\");\n"
        "    HeightZ->Inputs[0].Input.Connect(0, WorldPos);\n"
        "\n"
        "    auto* RvtOut = CastChecked<UMaterialExpressionRuntimeVirtualTextureOutput>(UMaterialEditingLibrary::CreateMaterialExpression(\n"
        "        Mat, UMaterialExpressionRuntimeVirtualTextureOutput::StaticClass(), 180, 720));\n"
        "    RvtOut->BaseColor.Connect(0, ColExpr);\n"
        "    RvtOut->Normal.Connect(0, NormExpr);\n"
        "    RvtOut->Roughness.Connect(0, RoughExpr);\n"
        "    RvtOut->Specular.Connect(0, SpecExpr);\n"
        "    RvtOut->WorldHeight.Connect(0, HeightZ);\n"
    )
    assert old_land_out in txt, "Missing BuildLandscapeRVT outputs"
    new_land_out = (
        "    auto* P = Mat->GetEditorOnlyData();\n"
        "    auto* HeightZ = CastChecked<UMaterialExpressionCustom>(UMaterialEditingLibrary::CreateMaterialExpression(\n"
        "        Mat, UMaterialExpressionCustom::StaticClass(), -220, 1450));\n"
        "    HeightZ->Description = TEXT(\"WorldZ\");\n"
        "    HeightZ->OutputType = CMOT_Float1;\n"
        "    HeightZ->Code = TEXT(\"return WorldPos.z;\");\n"
        "    HeightZ->Inputs.SetNum(1);\n"
        "    HeightZ->Inputs[0].InputName = TEXT(\"WorldPos\");\n"
        "    HeightZ->Inputs[0].Input.Connect(0, WorldPos);\n"
        "\n"
        "    auto* RvtOut = CastChecked<UMaterialExpressionRuntimeVirtualTextureOutput>(UMaterialEditingLibrary::CreateMaterialExpression(\n"
        "        Mat, UMaterialExpressionRuntimeVirtualTextureOutput::StaticClass(), 180, 720));\n"
        "    if (FOceanPerfV16Flags::Get().bPackedCustomOutputs)\n"
        "    {\n"
        "        auto* Packed = G.ProgramPacked(Source, TEXT(\"SurfaceColor\"), true, {\n"
        "            { TEXT(\"OutSlope\"),      TEXT(\"Slope\"),      true  },\n"
        "            { TEXT(\"OutGloss\"),      TEXT(\"Gloss\"),      false },\n"
        "            { TEXT(\"OutSpecOut\"),    TEXT(\"SpecOut\"),    false },\n"
        "            { TEXT(\"OutAmbientOcc\"), TEXT(\"AmbientOcc\"), false },\n"
        "        });\n"
        "        const int32 IdxSlope = FindOutputIndex(Packed, TEXT(\"OutSlope\"));\n"
        "        const int32 IdxGloss = FindOutputIndex(Packed, TEXT(\"OutGloss\"));\n"
        "        const int32 IdxSpec  = FindOutputIndex(Packed, TEXT(\"OutSpecOut\"));\n"
        "        const int32 IdxAO    = FindOutputIndex(Packed, TEXT(\"OutAmbientOcc\"));\n"
        "        P->BaseColor.Connect(0, Packed);\n"
        "        P->Normal.Connect(IdxSlope, Packed);\n"
        "        P->Roughness.Connect(IdxGloss, Packed);\n"
        "        P->Specular.Connect(IdxSpec, Packed);\n"
        "        P->AmbientOcclusion.Connect(IdxAO, Packed);\n"
        "        RvtOut->BaseColor.Connect(0, Packed);\n"
        "        RvtOut->Normal.Connect(IdxSlope, Packed);\n"
        "        RvtOut->Roughness.Connect(IdxGloss, Packed);\n"
        "        RvtOut->Specular.Connect(IdxSpec, Packed);\n"
        "    }\n"
        "    else\n"
        "    {\n"
        "        auto* ColExpr = G.Program(Source, TEXT(\"SurfaceColor\"), true);\n"
        "        auto* NormExpr = G.Program(Source, TEXT(\"Slope\"), true);\n"
        "        auto* RoughExpr = G.Program(Source, TEXT(\"Gloss\"), false);\n"
        "        auto* SpecExpr = G.Program(Source, TEXT(\"SpecOut\"), false);\n"
        "        auto* AoExpr = G.Program(Source, TEXT(\"AmbientOcc\"), false);\n"
        "        P->BaseColor.Connect(0, ColExpr);\n"
        "        P->Normal.Connect(0, NormExpr);\n"
        "        P->Roughness.Connect(0, RoughExpr);\n"
        "        P->Specular.Connect(0, SpecExpr);\n"
        "        P->AmbientOcclusion.Connect(0, AoExpr);\n"
        "        RvtOut->BaseColor.Connect(0, ColExpr);\n"
        "        RvtOut->Normal.Connect(0, NormExpr);\n"
        "        RvtOut->Roughness.Connect(0, RoughExpr);\n"
        "        RvtOut->Specular.Connect(0, SpecExpr);\n"
        "    }\n"
        "    RvtOut->WorldHeight.Connect(0, HeightZ);\n"
    )
    txt = txt.replace(old_land_out, new_land_out, 1)

    # 9. Patch BuildWaterOrFlow16 (T1 packed outputs)
    old_water_out = (
        "    P->BaseColor.Connect(0, G.Program(Source, TEXT(\"SurfaceColor\"), true));\n"
        "    P->Normal.Connect(0, G.Program(Source, TEXT(\"Slope\"), true));\n"
        "    P->Roughness.Connect(0, G.Program(Source, TEXT(\"Gloss\"), false));\n"
        "    P->Specular.UseConstant = true;\n"
        "    P->Specular.Constant = 0.255f; // IOR 1.333 for water\n"
        "    P->Opacity.Connect(0, G.Program(Source, TEXT(\"Alpha\"), false));\n"
        "    if (!bIsWater)\n"
        "    {\n"
        "        P->EmissiveColor.Connect(0, G.Program(Source, TEXT(\"Glow\"), true));\n"
        "    }\n"
    )
    assert old_water_out in txt, "Missing BuildWaterOrFlow16 outputs"
    new_water_out = (
        "    P->Specular.UseConstant = true;\n"
        "    P->Specular.Constant = 0.255f; // IOR 1.333 for water\n"
        "    if (FOceanPerfV16Flags::Get().bPackedCustomOutputs)\n"
        "    {\n"
        "        TArray<V16Graph::FPackedPin> Pins = {\n"
        "            { TEXT(\"OutSlope\"), TEXT(\"Slope\"), true  },\n"
        "            { TEXT(\"OutGloss\"), TEXT(\"Gloss\"), false },\n"
        "            { TEXT(\"OutAlpha\"), TEXT(\"Alpha\"), false },\n"
        "        };\n"
        "        if (!bIsWater) Pins.Add({ TEXT(\"OutGlow\"), TEXT(\"Glow\"), true });\n"
        "        auto* Packed = G.ProgramPacked(Source, TEXT(\"SurfaceColor\"), true, Pins);\n"
        "        P->BaseColor.Connect(0, Packed);\n"
        "        P->Normal.Connect(FindOutputIndex(Packed, TEXT(\"OutSlope\")), Packed);\n"
        "        P->Roughness.Connect(FindOutputIndex(Packed, TEXT(\"OutGloss\")), Packed);\n"
        "        P->Opacity.Connect(FindOutputIndex(Packed, TEXT(\"OutAlpha\")), Packed);\n"
        "        if (!bIsWater)\n"
        "        {\n"
        "            P->EmissiveColor.Connect(FindOutputIndex(Packed, TEXT(\"OutGlow\")), Packed);\n"
        "        }\n"
        "    }\n"
        "    else\n"
        "    {\n"
        "        P->BaseColor.Connect(0, G.Program(Source, TEXT(\"SurfaceColor\"), true));\n"
        "        P->Normal.Connect(0, G.Program(Source, TEXT(\"Slope\"), true));\n"
        "        P->Roughness.Connect(0, G.Program(Source, TEXT(\"Gloss\"), false));\n"
        "        P->Opacity.Connect(0, G.Program(Source, TEXT(\"Alpha\"), false));\n"
        "        if (!bIsWater)\n"
        "        {\n"
        "            P->EmissiveColor.Connect(0, G.Program(Source, TEXT(\"Glow\"), true));\n"
        "        }\n"
        "    }\n"
    )
    txt = txt.replace(old_water_out, new_water_out, 1)

    # 10. Patch BuildVolumetricCloud16 (T1: NormAlt-only 1-line Albedo node)
    old_cloud_out = (
        "    auto* AlbedoExpr = G.Program(Source, TEXT(\"Albedo\"), true);\n"
        "    auto* ExtExpr = G.Program(Source, TEXT(\"float3(Extinction, Extinction, Extinction)\"), true);\n"
    )
    assert old_cloud_out in txt, "Missing BuildVolumetricCloud16 outputs"
    new_cloud_out = (
        "    UMaterialExpressionCustom* AlbedoExpr = nullptr;\n"
        "    if (FOceanPerfV16Flags::Get().bPackedCustomOutputs)\n"
        "    {\n"
        "        static const TSet<FString> AltOnlyKeys = { TEXT(\"NormAlt\") };\n"
        "        const FString AlbedoOnlyCode = TEXT(\"float h = saturate(NormAlt);\\nfloat3 Albedo = lerp(float3(0.90, 0.92, 0.96), float3(0.99, 0.995, 1.0), smoothstep(0.04, 0.55, h));\\n\");\n"
        "        AlbedoExpr = G.Program(AlbedoOnlyCode, TEXT(\"Albedo\"), true, false, &AltOnlyKeys);\n"
        "    }\n"
        "    else\n"
        "    {\n"
        "        AlbedoExpr = G.Program(Source, TEXT(\"Albedo\"), true);\n"
        "    }\n"
        "    auto* ExtExpr = G.Program(Source, TEXT(\"float3(Extinction, Extinction, Extinction)\"), true);\n"
    )
    txt = txt.replace(old_cloud_out, new_cloud_out, 1)

    return txt


def main():
    cpp_src = ROOT / "Source/OceanSurvivalEditor/OceanPhotorealisticAssets.cpp"
    old_cpp = cpp_src.read_text(encoding="utf-8")
    new_cpp = transform_ocean_photorealistic_assets(old_cpp)

    cpp_patch = make_unified_diff(
        "Source/OceanSurvivalEditor/OceanPhotorealisticAssets.cpp",
        old_cpp.replace("\r\n", "\n"),
        new_cpp,
    )
    (PATCH_DIR / "OceanPhotorealisticAssets_PerfFab.patch").write_text(cpp_patch, encoding="utf-8", newline="\n")

    shd_patch = build_v16_shaders_patch()
    (PATCH_DIR / "V16Shaders_PerfFab.patch").write_text(shd_patch, encoding="utf-8", newline="\n")

    print(f"Wrote OceanPhotorealisticAssets_PerfFab.patch ({len(cpp_patch)} bytes)")
    print(f"Wrote V16Shaders_PerfFab.patch ({len(shd_patch)} bytes)")


if __name__ == "__main__":
    main()
