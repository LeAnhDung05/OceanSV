#include "IslandMaterials.h"
#include "OceanSurvival/Visuals/Grove.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/StaticMesh.h"
#include "Engine/SubsurfaceProfile.h"
#include "Engine/Texture2D.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "MaterialEditingLibrary.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionCameraVectorWS.h"
#include "Materials/MaterialExpressionCloudLayer.h"
#include "Materials/MaterialExpressionCollectionParameter.h"
#include "Materials/MaterialExpressionCustom.h"
#include "Materials/MaterialExpressionFunctionInput.h"
#include "Materials/MaterialExpressionFunctionOutput.h"
#include "Materials/MaterialExpressionPerInstanceCustomData.h"
#include "Materials/MaterialExpressionPerInstanceRandom.h"
#include "Materials/MaterialExpressionPixelDepth.h"
#include "Materials/MaterialExpressionRuntimeVirtualTextureOutput.h"
#include "Materials/MaterialExpressionRuntimeVirtualTextureSample.h"
#include "Materials/MaterialExpressionScalarParameter.h"
#include "Materials/MaterialExpressionSceneDepth.h"
#include "Materials/MaterialExpressionShadowReplace.h"
#include "Materials/MaterialExpressionTextureCoordinate.h"
#include "Materials/MaterialExpressionTextureObject.h"
#include "Materials/MaterialExpressionTextureSample.h"
#include "Materials/MaterialExpressionTwoSidedSign.h"
#include "Materials/MaterialExpressionVertexColor.h"
#include "Materials/MaterialExpressionVertexNormalWS.h"
#include "Materials/MaterialExpressionVolumetricAdvancedMaterialOutput.h"
#include "Materials/MaterialExpressionWorldPosition.h"
#include "Materials/MaterialFunction.h"
#include "Materials/MaterialParameterCollection.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"
#include "UObject/UnrealType.h"
#include "VT/RuntimeVirtualTexture.h"

namespace photoreal
{
const FString Root = TEXT("/Game/OceanMaterials/");

FString AssetFile(const FString& Name)
{
    return FPackageName::LongPackageNameToFilename(Root + Name, FPackageName::GetAssetPackageExtension());
}

FString AssetObjectPath(const FString& Name)
{
    return Root + Name + TEXT(".") + Name;
}

bool SaveAsset(UObject* Object)
{
    Object->PostEditChange();
    FAssetRegistryModule::AssetCreated(Object);
    UPackage* Package = Object->GetOutermost();
    Package->MarkPackageDirty();
    FSavePackageArgs Options;
    Options.TopLevelFlags = RF_Public | RF_Standalone;
    Options.SaveFlags = SAVE_NoError;
    return UPackage::SavePackage(Package, Object, *AssetFile(Object->GetName()), Options);
}

int32 FindOutputIndex(UMaterialExpression* Expr, FName PinName)
{
    if (!Expr) return 0;
    const TArray<FExpressionOutput>& Outputs = Expr->GetOutputs();
    for (int32 I = 0; I < Outputs.Num(); ++I)
    {
        if (Outputs[I].OutputName == PinName) return I;
    }
    FString Names;
    for (int32 I = 0; I < Outputs.Num(); ++I)
        Names += FString::Printf(TEXT("[%d:%s] "), I, *Outputs[I].OutputName.ToString());
    UE_LOG(LogTemp, Warning, TEXT("OceanV16: output pin '%s' not found on %s (available: %s)"),
        *PinName.ToString(), *Expr->GetName(), *Names);
    return 0;
}

bool ReadV16Shader(const FString& Name, FString& Text)
{
    const FString Path = FPaths::ProjectDir() / TEXT("Source/OceanSurvivalEditor/Shading/V16") / (Name + TEXT(".hlsl"));
    return FFileHelper::LoadFileToString(Text, *Path);
}

bool ReadV15Shader(const FString& Name, FString& Text)
{
    const FString Path = FPaths::ProjectDir() / TEXT("Source/OceanSurvivalEditor/Shading") / (Name + TEXT(".hlsl"));
    return FFileHelper::LoadFileToString(Text, *Path);
}

UTexture2D* LoadMatTexture(const FString& Name)
{
    return LoadObject<UTexture2D>(nullptr, *AssetObjectPath(Name));
}

UMaterialParameterCollection* CreateMPC_GlobalWind(bool bForceRebuild)
{
    const FString Name = TEXT("MPC_GlobalWind");
    if (!bForceRebuild && FPaths::FileExists(AssetFile(Name)))
        return LoadObject<UMaterialParameterCollection>(nullptr, *AssetObjectPath(Name));

    UPackage* Pkg = CreatePackage(*(Root + Name));
    auto* MPC = NewObject<UMaterialParameterCollection>(Pkg, *Name, RF_Public | RF_Standalone | RF_Transactional);
    MPC->PreEditChange(nullptr);

    auto AddVec = [MPC](FName ParamName, const FLinearColor& Default)
    {
        FCollectionVectorParameter& P = MPC->VectorParameters.AddDefaulted_GetRef();
        P.ParameterName = ParamName;
        P.DefaultValue = Default;
    };
    auto AddScalar = [MPC](FName ParamName, float Default)
    {
        FCollectionScalarParameter& P = MPC->ScalarParameters.AddDefaulted_GetRef();
        P.ParameterName = ParamName;
        P.DefaultValue = Default;
    };

    AddVec(TEXT("GlobalWindVector"), FLinearColor(0.8f, 0.2f, 0.25f, 0.0f));
    AddVec(TEXT("SunDirection"), FLinearColor(0.5f, 0.4f, 0.5f, 1.0f));
    AddScalar(TEXT("OceanTime"), 0.0f);
    AddScalar(TEXT("Gale"), 0.25f);
    AddScalar(TEXT("Moisture"), 0.0f);
    AddScalar(TEXT("Cloudiness"), 0.35f);
    AddScalar(TEXT("Daylight"), 1.0f);
    AddScalar(TEXT("BreezeScale"), 1.0f);

    return SaveAsset(MPC) ? MPC : nullptr;
}

UMaterialParameterCollection* CreateMPC_PlayerInteraction(bool bForceRebuild)
{
    const FString Name = TEXT("MPC_PlayerInteraction");
    if (!bForceRebuild && FPaths::FileExists(AssetFile(Name)))
        return LoadObject<UMaterialParameterCollection>(nullptr, *AssetObjectPath(Name));

    UPackage* Pkg = CreatePackage(*(Root + Name));
    auto* MPC = NewObject<UMaterialParameterCollection>(Pkg, *Name, RF_Public | RF_Standalone | RF_Transactional);
    MPC->PreEditChange(nullptr);

    FCollectionVectorParameter& Loc = MPC->VectorParameters.AddDefaulted_GetRef();
    Loc.ParameterName = TEXT("PlayerLocation");
    Loc.DefaultValue = FLinearColor(0.0f, 0.0f, -99999.0f, 0.0f);

    auto AddScalar = [MPC](FName ParamName, float Default)
    {
        FCollectionScalarParameter& P = MPC->ScalarParameters.AddDefaulted_GetRef();
        P.ParameterName = ParamName;
        P.DefaultValue = Default;
    };
    AddScalar(TEXT("BendRadius"), 85.0f);
    AddScalar(TEXT("BendStrength"), 35.0f);
    AddScalar(TEXT("BendDown"), 15.0f);

    return SaveAsset(MPC) ? MPC : nullptr;
}

USubsurfaceProfile* CreateSSP_HumanSkin(bool bForceRebuild)
{
    const FString Name = TEXT("SSP_HumanSkin");
    if (!bForceRebuild && FPaths::FileExists(AssetFile(Name)))
        return LoadObject<USubsurfaceProfile>(nullptr, *AssetObjectPath(Name));

    UPackage* Pkg = CreatePackage(*(Root + Name));
    auto* SSP = NewObject<USubsurfaceProfile>(Pkg, *Name, RF_Public | RF_Standalone | RF_Transactional);
    SSP->PreEditChange(nullptr);

    FSubsurfaceProfileStruct& S = SSP->Settings;
    S.bEnableBurley = true;
    S.bEnableMeanFreePath = true;
    S.Implementation = ESubsurfaceImplementationTechniqueHint::SIH_AFIS;
    S.SurfaceAlbedo = FLinearColor(0.82f, 0.54f, 0.40f);
    S.MeanFreePathColor = FLinearColor(1.0f, 0.28f, 0.15f);
    S.MeanFreePathDistance = 1.65f;
    S.WorldUnitScale = 0.12f;
    S.Tint = FLinearColor(1.0f, 0.96f, 0.92f);
    S.TransmissionTintColor = FLinearColor(1.0f, 0.40f, 0.22f);
    S.BoundaryColorBleed = FLinearColor(0.95f, 0.72f, 0.62f);
    S.ScatterRadius = 1.4f;
    S.SubsurfaceColor = FLinearColor(0.48f, 0.36f, 0.25f);
    S.FalloffColor = FLinearColor(1.0f, 0.34f, 0.22f);
    S.Roughness0 = 0.68f;
    S.Roughness1 = 1.15f;
    S.LobeMix = 0.80f;
    S.ScatteringDistribution = 0.92f;
    S.IOR = 1.44f;

    return SaveAsset(SSP) ? SSP : nullptr;
}

URuntimeVirtualTexture* CreateRVT(const FString& Name, ERuntimeVirtualTextureMaterialType Type, bool bForceRebuild)
{
    if (!bForceRebuild && FPaths::FileExists(AssetFile(Name)))
        return LoadObject<URuntimeVirtualTexture>(nullptr, *AssetObjectPath(Name));

    UPackage* Pkg = CreatePackage(*(Root + Name));
    auto* RVT = NewObject<URuntimeVirtualTexture>(Pkg, *Name, RF_Public | RF_Standalone | RF_Transactional);
    RVT->PreEditChange(nullptr);

    if (auto* Prop = FindFProperty<FEnumProperty>(URuntimeVirtualTexture::StaticClass(), TEXT("MaterialType")))
    {
        Prop->GetUnderlyingProperty()->SetIntPropertyValue(Prop->ContainerPtrToValuePtr<void>(RVT), static_cast<int64>(Type));
    }
    if (auto* Prop = FindFProperty<FIntProperty>(URuntimeVirtualTexture::StaticClass(), TEXT("TileCount")))
        Prop->SetPropertyValue_InContainer(RVT, 8);
    if (auto* Prop = FindFProperty<FIntProperty>(URuntimeVirtualTexture::StaticClass(), TEXT("TileSize")))
        Prop->SetPropertyValue_InContainer(RVT, 2);
    if (auto* Prop = FindFProperty<FIntProperty>(URuntimeVirtualTexture::StaticClass(), TEXT("TileBorderSize")))
        Prop->SetPropertyValue_InContainer(RVT, 2);
    if (auto* Prop = FindFProperty<FBoolProperty>(URuntimeVirtualTexture::StaticClass(), TEXT("bCompressTextures")))
        Prop->SetPropertyValue_InContainer(RVT, Type != ERuntimeVirtualTextureMaterialType::WorldHeight);

    return SaveAsset(RVT) ? RVT : nullptr;
}

bool SharpenAlphaTextures()
{
    for (const TCHAR* TexName : { TEXT("T_fern_02_alpha_2k"), TEXT("T_grass_medium_02_alpha_2k") })
    {
        UTexture2D* Tex = LoadMatTexture(TexName);
        if (!Tex) continue;
        if (Tex->MipGenSettings != TMGS_Sharpen4)
        {
            Tex->PreEditChange(nullptr);
            Tex->MipGenSettings = TMGS_Sharpen4;
            if (!SaveAsset(Tex)) return false;
            UE_LOG(LogTemp, Display, TEXT("OceanV16: updated %s MipGenSettings -> TMGS_Sharpen4"), TexName);
        }
    }
    return true;
}

UTexture2D* ImportSurfacePng(const FString& AssetName, const FString& PngFileName, int32 Channel, bool bClamp, bool bSharpenAlpha, bool bForceRebuild)
{
    if (!bForceRebuild && FPaths::FileExists(AssetFile(AssetName)))
        return LoadMatTexture(AssetName);

    FImage Image;
    const FString Filename = AssetName.StartsWith(TEXT("T_N1_"))
        ? FPaths::ProjectSavedDir() / TEXT("N1") / PngFileName
        : FPaths::ProjectContentDir() / TEXT("Art/Surfaces") / PngFileName;
    if (!FImageUtils::LoadImage(*Filename, Image))
    {
        UE_LOG(LogTemp, Error, TEXT("OceanV19: failed to load botanical leaf PNG %s"), *Filename);
        return nullptr;
    }

    FImage BGRA;
    const EGammaSpace Gamma = (Channel == 0) ? EGammaSpace::sRGB : EGammaSpace::Linear;
    if (Image.Format == ERawImageFormat::BGRA8)
    {
        BGRA = MoveTemp(Image);
    }
    else
    {
        Image.CopyTo(BGRA, ERawImageFormat::BGRA8, Gamma);
    }

    auto* Map = NewObject<UTexture2D>(CreatePackage(*(Root + AssetName)), *AssetName, RF_Public | RF_Standalone);
    Map->PreEditChange(nullptr);
    Map->Source.Init(BGRA.SizeX, BGRA.SizeY, 1, 1, TSF_BGRA8, BGRA.RawData.GetData());
    Map->SRGB = (Channel == 0);
    Map->CompressionSettings = (Channel == 0) ? TC_Default : (Channel == 1 ? TC_Normalmap : TC_Masks);
    Map->AddressX = bClamp ? TA_Clamp : TA_Wrap;
    Map->AddressY = bClamp ? TA_Clamp : TA_Wrap;
    if (bSharpenAlpha) Map->MipGenSettings = TMGS_Sharpen4;
    if (!SaveAsset(Map)) return nullptr;
    UE_LOG(LogTemp, Display, TEXT("OceanV19: imported 2K botanical leaf texture %s (%dx%d)"), *AssetName, BGRA.SizeX, BGRA.SizeY);
    return Map;
}

bool PrepareLeafTextures19(bool bForceRebuild)
{
    return ImportSurfacePng(TEXT("T_TropicalLeaf19_diff_2k"), TEXT("TropicalLeaf19_diff.png"), 0, true, false, bForceRebuild) != nullptr
        && ImportSurfacePng(TEXT("T_TropicalLeaf19_nor_2k"),  TEXT("TropicalLeaf19_nor.png"),  1, true, false, bForceRebuild) != nullptr
        && ImportSurfacePng(TEXT("T_TropicalLeaf19_mask_2k"), TEXT("TropicalLeaf19_mask.png"), 2, true, true,  bForceRebuild) != nullptr
        && ImportSurfacePng(TEXT("T_CanopySpray19_diff_2k"),  TEXT("CanopySpray19_diff.png"),  0, true, false, bForceRebuild) != nullptr
        && ImportSurfacePng(TEXT("T_CanopySpray19_nor_2k"),   TEXT("CanopySpray19_nor.png"),   1, true, false, bForceRebuild) != nullptr
        && ImportSurfacePng(TEXT("T_CanopySpray19_mask_2k"),  TEXT("CanopySpray19_mask.png"),  2, true, true,  bForceRebuild) != nullptr;
}

// Reusable Material Function MF_RVT_GroundBlend (Spec 4.5)
bool CreateMF_RVT_GroundBlend(URuntimeVirtualTexture* RVTColor, URuntimeVirtualTexture* RVTHeight, bool bForceRebuild)
{
    const FString Name = TEXT("MF_RVT_GroundBlend");
    if (!bForceRebuild && FPaths::FileExists(AssetFile(Name)))
        return LoadObject<UMaterialFunction>(nullptr, *AssetObjectPath(Name)) != nullptr;

    UPackage* Pkg = CreatePackage(*(Root + Name));
    auto* Func = NewObject<UMaterialFunction>(Pkg, *Name, RF_Public | RF_Standalone | RF_Transactional);
    Func->PreEditChange(nullptr);
    Func->Description = TEXT("Blends mesh base seamlessly into RVT terrain Color/Height with noisy height breakup and world-normal top moss.");
    Func->bExposeToLibrary = true;

    auto AddNode = [Func](UClass* Cls, int32 X, int32 Y) -> UMaterialExpression*
    {
        return UMaterialEditingLibrary::CreateMaterialExpressionInFunction(Func, Cls, X, Y);
    };

    auto* InColor = CastChecked<UMaterialExpressionFunctionInput>(AddNode(UMaterialExpressionFunctionInput::StaticClass(), -1000, -240));
    InColor->InputName = TEXT("BaseColor");
    InColor->InputType = FunctionInput_Vector3;
    InColor->PreviewValue = FVector4f(0.25f, 0.25f, 0.25f, 1.f);
    InColor->bUsePreviewValueAsDefault = true;

    auto* InRough = CastChecked<UMaterialExpressionFunctionInput>(AddNode(UMaterialExpressionFunctionInput::StaticClass(), -1000, -40));
    InRough->InputName = TEXT("BaseRoughness");
    InRough->InputType = FunctionInput_Scalar;
    InRough->PreviewValue = FVector4f(0.6f, 0.f, 0.f, 0.f);
    InRough->bUsePreviewValueAsDefault = true;

    auto* InHeight = CastChecked<UMaterialExpressionFunctionInput>(AddNode(UMaterialExpressionFunctionInput::StaticClass(), -1000, 140));
    InHeight->InputName = TEXT("BlendHeight");
    InHeight->InputType = FunctionInput_Scalar;
    InHeight->PreviewValue = FVector4f(25.f, 0.f, 0.f, 0.f);
    InHeight->bUsePreviewValueAsDefault = true;

    auto* WorldPos = CastChecked<UMaterialExpressionWorldPosition>(AddNode(UMaterialExpressionWorldPosition::StaticClass(), -1000, 340));
    WorldPos->WorldPositionShaderOffset = WPT_ExcludeAllShaderOffsets;

    auto* RvtColSample = CastChecked<UMaterialExpressionRuntimeVirtualTextureSample>(AddNode(UMaterialExpressionRuntimeVirtualTextureSample::StaticClass(), -700, 320));
    RvtColSample->VirtualTexture = RVTColor;
    RvtColSample->InitVirtualTextureDependentSettings();
    RvtColSample->PostEditChange();

    auto* RvtHgtSample = CastChecked<UMaterialExpressionRuntimeVirtualTextureSample>(AddNode(UMaterialExpressionRuntimeVirtualTextureSample::StaticClass(), -700, 620));
    RvtHgtSample->VirtualTexture = RVTHeight;
    RvtHgtSample->InitVirtualTextureDependentSettings();
    RvtHgtSample->PostEditChange();

    auto MakeCustom = [&](const FString& Desc, const FString& Code, ECustomMaterialOutputType OutType, int32 Y)
    {
        auto* C = CastChecked<UMaterialExpressionCustom>(AddNode(UMaterialExpressionCustom::StaticClass(), -220, Y));
        C->Description = Desc;
        C->OutputType = OutType;
        C->Code = Code;
        C->Inputs.Reset();
        auto WireIn = [C](FName Key, UMaterialExpression* Expr, int32 OutIdx = 0)
        {
            auto& I = C->Inputs.AddDefaulted_GetRef();
            I.InputName = Key;
            I.Input.Connect(OutIdx, Expr);
        };
        WireIn(TEXT("BaseColor"), InColor);
        WireIn(TEXT("BaseRoughness"), InRough);
        WireIn(TEXT("BlendHeight"), InHeight);
        WireIn(TEXT("WorldCM"), WorldPos);
        WireIn(TEXT("RvtColor"), RvtColSample, FindOutputIndex(RvtColSample, TEXT("BaseColor")));
        WireIn(TEXT("RvtRough"), RvtColSample, FindOutputIndex(RvtColSample, TEXT("Roughness")));
        WireIn(TEXT("RvtHeight"), RvtHgtSample, FindOutputIndex(RvtHgtSample, TEXT("WorldHeight")));
        return C;
    };

    const FString Common =
        TEXT("float hAbove = WorldCM.z - RvtHeight;\n")
        TEXT("float n = 0.5 * sin(WorldCM.x * 0.047 + sin(WorldCM.y * 0.039)) + 0.5 * cos(WorldCM.y * 0.083 - WorldCM.x * 0.061);\n")
        TEXT("float mask = pow(saturate((hAbove + n * 8.0) / max(1.0, BlendHeight)), 1.5);\n")
        TEXT("float valid = step(0.002, dot(RvtColor, float3(1,1,1))) * step(-120.0, hAbove) * step(hAbove, BlendHeight * 4.0);\n")
        TEXT("float useRvt = (1.0 - mask) * valid;\n");

    auto* OutColExpr = MakeCustom(TEXT("BlendedColor"), Common + TEXT("return lerp(BaseColor, RvtColor, useRvt * 0.88);"), CMOT_Float3, -180);
    auto* OutRoughExpr = MakeCustom(TEXT("BlendedRoughness"), Common + TEXT("return lerp(BaseRoughness, clamp(RvtRough, 0.35, 0.92), useRvt * 0.85);"), CMOT_Float1, 140);
    auto* OutMaskExpr = MakeCustom(TEXT("GroundMask"), Common + TEXT("return useRvt;"), CMOT_Float1, 440);

    auto* OutCol = CastChecked<UMaterialExpressionFunctionOutput>(AddNode(UMaterialExpressionFunctionOutput::StaticClass(), 260, -180));
    OutCol->OutputName = TEXT("BlendedColor");
    OutCol->A.Connect(0, OutColExpr);

    auto* OutRough = CastChecked<UMaterialExpressionFunctionOutput>(AddNode(UMaterialExpressionFunctionOutput::StaticClass(), 260, 140));
    OutRough->OutputName = TEXT("BlendedRoughness");
    OutRough->A.Connect(0, OutRoughExpr);

    auto* OutMask = CastChecked<UMaterialExpressionFunctionOutput>(AddNode(UMaterialExpressionFunctionOutput::StaticClass(), 260, 440));
    OutMask->OutputName = TEXT("GroundMask");
    OutMask->A.Connect(0, OutMaskExpr);

    return SaveAsset(Func);
}

struct V16Graph
{
    UMaterial* Mat;
    struct FLink { FString Key; UMaterialExpression* Expr; int32 OutputIndex; };
    TArray<FLink> Links;
    int32 Row = 0;
    int32 Output = 0;

    explicit V16Graph(UMaterial* In) : Mat(In) {}

    template<class T> T* Node()
    {
        return CastChecked<T>(UMaterialEditingLibrary::CreateMaterialExpression(Mat, T::StaticClass(), -1280, Row++ * 210));
    }

    void Bind(const FString& Key, UMaterialExpression* Expression, int32 OutIdx = 0)
    {
        Links.Add({ Key, Expression, OutIdx });
    }

    void Coords(const TCHAR* Key, int32 Index)
    {
        auto* Input = Node<UMaterialExpressionTextureCoordinate>();
        Input->CoordinateIndex = Index;
        Bind(Key, Input);
    }

    void Parameter(const TCHAR* Key, const TCHAR* ParameterName, float Initial = 0.f)
    {
        auto* Input = Node<UMaterialExpressionScalarParameter>();
        Input->ParameterName = FName(ParameterName);
        Input->DefaultValue = Initial;
        Bind(Key, Input);
    }

    void MPCParam(const TCHAR* Key, UMaterialParameterCollection* MPC, FName ParamName)
    {
        auto* Input = Node<UMaterialExpressionCollectionParameter>();
        Input->Collection = MPC;
        Input->ParameterName = ParamName;
        Input->ParameterId = MPC->GetParameterId(ParamName);
        Bind(Key, Input);
    }

    bool TextureSet(const FString& Key, const FString& Prefix, bool HiRes = false, bool Cutout = false, UMaterialExpression* OverrideUV = nullptr)
    {
        const TCHAR* Layers[] = { TEXT("diff"), TEXT("nor_dx"), TEXT("rough"), TEXT("alpha") };
        const TCHAR* Titles[] = { TEXT("Tint"), TEXT("Bump"), TEXT("Rough"), TEXT("Mask") };
        for (int32 I = 0; I < (Cutout ? 4 : 3); ++I)
        {
            const FString TexName = TEXT("T_") + Prefix + TEXT("_") + Layers[I] + (HiRes ? TEXT("_2k") : TEXT("_1k"));
            UTexture2D* Map = LoadMatTexture(TexName);
            if (!Map)
            {
                UE_LOG(LogTemp, Error, TEXT("OceanV16: missing texture %s (run PrepareIslandMaterials first)"), *TexName);
                return false;
            }
            auto* Input = Node<UMaterialExpressionTextureSample>();
            Input->Texture = Map;
            if (OverrideUV)
            {
                Input->Coordinates.Connect(0, OverrideUV);
            }
            else if (Key == TEXT("Rock"))
            {
                auto* CliffUV = Node<UMaterialExpressionTextureCoordinate>();
                CliffUV->CoordinateIndex = 2;
                Input->Coordinates.Connect(0, CliffUV);
            }
            Input->SamplerType = I == 0 ? SAMPLERTYPE_Color : (I == 1 ? SAMPLERTYPE_Normal : SAMPLERTYPE_Masks);
            Input->SamplerSource = SSM_Wrap_WorldGroupSettings;
            Bind(Key + Titles[I], Input);
        }
        return true;
    }

    // N1 only. Preserve the original material graph and its shared wind/RVT interfaces.
    bool PilotMap(const FString& Pin,const FString& Asset,UMaterialExpression* UV=nullptr)
    {
        auto* Texture=LoadMatTexture(TEXT("T_N1_")+Asset);
        if(!Texture) return false;
        auto* Sampler=Node<UMaterialExpressionTextureSample>();
        Sampler->Texture=Texture;
        const bool Mask=Asset.EndsWith(TEXT("_mask"));
        Sampler->SamplerType=Mask?SAMPLERTYPE_Masks:Asset.EndsWith(TEXT("_nor"))?SAMPLERTYPE_Normal:SAMPLERTYPE_Color;
        Sampler->SamplerSource=Texture->AddressX==TA_Clamp?SSM_Clamp_WorldGroupSettings:SSM_Wrap_WorldGroupSettings;
        if(UV) Sampler->Coordinates.Connect(0,UV);
        const int32 Out=Mask?FindOutputIndex(Sampler,TEXT("RGBA")):0;
        if(Mask && !Out) return false;
        Links.RemoveAll([&](const FLink& L){return L.Key==Pin;});
        Bind(Pin,Sampler,Out);
        UE_LOG(LogTemp,Display,TEXT("A2 bind %s %s=%s pin=%d"),*Mat->GetName(),*Pin,*Texture->GetName(),Out);
        return true;
    }
    bool PilotSet(const FString& Prefix,const FString& Surface,bool Mask=false,UMaterialExpression* UV=nullptr)
    {
        return PilotMap(Prefix+TEXT("Tint"),Surface+TEXT("_diff"),UV) &&
               PilotMap(Prefix+TEXT("Bump"),Surface+TEXT("_nor"),UV) &&
               PilotMap(Prefix+(Mask?TEXT("Mask"):TEXT("Rough")),Surface+TEXT("_mask"),UV);
    }

    UMaterialExpressionCustom* Program(const FString& Code, const FString& Expr, bool Vector, bool Vertex = false, const TSet<FString>* OnlyKeys = nullptr)
    {
        auto* Shader = CastChecked<UMaterialExpressionCustom>(UMaterialEditingLibrary::CreateMaterialExpression(
            Mat, UMaterialExpressionCustom::StaticClass(), -520, Output++ * 420));
        Shader->Description = Expr;
        Shader->OutputType = Vector ? CMOT_Float3 : CMOT_Float1;
        Shader->Code = Vertex ? Code : (Code + TEXT("\nreturn ") + Expr + TEXT(";\n"));
        Shader->Inputs.Reset();
        for (const auto& Link : Links)
        {
            if (OnlyKeys && !OnlyKeys->Contains(Link.Key)) continue;
            if (Expr == TEXT("ShadowMask") && Link.Key != TEXT("Coord") && Link.Key != TEXT("Attrib")
                && Link.Key != TEXT("FernMask") && Link.Key != TEXT("GrassMask")
                && Link.Key != TEXT("CanopyMask") && Link.Key != TEXT("LeafMask")
                && Link.Key != TEXT("LeafClass")) continue;

            const bool WindInput = Link.Key == TEXT("BreezeScale") || Link.Key == TEXT("WindX") || Link.Key == TEXT("WindY") || Link.Key == TEXT("Gale")
                || Link.Key == TEXT("PlayerLocation") || Link.Key == TEXT("BendRadius") || Link.Key == TEXT("BendStrength") || Link.Key == TEXT("BendDown");
            if (Vertex && Link.Key != TEXT("AnchorPhase") && Link.Key != TEXT("PlantScale") && Link.Key != TEXT("WorldCM")
                && !WindInput && Link.Key != TEXT("Field") && Link.Key != TEXT("PhaseSeconds")
                && Link.Key != TEXT("Attrib") && Link.Key != TEXT("Growth") && Link.Key != TEXT("Coord")) continue;
            if (!Vertex && (Link.Key == TEXT("Growth") || Link.Key == TEXT("AnchorPhase") || Link.Key == TEXT("PlantScale")
                || Link.Key == TEXT("PlayerLocation") || Link.Key == TEXT("BendRadius") || Link.Key == TEXT("BendStrength") || Link.Key == TEXT("BendDown"))) continue;

            auto& In = Shader->Inputs.AddDefaulted_GetRef();
            In.InputName = FName(*Link.Key);
            In.Input.Connect(Link.OutputIndex, Link.Expr);
        }
        return Shader;
    }
};

bool BuildLeaves16(const FString& Name, bool StaticDebris, UMaterialParameterCollection* MPCPlayer, bool bForceRebuild)
{
    if (!bForceRebuild && FPaths::FileExists(AssetFile(Name)))
        return LoadObject<UMaterial>(nullptr, *AssetObjectPath(Name)) != nullptr;

    FString Source, WindCode, ShadowCode;
    if (!ReadV16Shader(TEXT("Leaves16"), Source) || !ReadV16Shader(TEXT("LeafShadow16"), ShadowCode)) return false;
    if (!StaticDebris && !ReadV16Shader(TEXT("Wind16"), WindCode)) return false;

    auto* Mat = NewObject<UMaterial>(CreatePackage(*(Root + Name)), *Name, RF_Public | RF_Standalone | RF_Transactional);
    Mat->PreEditChange(nullptr);
    Mat->TwoSided = true;
    Mat->BlendMode = BLEND_Masked;
    Mat->SetShadingModel(MSM_TwoSidedFoliage);
    Mat->OpacityMaskClipValue = 0.45f; // Spec 4.4
    Mat->SetUsageByFlag(MATUSAGE_InstancedStaticMeshes, true);
    if (!Name.EndsWith(TEXT("_N1"))) Mat->SetUsageByFlag(MATUSAGE_Nanite, true);

    V16Graph G(Mat);
    G.Coords(TEXT("Coord"), 0);
    G.Coords(TEXT("Attrib"), 1);
    G.Parameter(TEXT("PhaseSeconds"), TEXT("OceanTime"));
    for (const TCHAR* Key : { TEXT("WindX"), TEXT("WindY"), TEXT("Gale"), TEXT("Rainfall"), TEXT("Moisture"), TEXT("Cloudiness") })
        G.Parameter(Key, Key);
    G.Parameter(TEXT("LeafLight"), TEXT("LeafLight"), 1.0f);
    if (!StaticDebris) G.Parameter(TEXT("BreezeScale"), TEXT("BreezeScale"), 1.0f);

    if (!G.TextureSet(TEXT("Fern"), TEXT("fern_02"), true, true) ||
        !G.TextureSet(TEXT("Grass"), TEXT("grass_medium_02"), true, true)) return false;

    // Bind 2K Botanical Broad-Leaf & 24-Leaf Canopy Branchlet PBR texture sets (shared clamp sampler)
    auto BindLeaf2K = [&](const FString& Key, const FString& TexName, EMaterialSamplerType SamplerType, bool bRGBA, UMaterialExpression* UVNode, ESamplerSourceMode SamplerMode) -> bool
    {
        UTexture2D* Map = LoadMatTexture(TexName);
        if (!Map)
        {
            UE_LOG(LogTemp, Error, TEXT("OceanV19: missing 2K leaf texture %s"), *TexName);
            return false;
        }
        auto* Sample = G.Node<UMaterialExpressionTextureSample>();
        Sample->Texture = Map;
        Sample->SamplerType = SamplerType;
        Sample->SamplerSource = SamplerMode;
        if (UVNode) Sample->Coordinates.Connect(0, UVNode);
        const int32 OutIdx = bRGBA ? FindOutputIndex(Sample, TEXT("RGBA")) : 0;
        G.Bind(Key, Sample, OutIdx);
        return true;
    };

    if (!BindLeaf2K(TEXT("LeafTint"),   TEXT("T_TropicalLeaf19_diff_2k"), SAMPLERTYPE_Color,  false, nullptr, SSM_Clamp_WorldGroupSettings) ||
        !BindLeaf2K(TEXT("LeafBump"),   TEXT("T_TropicalLeaf19_nor_2k"),  SAMPLERTYPE_Normal, false, nullptr, SSM_Clamp_WorldGroupSettings) ||
        !BindLeaf2K(TEXT("LeafMask"),   TEXT("T_TropicalLeaf19_mask_2k"), SAMPLERTYPE_Masks,  true,  nullptr, SSM_Clamp_WorldGroupSettings) ||
        !BindLeaf2K(TEXT("CanopyTint"), TEXT("T_CanopySpray19_diff_2k"),  SAMPLERTYPE_Color,  false, nullptr, SSM_Clamp_WorldGroupSettings) ||
        !BindLeaf2K(TEXT("CanopyBump"), TEXT("T_CanopySpray19_nor_2k"),   SAMPLERTYPE_Normal, false, nullptr, SSM_Clamp_WorldGroupSettings) ||
        !BindLeaf2K(TEXT("CanopyMask"), TEXT("T_CanopySpray19_mask_2k"),  SAMPLERTYPE_Masks,  true,  nullptr, SSM_Clamp_WorldGroupSettings))
        return false;

    // Rotated 2.4x micro-venation normal detail sample for close-up ferns & grasses (reuses T_TropicalLeaf19_nor_2k)
    auto* LeafDetailUV = CastChecked<UMaterialExpressionCustom>(UMaterialEditingLibrary::CreateMaterialExpression(
        Mat, UMaterialExpressionCustom::StaticClass(), -1480, 1480));
    LeafDetailUV->Description = TEXT("LeafDetailUV");
    LeafDetailUV->OutputType = CMOT_Float2;
    LeafDetailUV->Code = TEXT("return float2(0.866 * UV.x - 0.500 * UV.y, 0.500 * UV.x + 0.866 * UV.y) * 2.4;");
    LeafDetailUV->Inputs.SetNum(1);
    LeafDetailUV->Inputs[0].InputName = TEXT("UV");
    auto* LeafBaseUV = G.Node<UMaterialExpressionTextureCoordinate>();
    LeafBaseUV->CoordinateIndex = 0;
    LeafDetailUV->Inputs[0].Input.Connect(0, LeafBaseUV);
    if (!BindLeaf2K(TEXT("LeafDetailBump"), TEXT("T_TropicalLeaf19_nor_2k"), SAMPLERTYPE_Normal, false, LeafDetailUV, SSM_Wrap_WorldGroupSettings))
        return false;

    auto* World = G.Node<UMaterialExpressionWorldPosition>();
    World->WorldPositionShaderOffset = WPT_ExcludeAllShaderOffsets;
    G.Bind(TEXT("WorldCM"), World);
    G.Bind(TEXT("Dye"), G.Node<UMaterialExpressionVertexColor>());
    G.Bind(TEXT("InstRand"), G.Node<UMaterialExpressionPerInstanceRandom>());
    G.Bind(TEXT("FaceSign"), G.Node<UMaterialExpressionTwoSidedSign>());

    if (Name.EndsWith(TEXT("_N1")))
    {
        if (!FFileHelper::LoadFileToString(Source,*(FPaths::ProjectSavedDir()/TEXT("N1/Leaves16.hlsl")))) return false;
        if(!G.PilotSet(TEXT("Leaf"),TEXT("Taro"),true) ||
           !G.PilotSet(TEXT("Grass"),TEXT("Grass"),true) ||
           !G.PilotMap(TEXT("GrassRough"),TEXT("Grass_mask"))) return false;
        // 0 = Taro and grass. 1 = Bamboo crown leaves, 2 = DryLeaves3D (both shaded with real 2K veins/normals inside Leaves16.hlsl!).
        G.Parameter(TEXT("LeafClass"),TEXT("LeafClass"),0.f);
        ShadowCode+=TEXT("\nif(Attrib.x<9.5 && LeafClass<0.5 && Coord.y>=-0.005) ShadowMask=LeafMask.r;\n");
        // Bound animated grass displacement including the player push to the exclusion envelope.
        WindCode.ReplaceInline(TEXT("return windWPO + bendWPO;"),TEXT("float3 disp=windWPO+bendWPO; if(Attrib.x>10.5 && Attrib.x<11.5) disp.xy*=min(1.0,4.95*PlantScale/max(0.001,length(disp.xy))); return disp;"));
    }
    auto* P = Mat->GetEditorOnlyData();
    if (!StaticDebris)
    {
        auto* Phase = G.Node<UMaterialExpressionPerInstanceCustomData>();
        Phase->DataIndex = 0;
        G.Bind(TEXT("AnchorPhase"), Phase);
        auto* Scale = G.Node<UMaterialExpressionPerInstanceCustomData>();
        Scale->DataIndex = 1;
        Scale->ConstDefaultValue = 1.f;
        G.Bind(TEXT("PlantScale"), Scale);
        G.Coords(TEXT("Growth"), 3);
        G.MPCParam(TEXT("PlayerLocation"), MPCPlayer, TEXT("PlayerLocation"));
        G.MPCParam(TEXT("BendRadius"), MPCPlayer, TEXT("BendRadius"));
        G.MPCParam(TEXT("BendStrength"), MPCPlayer, TEXT("BendStrength"));
        G.MPCParam(TEXT("BendDown"), MPCPlayer, TEXT("BendDown"));
        P->WorldPositionOffset.Connect(0, G.Program(WindCode, TEXT("Wind16"), true, true));
    }

    P->BaseColor.Connect(0, G.Program(Source, TEXT("SurfaceColor"), true));
    P->Normal.Connect(0, G.Program(Source, TEXT("Slope"), true));
    P->Roughness.Connect(0, G.Program(Source, TEXT("Gloss"), false));
    P->Specular.UseConstant = true;
    P->Specular.Constant = 0.20f; // Spec 4.4: lock Specular = 0.2 to eliminate white shimmer from afar
    P->SubsurfaceColor.Connect(0, G.Program(Source, TEXT("Transmission"), true));
    P->AmbientOcclusion.Connect(0, G.Program(Source, TEXT("AmbientOcc"), false));

    auto* Mask = G.Node<UMaterialExpressionShadowReplace>();
    Mask->Default.Connect(0, G.Program(Source, TEXT("Coverage"), false));
    Mask->Shadow.Connect(0, G.Program(ShadowCode, TEXT("ShadowMask"), false));
    P->OpacityMask.Connect(0, Mask);

    return SaveAsset(Mat);
}

bool BuildTropics16(const FString& Name, bool StaticDebris, UMaterialParameterCollection* MPCPlayer,
                    URuntimeVirtualTexture* RVTColor, URuntimeVirtualTexture* RVTHeight, bool bForceRebuild)
{
    if (!bForceRebuild && FPaths::FileExists(AssetFile(Name)))
        return LoadObject<UMaterial>(nullptr, *AssetObjectPath(Name)) != nullptr;

    FString Source, WindCode;
    if (!ReadV16Shader(TEXT("Tropics16"), Source)) return false;
    if (!StaticDebris && !ReadV16Shader(TEXT("Wind16"), WindCode)) return false;

    auto* Mat = NewObject<UMaterial>(CreatePackage(*(Root + Name)), *Name, RF_Public | RF_Standalone | RF_Transactional);
    Mat->PreEditChange(nullptr);
    Mat->TwoSided = true;
    if (!Name.EndsWith(TEXT("_N1"))) Mat->SetUsageByFlag(MATUSAGE_SkeletalMesh, true);
    Mat->SetUsageByFlag(MATUSAGE_InstancedStaticMeshes, true);
    if (!Name.EndsWith(TEXT("_N1"))) Mat->SetUsageByFlag(MATUSAGE_Nanite, true);

    V16Graph G(Mat);
    G.Coords(TEXT("Coord"), 0);
    G.Coords(TEXT("Attrib"), 1);
    G.Parameter(TEXT("PhaseSeconds"), TEXT("OceanTime"));
    for (const TCHAR* Key : { TEXT("WindX"), TEXT("WindY"), TEXT("Gale"), TEXT("Rainfall"), TEXT("Moisture"), TEXT("Cloudiness") })
        G.Parameter(Key, Key);
    G.Parameter(TEXT("SkinLight"), TEXT("SkinLight"), 1.0f);
    G.Parameter(TEXT("Damp"), TEXT("WetSkin"), 0.0f);
    if (!StaticDebris) G.Parameter(TEXT("BreezeScale"), TEXT("BreezeScale"), 1.0f);

    if (!G.TextureSet(TEXT("Bark"), TEXT("palm_tree_bark")) ||
        !G.TextureSet(TEXT("Canvas"), TEXT("fabric_pattern_05")) ||
        !G.TextureSet(TEXT("Crag"), TEXT("mossy_rock")) ||
        !G.TextureSet(TEXT("Scan"), TEXT("rock_moss_set_02"), true)) return false;

    // Dual-scale 3.2x rotated UV detail samples for crisp close-up bark ridges & stone mineral grain (reuses loaded VRAM)
    auto* DetailUV = CastChecked<UMaterialExpressionCustom>(UMaterialEditingLibrary::CreateMaterialExpression(
        Mat, UMaterialExpressionCustom::StaticClass(), -1480, 1180));
    DetailUV->Description = TEXT("TropicsDetailUV");
    DetailUV->OutputType = CMOT_Float2;
    DetailUV->Code = TEXT("return float2(0.809 * UV.x - 0.588 * UV.y, 0.588 * UV.x + 0.809 * UV.y) * 3.2;");
    DetailUV->Inputs.SetNum(1);
    DetailUV->Inputs[0].InputName = TEXT("UV");
    auto* BaseUVNode = G.Node<UMaterialExpressionTextureCoordinate>();
    BaseUVNode->CoordinateIndex = 0;
    DetailUV->Inputs[0].Input.Connect(0, BaseUVNode);

    auto SampleDetail = [&](const FString& Key, const FString& TexName, EMaterialSamplerType Type) -> bool
    {
        UTexture2D* Map = LoadMatTexture(TexName);
        if (!Map) return false;
        auto* S = G.Node<UMaterialExpressionTextureSample>();
        S->Texture = Map;
        S->SamplerType = Type;
        S->Coordinates.Connect(0, DetailUV);
        G.Bind(Key, S);
        return true;
    };
    if (!SampleDetail(TEXT("BarkTintDetail"), TEXT("T_palm_tree_bark_diff_1k"), SAMPLERTYPE_Color) ||
        !SampleDetail(TEXT("BarkBumpDetail"), TEXT("T_palm_tree_bark_nor_dx_1k"), SAMPLERTYPE_Normal) ||
        !SampleDetail(TEXT("CragBumpDetail"), TEXT("T_mossy_rock_nor_dx_1k"), SAMPLERTYPE_Normal)) return false;

    auto* World = G.Node<UMaterialExpressionWorldPosition>();
    World->WorldPositionShaderOffset = WPT_ExcludeAllShaderOffsets;
    G.Bind(TEXT("WorldCM"), World);
    G.Bind(TEXT("Dye"), G.Node<UMaterialExpressionVertexColor>());
    G.Bind(TEXT("InstRand"), G.Node<UMaterialExpressionPerInstanceRandom>());
    G.Bind(TEXT("NormalWS"), G.Node<UMaterialExpressionVertexNormalWS>());

    // Sample RVT_Terrain_Color & RVT_Terrain_Height for Spec 4.5 seamless root & boulder blending
    auto* RvtCol = G.Node<UMaterialExpressionRuntimeVirtualTextureSample>();
    RvtCol->VirtualTexture = RVTColor;
    RvtCol->InitVirtualTextureDependentSettings();
    RvtCol->PostEditChange();
    G.Bind(TEXT("RvtColor"), RvtCol, FindOutputIndex(RvtCol, TEXT("BaseColor")));
    G.Bind(TEXT("RvtRough"), RvtCol, FindOutputIndex(RvtCol, TEXT("Roughness")));

    auto* RvtHgt = G.Node<UMaterialExpressionRuntimeVirtualTextureSample>();
    RvtHgt->VirtualTexture = RVTHeight;
    RvtHgt->InitVirtualTextureDependentSettings();
    RvtHgt->PostEditChange();
    G.Bind(TEXT("RvtHeight"), RvtHgt, FindOutputIndex(RvtHgt, TEXT("WorldHeight")));

    if (Name.EndsWith(TEXT("_N1")))
    {
        if (!FFileHelper::LoadFileToString(Source,*(FPaths::ProjectSavedDir()/TEXT("N1/Tropics16.hlsl")))) return false;
        if(!G.PilotSet(TEXT("Bamboo"),TEXT("Bamboo"),true) ||
           !G.PilotSet(TEXT("Crag"),TEXT("Rock")) ||
           !G.PilotMap(TEXT("CragBumpDetail"),TEXT("Rock_nor"),DetailUV)) return false;
    }
    auto* P = Mat->GetEditorOnlyData();
    if (!StaticDebris)
    {
        auto* Phase = G.Node<UMaterialExpressionPerInstanceCustomData>();
        Phase->DataIndex = 0;
        G.Bind(TEXT("AnchorPhase"), Phase);
        auto* Scale = G.Node<UMaterialExpressionPerInstanceCustomData>();
        Scale->DataIndex = 1;
        Scale->ConstDefaultValue = 1.f;
        G.Bind(TEXT("PlantScale"), Scale);
        G.Coords(TEXT("Growth"), 3);
        G.MPCParam(TEXT("PlayerLocation"), MPCPlayer, TEXT("PlayerLocation"));
        G.MPCParam(TEXT("BendRadius"), MPCPlayer, TEXT("BendRadius"));
        G.MPCParam(TEXT("BendStrength"), MPCPlayer, TEXT("BendStrength"));
        G.MPCParam(TEXT("BendDown"), MPCPlayer, TEXT("BendDown"));
        P->WorldPositionOffset.Connect(0, G.Program(WindCode, TEXT("Wind16"), true, true));
    }

    P->BaseColor.Connect(0, G.Program(Source, TEXT("SurfaceColor"), true));
    P->Metallic.Connect(0, G.Program(Source, TEXT("Metal"), false));
    P->Normal.Connect(0, G.Program(Source, TEXT("Slope"), true));
    P->Roughness.Connect(0, G.Program(Source, TEXT("Gloss"), false));
    P->AmbientOcclusion.Connect(0, G.Program(Source, TEXT("AmbientOcc"), false));

    return SaveAsset(Mat);
}

bool BuildHandSkin16(USubsurfaceProfile* SSPSkin, bool bForceRebuild)
{
    const FString Name = TEXT("M_HandSkin16");
    if (!bForceRebuild && FPaths::FileExists(AssetFile(Name)))
        return LoadObject<UMaterial>(nullptr, *AssetObjectPath(Name)) != nullptr;

    FString Source;
    if (!ReadV16Shader(TEXT("HandSkin16"), Source)) return false;

    auto* Mat = NewObject<UMaterial>(CreatePackage(*(Root + Name)), *Name, RF_Public | RF_Standalone | RF_Transactional);
    Mat->PreEditChange(nullptr);
    Mat->TwoSided = true;
    Mat->BlendMode = BLEND_Opaque;
    Mat->SetShadingModel(MSM_SubsurfaceProfile);
    Mat->SubsurfaceProfile = SSPSkin;
    Mat->SetUsageByFlag(MATUSAGE_SkeletalMesh, true);

    V16Graph G(Mat);
    G.Coords(TEXT("Coord"), 0);
    G.Coords(TEXT("Attrib"), 1);
    G.Bind(TEXT("Dye"), G.Node<UMaterialExpressionVertexColor>());
    G.Parameter(TEXT("SkinLight"), TEXT("SkinLight"), 1.0f);
    G.Parameter(TEXT("Damp"), TEXT("WetSkin"), 0.0f);
    G.Parameter(TEXT("DirtAmount"), TEXT("DirtAmount"), 0.16f);
    G.Parameter(TEXT("Moisture"), TEXT("Moisture"), 0.0f);

    if (UTexture2D* FabNor = LoadMatTexture(TEXT("T_fabric_pattern_05_nor_dx_1k")))
    {
        auto* FabUV = CastChecked<UMaterialExpressionCustom>(UMaterialEditingLibrary::CreateMaterialExpression(
            Mat, UMaterialExpressionCustom::StaticClass(), -1280, 640));
        FabUV->Description = TEXT("LeatherUV");
        FabUV->OutputType = CMOT_Float2;
        FabUV->Code = TEXT("return UV * 4.5;");
        FabUV->Inputs.SetNum(1);
        FabUV->Inputs[0].InputName = TEXT("UV");
        auto* HandUV = G.Node<UMaterialExpressionTextureCoordinate>();
        HandUV->CoordinateIndex = 0;
        FabUV->Inputs[0].Input.Connect(0, HandUV);
        auto* FabSample = G.Node<UMaterialExpressionTextureSample>();
        FabSample->Texture = FabNor;
        FabSample->SamplerType = SAMPLERTYPE_Normal;
        FabSample->Coordinates.Connect(0, FabUV);
        G.Bind(TEXT("FabricBump"), FabSample);
    }

    auto* P = Mat->GetEditorOnlyData();
    P->BaseColor.Connect(0, G.Program(Source, TEXT("SurfaceColor"), true));
    P->Metallic.Connect(0, G.Program(Source, TEXT("Metal"), false));
    P->Normal.Connect(0, G.Program(Source, TEXT("Slope"), true));
    P->Roughness.Connect(0, G.Program(Source, TEXT("Gloss"), false));
    P->AmbientOcclusion.Connect(0, G.Program(Source, TEXT("AmbientOcc"), false));
    P->Specular.UseConstant = true;
    P->Specular.Constant = 0.44f;
    P->Opacity.Connect(0, G.Program(Source, TEXT("SubsurfaceOpacity"), false));

    return SaveAsset(Mat);
}

bool BuildCoast16(bool bForceRebuild,const FString& Name=TEXT("M_Coast16"))
{
    if (!bForceRebuild && FPaths::FileExists(AssetFile(Name)))
        return LoadObject<UMaterial>(nullptr, *AssetObjectPath(Name)) != nullptr;

    FString Source;
    if (!ReadV16Shader(TEXT("Coast16"), Source)) return false;

    auto* Mat = NewObject<UMaterial>(CreatePackage(*(Root + Name)), *Name, RF_Public | RF_Standalone | RF_Transactional);
    Mat->PreEditChange(nullptr);
    Mat->TwoSided = true;

    V16Graph G(Mat);
    G.Coords(TEXT("Coord"), 0);
    G.Coords(TEXT("Attrib"), 1);
    G.Coords(TEXT("Region"), 3);
    G.Parameter(TEXT("PhaseSeconds"), TEXT("OceanTime"));
    for (const TCHAR* Key : { TEXT("WindX"), TEXT("WindY"), TEXT("Gale"), TEXT("Rainfall"), TEXT("Moisture"), TEXT("Cloudiness") })
        G.Parameter(Key, Key);
    G.Parameter(TEXT("ReliefScale"), TEXT("ReliefScale"), 1.0f);

    auto* Atlas = G.Node<UMaterialExpressionTextureObject>();
    Atlas->Texture = LoadMatTexture(TEXT("T_Surf15"));
    if (!Atlas->Texture) return false;
    Atlas->SamplerType = SAMPLERTYPE_Masks;
    G.Bind(TEXT("SurfAtlas"), Atlas);
    G.Bind(TEXT("BankMask"), G.Node<UMaterialExpressionVertexColor>());

    if (!G.TextureSet(TEXT("Sand"), TEXT("coast_sand_05"), true) ||
        !G.TextureSet(TEXT("Soil"), TEXT("forest_floor")) ||
        !G.TextureSet(TEXT("Rock"), TEXT("mossy_sandstone"), true) ||
        !G.TextureSet(TEXT("Mud"), TEXT("mud_forest"), true)) return false;

    // Dual-scale 3.4x rotated 2K normal detail samples for sub-cm sand ripples, soil humus & strata relief
    auto* GroundDetailUV = CastChecked<UMaterialExpressionCustom>(UMaterialEditingLibrary::CreateMaterialExpression(
        Mat, UMaterialExpressionCustom::StaticClass(), -1480, 1280));
    GroundDetailUV->Description = TEXT("CoastDetailUV");
    GroundDetailUV->OutputType = CMOT_Float2;
    GroundDetailUV->Code = TEXT("return float2(0.809 * UV.x - 0.588 * UV.y, 0.588 * UV.x + 0.809 * UV.y) * 3.4;");
    GroundDetailUV->Inputs.SetNum(1);
    GroundDetailUV->Inputs[0].InputName = TEXT("UV");
    auto* CoastUV0 = G.Node<UMaterialExpressionTextureCoordinate>();
    CoastUV0->CoordinateIndex = 0;
    GroundDetailUV->Inputs[0].Input.Connect(0, CoastUV0);
    auto SampleGroundDetail = [&](const FString& Key, const FString& TexName) -> bool
    {
        UTexture2D* Map = LoadMatTexture(TexName);
        if (!Map) return false;
        auto* S = G.Node<UMaterialExpressionTextureSample>();
        S->Texture = Map;
        S->SamplerType = SAMPLERTYPE_Normal;
        S->Coordinates.Connect(0, GroundDetailUV);
        G.Bind(Key, S);
        return true;
    };
    if (!SampleGroundDetail(TEXT("SandBumpDetail"), TEXT("T_coast_sand_05_nor_dx_2k")) ||
        !SampleGroundDetail(TEXT("SoilBumpDetail"), TEXT("T_mud_forest_nor_dx_2k")) ||
        !SampleGroundDetail(TEXT("RockBumpDetail"), TEXT("T_mossy_sandstone_nor_dx_2k"))) return false;

    if (Name.EndsWith(TEXT("_N1")))
    {
        if (!FFileHelper::LoadFileToString(Source,*(FPaths::ProjectSavedDir()/TEXT("N1/Coast16.hlsl")))) return false;
        auto* Macro=G.Node<UMaterialExpressionTextureCoordinate>();
        Macro->UTiling=Macro->VTiling=.22f;
        auto* Cliff=G.Node<UMaterialExpressionTextureCoordinate>();
        Cliff->CoordinateIndex=2;
        if(!G.PilotSet(TEXT("Soil"),TEXT("SoilLitter")) ||
           !G.PilotSet(TEXT("Path"),TEXT("SoilPath"),true) ||
           !G.PilotSet(TEXT("Mud"),TEXT("SoilDamp")) ||
           !G.PilotSet(TEXT("Rock"),TEXT("Rock"),false,Cliff) ||
           !G.PilotMap(TEXT("RockBumpDetail"),TEXT("Rock_nor"),GroundDetailUV) ||
           !G.PilotMap(TEXT("SoilBumpDetail"),TEXT("SoilPath_nor"),GroundDetailUV) ||
           !G.PilotMap(TEXT("SoilLitterBumpDetail"),TEXT("SoilLitter_nor"),GroundDetailUV) ||
           !G.PilotMap(TEXT("PathTintDetail"),TEXT("SoilPath_diff"),GroundDetailUV) ||
           !G.PilotMap(TEXT("SoilTintDetail"),TEXT("SoilLitter_diff"),GroundDetailUV) ||
           !G.PilotMap(TEXT("PathMaskDetail"),TEXT("SoilPath_mask"),GroundDetailUV) ||
           !G.PilotMap(TEXT("SoilMaskDetail"),TEXT("SoilLitter_mask"),GroundDetailUV) ||
           !G.PilotMap(TEXT("MoistControl"),TEXT("SoilMoisture_mask"),Macro)) return false;
    }
    auto* ColExpr = G.Program(Source, TEXT("SurfaceColor"), true);
    auto* NormExpr = G.Program(Source, TEXT("Slope"), true);
    auto* RoughExpr = G.Program(Source, TEXT("Gloss"), false);
    auto* SpecExpr = G.Program(Source, TEXT("SpecOut"), false);
    auto* AoExpr = G.Program(Source, TEXT("AmbientOcc"), false);

    auto* P = Mat->GetEditorOnlyData();
    P->BaseColor.Connect(0, ColExpr);
    P->Normal.Connect(0, NormExpr);
    P->Roughness.Connect(0, RoughExpr);
    P->Specular.Connect(0, SpecExpr);
    P->AmbientOcclusion.Connect(0, AoExpr);

    // Also output directly to RVT_Terrain_Color & RVT_Terrain_Height so rocks & bamboo on AOceanWorld blend into terrain!
    auto* WorldPos = G.Node<UMaterialExpressionWorldPosition>();
    WorldPos->WorldPositionShaderOffset = WPT_ExcludeAllShaderOffsets;
    auto* HeightZ = CastChecked<UMaterialExpressionCustom>(UMaterialEditingLibrary::CreateMaterialExpression(
        Mat, UMaterialExpressionCustom::StaticClass(), -220, 1450));
    HeightZ->Description = TEXT("WorldZ");
    HeightZ->OutputType = CMOT_Float1;
    HeightZ->Code = TEXT("return WorldPos.z;");
    HeightZ->Inputs.SetNum(1);
    HeightZ->Inputs[0].InputName = TEXT("WorldPos");
    HeightZ->Inputs[0].Input.Connect(0, WorldPos);

    auto* RvtOut = CastChecked<UMaterialExpressionRuntimeVirtualTextureOutput>(UMaterialEditingLibrary::CreateMaterialExpression(
        Mat, UMaterialExpressionRuntimeVirtualTextureOutput::StaticClass(), 180, 720));
    RvtOut->BaseColor.Connect(0, ColExpr);
    RvtOut->Normal.Connect(0, NormExpr);
    RvtOut->Roughness.Connect(0, RoughExpr);
    RvtOut->Specular.Connect(0, SpecExpr);
    RvtOut->WorldHeight.Connect(0, HeightZ);

    return SaveAsset(Mat);
}

bool BuildLandscapeRVT(bool bForceRebuild)
{
    const FString Name = TEXT("M_Landscape_RVT");
    if (!bForceRebuild && FPaths::FileExists(AssetFile(Name)))
        return LoadObject<UMaterial>(nullptr, *AssetObjectPath(Name)) != nullptr;

    FString Source;
    if (!ReadV16Shader(TEXT("LandscapeRVT"), Source)) return false;

    auto* Mat = NewObject<UMaterial>(CreatePackage(*(Root + Name)), *Name, RF_Public | RF_Standalone | RF_Transactional);
    Mat->PreEditChange(nullptr);

    V16Graph G(Mat);
    auto* WorldPos = G.Node<UMaterialExpressionWorldPosition>();
    WorldPos->WorldPositionShaderOffset = WPT_ExcludeAllShaderOffsets;
    G.Bind(TEXT("WorldCM"), WorldPos);
    G.Bind(TEXT("NormalWS"), G.Node<UMaterialExpressionVertexNormalWS>());

    // World-space tiling UV matching Coast16 (2.4m = 240cm per repeat)
    auto* WorldUV = CastChecked<UMaterialExpressionCustom>(UMaterialEditingLibrary::CreateMaterialExpression(
        Mat, UMaterialExpressionCustom::StaticClass(), -1520, 0));
    WorldUV->Description = TEXT("WorldTileUV");
    WorldUV->OutputType = CMOT_Float2;
    WorldUV->Code = TEXT("return WorldPos.xy / 240.0;");
    WorldUV->Inputs.SetNum(1);
    WorldUV->Inputs[0].InputName = TEXT("WorldPos");
    WorldUV->Inputs[0].Input.Connect(0, WorldPos);

    auto* Atlas = G.Node<UMaterialExpressionTextureObject>();
    Atlas->Texture = LoadMatTexture(TEXT("T_Surf15"));
    if (!Atlas->Texture) return false;
    Atlas->SamplerType = SAMPLERTYPE_Masks;
    G.Bind(TEXT("SurfAtlas"), Atlas);

    if (!G.TextureSet(TEXT("Sand"), TEXT("coast_sand_05"), true, false, WorldUV) ||
        !G.TextureSet(TEXT("Soil"), TEXT("forest_floor"), false, false, WorldUV) ||
        !G.TextureSet(TEXT("Rock"), TEXT("mossy_sandstone"), true, false, WorldUV) ||
        !G.TextureSet(TEXT("Mud"), TEXT("mud_forest"), true, false, WorldUV)) return false;

    auto* RvtDetailUV = CastChecked<UMaterialExpressionCustom>(UMaterialEditingLibrary::CreateMaterialExpression(
        Mat, UMaterialExpressionCustom::StaticClass(), -1480, 1280));
    RvtDetailUV->Description = TEXT("RvtDetailUV");
    RvtDetailUV->OutputType = CMOT_Float2;
    RvtDetailUV->Code = TEXT("return float2(0.809 * UV.x - 0.588 * UV.y, 0.588 * UV.x + 0.809 * UV.y) * 3.4;");
    RvtDetailUV->Inputs.SetNum(1);
    RvtDetailUV->Inputs[0].InputName = TEXT("UV");
    RvtDetailUV->Inputs[0].Input.Connect(0, WorldUV);
    auto SampleRvtDetail = [&](const FString& Key, const FString& TexName) -> bool
    {
        UTexture2D* Map = LoadMatTexture(TexName);
        if (!Map) return false;
        auto* S = G.Node<UMaterialExpressionTextureSample>();
        S->Texture = Map;
        S->SamplerType = SAMPLERTYPE_Normal;
        S->Coordinates.Connect(0, RvtDetailUV);
        G.Bind(Key, S);
        return true;
    };
    if (!SampleRvtDetail(TEXT("SandBumpDetail"), TEXT("T_coast_sand_05_nor_dx_2k")) ||
        !SampleRvtDetail(TEXT("SoilBumpDetail"), TEXT("T_mud_forest_nor_dx_2k")) ||
        !SampleRvtDetail(TEXT("RockBumpDetail"), TEXT("T_mossy_sandstone_nor_dx_2k"))) return false;

    auto* ColExpr = G.Program(Source, TEXT("SurfaceColor"), true);
    auto* NormExpr = G.Program(Source, TEXT("Slope"), true);
    auto* RoughExpr = G.Program(Source, TEXT("Gloss"), false);
    auto* SpecExpr = G.Program(Source, TEXT("SpecOut"), false);
    auto* AoExpr = G.Program(Source, TEXT("AmbientOcc"), false);

    auto* P = Mat->GetEditorOnlyData();
    P->BaseColor.Connect(0, ColExpr);
    P->Normal.Connect(0, NormExpr);
    P->Roughness.Connect(0, RoughExpr);
    P->Specular.Connect(0, SpecExpr);
    P->AmbientOcclusion.Connect(0, AoExpr);

    auto* HeightZ = CastChecked<UMaterialExpressionCustom>(UMaterialEditingLibrary::CreateMaterialExpression(
        Mat, UMaterialExpressionCustom::StaticClass(), -220, 1450));
    HeightZ->Description = TEXT("WorldZ");
    HeightZ->OutputType = CMOT_Float1;
    HeightZ->Code = TEXT("return WorldPos.z;");
    HeightZ->Inputs.SetNum(1);
    HeightZ->Inputs[0].InputName = TEXT("WorldPos");
    HeightZ->Inputs[0].Input.Connect(0, WorldPos);

    auto* RvtOut = CastChecked<UMaterialExpressionRuntimeVirtualTextureOutput>(UMaterialEditingLibrary::CreateMaterialExpression(
        Mat, UMaterialExpressionRuntimeVirtualTextureOutput::StaticClass(), 180, 720));
    RvtOut->BaseColor.Connect(0, ColExpr);
    RvtOut->Normal.Connect(0, NormExpr);
    RvtOut->Roughness.Connect(0, RoughExpr);
    RvtOut->Specular.Connect(0, SpecExpr);
    RvtOut->WorldHeight.Connect(0, HeightZ);

    return SaveAsset(Mat);
}

bool BuildWaterOrFlow16(const FString& Name, bool bIsWater, bool bForceRebuild)
{
    if (!bForceRebuild && FPaths::FileExists(AssetFile(Name)))
        return LoadObject<UMaterial>(nullptr, *AssetObjectPath(Name)) != nullptr;

    FString Source, DriftCode;
    if (!ReadV16Shader(bIsWater ? TEXT("Water16") : TEXT("Flow16"), Source)) return false;
    if (!bIsWater && !ReadV15Shader(TEXT("Drift"), DriftCode)) return false;

    auto* Mat = NewObject<UMaterial>(CreatePackage(*(Root + Name)), *Name, RF_Public | RF_Standalone | RF_Transactional);
    Mat->PreEditChange(nullptr);
    Mat->TwoSided = true;
    Mat->BlendMode = BLEND_Translucent;
    Mat->bComputeFogPerPixel = true;
    Mat->TranslucencyLightingMode = TLM_SurfacePerPixelLighting;
    Mat->bScreenSpaceReflections = true; // Enable Lumen/SSR reflections on both ocean & creek!

    V16Graph G(Mat);
    G.Coords(TEXT("Coord"), 0);
    G.Coords(TEXT("Attrib"), 1);
    G.Parameter(TEXT("PhaseSeconds"), TEXT("OceanTime"));
    for (const TCHAR* Key : { TEXT("WindX"), TEXT("WindY"), TEXT("Gale"), TEXT("Rainfall"), TEXT("Moisture"), TEXT("Cloudiness") })
        G.Parameter(Key, Key);
    if (bIsWater)
    {
        G.Parameter(TEXT("ChopScale"), TEXT("ChopScale"), 1.0f);
        G.Parameter(TEXT("FoamScale"), TEXT("FoamScale"), 1.0f);
    }
    else
    {
        G.Parameter(TEXT("WaterClarity"), TEXT("WaterClarity"), 1.0f);
        G.Parameter(TEXT("SprayScale"), TEXT("SprayScale"), 1.0f);
    }
    G.Bind(TEXT("BottomZ"), G.Node<UMaterialExpressionSceneDepth>());
    G.Bind(TEXT("SurfaceZ"), G.Node<UMaterialExpressionPixelDepth>());
    G.Bind(TEXT("Gaze"), G.Node<UMaterialExpressionCameraVectorWS>());
    for (const TCHAR* Key : { TEXT("SunEast"), TEXT("SunNorth"), TEXT("SunHeight"), TEXT("Beam") })
        G.Parameter(Key, Key);

    auto* Atlas = G.Node<UMaterialExpressionTextureObject>();
    Atlas->Texture = LoadMatTexture(TEXT("T_Surf15"));
    if (!Atlas->Texture) return false;
    Atlas->SamplerType = SAMPLERTYPE_Masks;
    G.Bind(TEXT("SurfAtlas"), Atlas);

    auto* P = Mat->GetEditorOnlyData();
    if (bIsWater)
    {
        G.Coords(TEXT("Field"), 2);
        G.Coords(TEXT("TileOrigin"), 3);
        G.Bind(TEXT("Offshore"), G.Node<UMaterialExpressionVertexColor>());
        G.Bind(TEXT("FaceSign"), G.Node<UMaterialExpressionTwoSidedSign>());
        G.Parameter(TEXT("Immersed"), TEXT("Underwater"), 0.0f);
    }
    else
    {
        G.Coords(TEXT("Field"), 2);
        G.Coords(TEXT("XY"), 3);
        P->WorldPositionOffset.Connect(0, G.Program(DriftCode, TEXT("Drift"), true, true));
        for (const TCHAR* Key : { TEXT("FootX"), TEXT("FootY"), TEXT("FootAge"), TEXT("FootPower"),
                                  TEXT("LastX"), TEXT("LastY"), TEXT("LastAge"), TEXT("LastPower") })
            G.Parameter(Key, Key);
    }

    P->BaseColor.Connect(0, G.Program(Source, TEXT("SurfaceColor"), true));
    P->Normal.Connect(0, G.Program(Source, TEXT("Slope"), true));
    P->Roughness.Connect(0, G.Program(Source, TEXT("Gloss"), false));
    P->Specular.UseConstant = true;
    P->Specular.Constant = 0.255f; // IOR 1.333 for water
    P->Opacity.Connect(0, G.Program(Source, TEXT("Alpha"), false));
    if (!bIsWater)
    {
        P->EmissiveColor.Connect(0, G.Program(Source, TEXT("Glow"), true));
    }

    return SaveAsset(Mat);
}

bool BuildVolumetricCloud16(UMaterialParameterCollection* MPCWind, bool bForceRebuild)
{
    const FString Name = TEXT("M_VolumetricCloud16");
    if (!bForceRebuild && FPaths::FileExists(AssetFile(Name)))
        return LoadObject<UMaterial>(nullptr, *AssetObjectPath(Name)) != nullptr;

    FString Source;
    if (!ReadV16Shader(TEXT("VolumetricCloud16"), Source)) return false;

    auto* Mat = NewObject<UMaterial>(CreatePackage(*(Root + Name)), *Name, RF_Public | RF_Standalone | RF_Transactional);
    Mat->PreEditChange(nullptr);
    Mat->MaterialDomain = MD_Volume;
    Mat->BlendMode = BLEND_Additive;
    Mat->SetUsageByFlag(MATUSAGE_VolumetricCloud, true);

    V16Graph G(Mat);
    auto* WorldPos = G.Node<UMaterialExpressionWorldPosition>();
    G.Bind(TEXT("WorldCM"), WorldPos);

    auto* CloudAttr = G.Node<UMaterialExpressionCloudSampleAttribute>();
    const TArray<FExpressionOutput>& CloudOuts = CloudAttr->GetOutputs();
    int32 NormAltIdx = 0;
    for (int32 I = 0; I < CloudOuts.Num(); ++I)
    {
        UE_LOG(LogTemp, Display, TEXT("OceanV16: CloudSampleAttribute output[%d] = %s"), I, *CloudOuts[I].OutputName.ToString());
        if (CloudOuts[I].OutputName.ToString().Contains(TEXT("Norm"))) { NormAltIdx = I; break; }
    }
    G.Bind(TEXT("NormAlt"), CloudAttr, NormAltIdx);

    G.MPCParam(TEXT("GlobalWindVector"), MPCWind, TEXT("GlobalWindVector"));
    G.MPCParam(TEXT("Cloudiness"), MPCWind, TEXT("Cloudiness"));

    auto* AlbedoExpr = G.Program(Source, TEXT("Albedo"), true);
    auto* ExtExpr = G.Program(Source, TEXT("float3(Extinction, Extinction, Extinction)"), true);

    auto* P = Mat->GetEditorOnlyData();
    // In MD_Volume: BaseColor = Albedo, SubsurfaceColor = Extinction!
    P->BaseColor.Connect(0, AlbedoExpr);
    P->SubsurfaceColor.Connect(0, ExtExpr);

    // Multi-scattering & dual-lobe Mie phase function for glowing silver-lined cumulus
    auto* AdvOut = CastChecked<UMaterialExpressionVolumetricAdvancedMaterialOutput>(
        UMaterialEditingLibrary::CreateMaterialExpression(Mat, UMaterialExpressionVolumetricAdvancedMaterialOutput::StaticClass(), 180, 460));
    AdvOut->ConstPhaseG = 0.72f;
    AdvOut->ConstPhaseG2 = -0.25f;
    AdvOut->ConstPhaseBlend = 0.25f;
    AdvOut->MultiScatteringApproximationOctaveCount = 2;
    AdvOut->ConstMultiScatteringContribution = 0.72f;
    AdvOut->ConstMultiScatteringOcclusion = 0.28f;
    AdvOut->ConstMultiScatteringEccentricity = 0.55f;
    AdvOut->bGroundContribution = true;
    AdvOut->bRayMarchVolumeShadow = true;

    return SaveAsset(Mat);
}
} // namespace photoreal

bool PreparePhotorealisticAssets(bool bForceRebuild)
{
    using namespace photoreal;
    auto* MPCWind = CreateMPC_GlobalWind(bForceRebuild);
    auto* MPCPlayer = CreateMPC_PlayerInteraction(bForceRebuild);
    auto* SSPSkin = CreateSSP_HumanSkin(bForceRebuild);
    auto* RVTColor = CreateRVT(TEXT("RVT_Terrain_Color"), ERuntimeVirtualTextureMaterialType::BaseColor_Normal_Specular, bForceRebuild);
    auto* RVTHeight = CreateRVT(TEXT("RVT_Terrain_Height"), ERuntimeVirtualTextureMaterialType::WorldHeight, bForceRebuild);
    if (!MPCWind || !MPCPlayer || !SSPSkin || !RVTColor || !RVTHeight) return false;

    if (!SharpenAlphaTextures()) return false;
    if (!PrepareLeafTextures19(bForceRebuild)) return false;
    if (!CreateMF_RVT_GroundBlend(RVTColor, RVTHeight, bForceRebuild)) return false;

    const bool Ok = BuildLeaves16(TEXT("M_Leaves16"), false, MPCPlayer, bForceRebuild)
                 && BuildLeaves16(TEXT("M_Leaves16_Static"), true, MPCPlayer, bForceRebuild)
                 && BuildTropics16(TEXT("M_Tropics16"), false, MPCPlayer, RVTColor, RVTHeight, bForceRebuild)
                 && BuildTropics16(TEXT("M_Tropics16_Static"), true, MPCPlayer, RVTColor, RVTHeight, bForceRebuild)
                 && BuildHandSkin16(SSPSkin, bForceRebuild)
                 && BuildCoast16(bForceRebuild)
                 && BuildLandscapeRVT(bForceRebuild)
                 && BuildWaterOrFlow16(TEXT("M_Water16"), true, bForceRebuild)
                 && BuildWaterOrFlow16(TEXT("M_Flow16"), false, bForceRebuild)
                 && BuildVolumetricCloud16(MPCWind, bForceRebuild);

    UE_LOG(LogTemp, Display, TEXT("OceanV16: photorealistic assets prepared ok=%d"), int(Ok));
    return Ok;
}

bool PrepareNaniteFoliage(bool bForceRebuild)
{
    auto* Wood16 = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/OceanMaterials/M_Tropics16.M_Tropics16"));
    auto* Leaf16 = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/OceanMaterials/M_Leaves16.M_Leaves16"));
    if (!Wood16 || !Leaf16)
    {
        UE_LOG(LogTemp, Error, TEXT("OceanV16: M_Tropics16 / M_Leaves16 must exist before PrepareNaniteFoliage"));
        return false;
    }

    // Enable Nanite Foliage + Preserve Area strictly on foliage meshes (those with a Leaves slot).
    // Keep rock/stone/debris meshes non-Nanite so exact Task 3 bounding-box audits (41 rocks, 879 masks)
    // and OceanTests.cpp's 3-LOD river stone assertion stay 100% bit-identical, while binding M_Tropics16/M_Leaves16 to all meshes.
    TArray<FString> Targets;
    for (const char* Key : island::groveSpecies)
        Targets.Add(island::groveAsset(Key));
    for (const TCHAR* Culm : { TEXT("/Game/OceanGrove/SM_Bamboo_Culm"), TEXT("/Game/OceanGrove/SM_Bamboo_Culm_B"), TEXT("/Game/OceanGrove/SM_Bamboo_Culm_C") })
    {
        if (FPaths::FileExists(FPackageName::LongPackageNameToFilename(Culm, FPackageName::GetAssetPackageExtension())))
            Targets.Add(Culm);
    }

    int32 EnabledCount = 0;
    for (const FString& Path : Targets)
    {
        const FString ObjPath = Path + TEXT(".") + FPackageName::GetShortName(Path);
        UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *ObjPath);
        if (!Mesh) continue;

        bool bHasLeaves = false;
        bool bMatsChanged = false;
        for (FStaticMaterial& Slot : Mesh->GetStaticMaterials())
        {
            const bool bLeaf = Slot.MaterialSlotName == TEXT("Leaves");
            if (bLeaf) bHasLeaves = true;
            UMaterialInterface* Desired = bLeaf ? Leaf16 : Wood16;
            if (Slot.MaterialInterface != Desired)
            {
                Slot.MaterialInterface = Desired;
                bMatsChanged = true;
            }
        }

        const bool bEnableNanite = bHasLeaves;
        FMeshNaniteSettings& NS = Mesh->GetNaniteSettings();
        const bool bNaniteChanged = bEnableNanite
            ? (!NS.bEnabled || NS.ShapePreservation != ENaniteShapePreservation::PreserveArea || !NS.bExplicitTangents)
            : (NS.bEnabled != 0);

        if (!bForceRebuild && !bNaniteChanged && !bMatsChanged)
        {
            if (bEnableNanite) ++EnabledCount;
            continue;
        }

        if (bEnableNanite)
        {
            NS.bEnabled = true;
            NS.ShapePreservation = ENaniteShapePreservation::PreserveArea;
            NS.bExplicitTangents = true;
            NS.bLerpUVs = false; // Preserve packed UV1.x material kind IDs
            NS.FallbackTarget = ENaniteFallbackTarget::PercentTriangles;
            NS.FallbackPercentTriangles = 1.0f; // Keep LOD0 triangles & >=4 texcoords intact for fallback & tests
        }
        else if (NS.bEnabled)
        {
            NS.bEnabled = false;
            NS.ShapePreservation = ENaniteShapePreservation::None;
        }

        if (bNaniteChanged || (bEnableNanite && bForceRebuild))
        {
            TArray<FText> Errors;
            Mesh->Build(true, &Errors);
        }
        else
        {
            Mesh->PostEditChange();
        }
        if (!Mesh->GetRenderData() || Mesh->GetNumLODs() == 0 || Mesh->GetNumTriangles(0) == 0 || Mesh->GetNumTexCoords(0) < 4)
        {
            UE_LOG(LogTemp, Error, TEXT("OceanV16: mesh build failed validation on %s (LODs=%d Tris=%d UVs=%d)"),
                *Path, Mesh->GetNumLODs(), Mesh->GetNumLODs() ? Mesh->GetNumTriangles(0) : 0,
                Mesh->GetNumLODs() ? Mesh->GetNumTexCoords(0) : 0);
            return false;
        }

        UPackage* Pkg = Mesh->GetOutermost();
        Pkg->MarkPackageDirty();
        FSavePackageArgs SaveArgs;
        SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
        SaveArgs.SaveFlags = SAVE_NoError;
        const FString File = FPackageName::LongPackageNameToFilename(Path, FPackageName::GetAssetPackageExtension());
        if (!UPackage::SavePackage(Pkg, Mesh, *File, SaveArgs)) return false;
        if (bEnableNanite) ++EnabledCount;
    }

    UE_LOG(LogTemp, Display, TEXT("OceanV16: Nanite Foliage (PreserveArea) enabled on %d foliage meshes and v16 materials bound to all %d grove meshes"),
        EnabledCount, Targets.Num());
    return true;
}

bool PreparePilotSurfaces()
{
    using namespace photoreal;
    const bool Force=FParse::Param(FCommandLine::Get(),TEXT("ForcePilot"));
    for(const TCHAR* Set:{TEXT("Grass"),TEXT("Taro"),TEXT("Rock"),TEXT("Bamboo"),TEXT("SoilPath"),
                           TEXT("SoilLitter"),TEXT("SoilDamp"),TEXT("SoilMoisture")})
    {
        FString Prefix=Set;
        const bool Clamp=Prefix==TEXT("Taro") || Prefix==TEXT("Grass");
        const TCHAR* Endings[]={TEXT("_diff"),TEXT("_nor"),TEXT("_mask")};
        for(int32 I=Prefix==TEXT("SoilMoisture")?2:0;I<3;++I)
        {
            const FString File=TEXT("N1_")+Prefix+Endings[I];
            if(!ImportSurfacePng(TEXT("T_")+File,File+TEXT(".png"),I,Clamp,Clamp && I==2,Force)) return false;
        }
    }
    const FString Clay=TEXT("M_A2Clay");
    if(!FPaths::FileExists(AssetFile(Clay)))
    {
        auto* Mat=NewObject<UMaterial>(CreatePackage(*(Root+Clay)),*Clay,RF_Public|RF_Standalone|RF_Transactional);
        Mat->PreEditChange(nullptr);
        Mat->TwoSided=true;
        Mat->SetUsageByFlag(MATUSAGE_InstancedStaticMeshes,true);
        auto* Props=Mat->GetEditorOnlyData();
        Props->BaseColor.UseConstant=true;
        Props->BaseColor.Constant=FColor(151,151,151);
        Props->Roughness.UseConstant=true;
        Props->Roughness.Constant=.76f;
        if(!SaveAsset(Mat)) return false;
    }
    auto* Player=CreateMPC_PlayerInteraction(false);
    auto* Color=CreateRVT(TEXT("RVT_Terrain_Color"),ERuntimeVirtualTextureMaterialType::BaseColor_Normal_Specular,false);
    auto* Height=CreateRVT(TEXT("RVT_Terrain_Height"),ERuntimeVirtualTextureMaterialType::WorldHeight,false);
    return Player && Color && Height && BuildLeaves16(TEXT("M_Leaves16_N1"),false,Player,Force)
        && BuildTropics16(TEXT("M_Tropics16_N1"),false,Player,Color,Height,Force)
        && BuildCoast16(Force,TEXT("M_Coast16_N1"));
}
