#include "IslandMaterials.h"
#include "SurfAtlas.h"
#include "Materials/MaterialExpressionTextureObject.h"
#include "CoreMinimal.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/Texture2D.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "MaterialEditingLibrary.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionWorldPosition.h"
#include "Materials/MaterialExpressionShadowReplace.h"
#include "Materials/MaterialExpressionPerInstanceCustomData.h"
#include "Materials/MaterialExpressionCameraVectorWS.h"
#include "Materials/MaterialExpressionSceneDepth.h"
#include "Materials/MaterialExpressionPixelDepth.h"
#include "Materials/MaterialExpressionTwoSidedSign.h"
#include "Materials/MaterialExpressionCustom.h"
#include "Materials/MaterialExpressionScalarParameter.h"
#include "Materials/MaterialExpressionTextureCoordinate.h"
#include "Materials/MaterialExpressionTextureSample.h"
#include "Materials/MaterialExpressionVertexColor.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"

namespace island_editor
{
const FString Root=TEXT("/Game/OceanMaterials/");

FString AssetFile(const FString& Name)
{
    return FPackageName::LongPackageNameToFilename(Root+Name,FPackageName::GetAssetPackageExtension());
}

bool Store(UObject* Object)
{
    Object->PostEditChange();
    FAssetRegistryModule::AssetCreated(Object);
    auto* Package=Object->GetOutermost();
    Package->MarkPackageDirty();
    FSavePackageArgs Options;
    Options.TopLevelFlags=RF_Public|RF_Standalone;
    return UPackage::SavePackage(Package,Object,*AssetFile(Object->GetName()),Options);
}

UTexture2D* Texture(const FString& Source,int32 Channel)
{
    const FString Name=TEXT("T_")+Source;
    if(FPaths::FileExists(AssetFile(Name)))
        return LoadObject<UTexture2D>(nullptr,*(Root+Name+TEXT(".")+Name));

    FImage Image;
    FString Filename=FPaths::ProjectContentDir()/TEXT("Art/Surfaces")/(Source+TEXT(".jpg"));
    if(!FImageUtils::LoadImage(*Filename,Image)) return nullptr;
    if(Image.Format!=ERawImageFormat::BGRA8 && Image.Format!=ERawImageFormat::G8) return nullptr;
    auto* Map=NewObject<UTexture2D>(CreatePackage(*(Root+Name)),*Name,RF_Public|RF_Standalone);
    Map->PreEditChange(nullptr);
    Map->Source.Init(Image.SizeX,Image.SizeY,1,1,
        Image.Format==ERawImageFormat::G8 ? TSF_G8 : TSF_BGRA8,Image.RawData.GetData());
    Map->SRGB=Channel==0;
    Map->CompressionSettings=Channel==0?TC_Default:(Channel==1?TC_Normalmap:TC_Masks);
    Map->AddressX=TA_Wrap;
    Map->AddressY=TA_Wrap;
    return Store(Map)?Map:nullptr;
}

// Store linear mask channels and let the GPU filter them through mipmaps.
// R = turbulence, G = bubble walls, B = voids, A = high-frequency speckle.
UTexture2D* Swash()
{
    const FString Name=TEXT("T_Surf15");
    if(FPaths::FileExists(AssetFile(Name)))
        return LoadObject<UTexture2D>(nullptr,*(Root+Name+TEXT(".")+Name));
    constexpr int Side=1024;
    TArray<FColor> Pixels;
    Pixels.SetNumUninitialized(Side*Side);
    for(int Y=0;Y<Side;++Y) for(int X=0;X<Side;++X)
    {
        auto N=surf::sample((X+.5)/Side,(Y+.5)/Side);
        Pixels[Y*Side+X]=FColor(uint8(255.*N.density),uint8(255.*N.edge),uint8(255.*N.core),uint8(255.*N.grain));
    }
    auto* Map=NewObject<UTexture2D>(CreatePackage(*(Root+Name)),*Name,RF_Public|RF_Standalone);
    Map->PreEditChange(nullptr);
    Map->Source.Init(Side,Side,1,1,TSF_BGRA8,reinterpret_cast<const uint8*>(Pixels.GetData()));
    Map->SRGB=false;
    Map->CompressionSettings=TC_Masks;
    Map->AddressX=TA_Wrap;
    Map->AddressY=TA_Wrap;
    return Store(Map)?Map:nullptr;
}

// Build material graphs from small independently testable custom-node programs.
// Each channel gets its own expression so unused calculations can be removed by the shader compiler.
struct Graph
{
    UMaterial* Mat;
    TArray<TPair<FString,UMaterialExpression*>> Links;
    int32 Row=0;
    int32 Output=0;

    explicit Graph(UMaterial* In) : Mat(In) {}

    template<class T> T* Node()
    {
        return CastChecked<T>(UMaterialEditingLibrary::CreateMaterialExpression(Mat,T::StaticClass(),-1120,Row++*220));
    }

    void Bind(const FString& Key,UMaterialExpression* Expression) { Links.Emplace(Key,Expression); }

    void Coords(const TCHAR* Key,int32 Index)
    {
        auto* Input=Node<UMaterialExpressionTextureCoordinate>();
        Input->CoordinateIndex=Index;
        Bind(Key,Input);
    }

    void Parameter(const TCHAR* Key,const TCHAR* ParameterName,float Initial=0.f)
    {
        auto* Input=Node<UMaterialExpressionScalarParameter>();
        Input->ParameterName=FName(ParameterName);
        Input->DefaultValue=Initial;
        Bind(Key,Input);
    }

    bool TextureSet(const FString& Key,const FString& Prefix,bool HiRes=false,bool Cutout=false)
    {
        const TCHAR* Layers[]={TEXT("diff"),TEXT("nor_dx"),TEXT("rough"),TEXT("alpha")};
        const TCHAR* Titles[]={TEXT("Tint"),TEXT("Bump"),TEXT("Rough"),TEXT("Mask")};
        for(int32 I=0;I<(Cutout?4:3);I++)
        {
            auto* Map=Texture(Prefix+TEXT("_")+Layers[I]+(HiRes?TEXT("_2k"):TEXT("_1k")),I);
            if(!Map) return false;
            auto* Input=Node<UMaterialExpressionTextureSample>();
            Input->Texture=Map;
            if(Key==TEXT("Rock"))
            {
                auto* CliffUV=Node<UMaterialExpressionTextureCoordinate>();
                CliffUV->CoordinateIndex=2;
                Input->Coordinates.Connect(0,CliffUV);
            }
            Input->SamplerType=I==0?SAMPLERTYPE_Color:(I==1?SAMPLERTYPE_Normal:SAMPLERTYPE_Masks);
            Bind(Key+Titles[I],Input);
        }
        return true;
    }

    UMaterialExpressionCustom* Program(const FString& Code,const FString& Expr,bool Vector,bool Vertex=false)
    {
        auto* Shader=CastChecked<UMaterialExpressionCustom>(UMaterialEditingLibrary::CreateMaterialExpression(
            Mat,UMaterialExpressionCustom::StaticClass(),-510,Output++*430));
        Shader->Description=Expr;
        Shader->OutputType=Vector?CMOT_Float3:CMOT_Float1;
        Shader->Code=Vertex?Code:(Code+TEXT("\nreturn ")+Expr+TEXT(";\n"));
        Shader->Inputs.Reset();
        for(auto& Pair:Links)
        {
            if(Expr==TEXT("ShadowMask") && Pair.Key!=TEXT("Coord") && Pair.Key!=TEXT("Attrib")
               && Pair.Key!=TEXT("FernMask") && Pair.Key!=TEXT("GrassMask")) continue;
            bool WindInput=Pair.Key==TEXT("BreezeScale") || Pair.Key==TEXT("WindX") || Pair.Key==TEXT("WindY") || Pair.Key==TEXT("Gale");
            if(Vertex && Pair.Key!=TEXT("AnchorPhase") && Pair.Key!=TEXT("PlantScale") && Pair.Key!=TEXT("WorldCM") && !WindInput && Pair.Key!=TEXT("Field") && Pair.Key!=TEXT("PhaseSeconds") &&
               Pair.Key!=TEXT("Attrib") && Pair.Key!=TEXT("Growth") && Pair.Key!=TEXT("Coord")) continue;
            if(!Vertex && (Pair.Key==TEXT("Growth") || Pair.Key==TEXT("AnchorPhase") || Pair.Key==TEXT("PlantScale"))) continue;
            auto& In=Shader->Inputs.AddDefaulted_GetRef();
            In.InputName=FName(*Pair.Key);
            In.Input.Connect(0,Pair.Value);
        }
        return Shader;
    }
};

bool Read(const FString& Name,FString& Text)
{
    FString Path=FPaths::ProjectDir()/TEXT("Source/OceanSurvivalEditor/Shading")/(Name+TEXT(".hlsl"));
    return FFileHelper::LoadFileToString(Text,*Path);
}

bool Build(const FString& Name,const FString& Pass,bool StaticDebris=false)
{
    // Never replace a material that has been edited in the Content Browser.
    if(FPaths::FileExists(AssetFile(Name)))
        return LoadObject<UMaterial>(nullptr,*(Root+Name+TEXT(".")+Name))!=nullptr;
    FString Source;
    if(!Read(Pass,Source)) return false;
    const bool Clouds=Pass==TEXT("Cirrus");
    const bool Ocean=Pass==TEXT("Water") || Pass==TEXT("Flow");
    auto* Mat=NewObject<UMaterial>(CreatePackage(*(Root+Name)),*Name,RF_Public|RF_Standalone|RF_Transactional);
    Mat->PreEditChange(nullptr);
    Mat->TwoSided=true;
    if(Pass==TEXT("Tropics")) Mat->SetUsageByFlag(MATUSAGE_SkeletalMesh,true);
    if(Pass==TEXT("Tropics") || Pass==TEXT("Leaves")) Mat->SetUsageByFlag(MATUSAGE_InstancedStaticMeshes,true);
    if(Clouds || Ocean)
    {
        Mat->BlendMode=BLEND_Translucent;
        Mat->bComputeFogPerPixel=true;
    }
    if(Pass==TEXT("Leaves"))
    {
        Mat->SetShadingModel(MSM_TwoSidedFoliage);
        Mat->BlendMode=BLEND_Masked;
        Mat->OpacityMaskClipValue=.43f;
    }
    if(Clouds) Mat->SetShadingModel(MSM_Unlit);
    if(Ocean)
    {
        Mat->TranslucencyLightingMode=TLM_SurfacePerPixelLighting;
        // Open water reflects objects that are mostly outside the screen.
        // Keep screen-space tracing for the enclosed, rock-lined creek.
        Mat->bScreenSpaceReflections=Pass==TEXT("Flow");
    }
    Graph G(Mat);
    G.Coords(TEXT("Coord"),0);
    if(!Clouds) G.Coords(TEXT("Attrib"),1);
    G.Parameter(TEXT("PhaseSeconds"),TEXT("OceanTime"));
    for(const TCHAR* Key:{TEXT("WindX"),TEXT("WindY"),TEXT("Gale"),TEXT("Rainfall"),TEXT("Moisture"),TEXT("Cloudiness")})
        G.Parameter(Key,Key);
    auto Control=[&](const TCHAR* Key){ G.Parameter(Key,Key,1.f); };
    if(Pass==TEXT("Water")) { Control(TEXT("ChopScale")); Control(TEXT("FoamScale")); }
    if(Pass==TEXT("Flow")) { Control(TEXT("WaterClarity")); Control(TEXT("SprayScale")); }
    if(Pass==TEXT("Leaves")) Control(TEXT("LeafLight"));
    if(Pass==TEXT("Coast")) Control(TEXT("ReliefScale"));
    if(Pass==TEXT("Tropics")) Control(TEXT("SkinLight"));
    if((Pass==TEXT("Tropics") || Pass==TEXT("Leaves")) && !StaticDebris) Control(TEXT("BreezeScale"));
    if(Ocean)
    {
        G.Bind(TEXT("BottomZ"),G.Node<UMaterialExpressionSceneDepth>());
        G.Bind(TEXT("SurfaceZ"),G.Node<UMaterialExpressionPixelDepth>());
        G.Bind(TEXT("Gaze"),G.Node<UMaterialExpressionCameraVectorWS>());
    }
    if(Ocean || Clouds)
        for(const TCHAR* Key:{TEXT("SunEast"),TEXT("SunNorth"),TEXT("SunHeight"),TEXT("Beam")}) G.Parameter(Key,Key);
    if(Ocean || Pass==TEXT("Coast"))
    {
        auto* Atlas=G.Node<UMaterialExpressionTextureObject>();
        Atlas->Texture=Swash();
        if(!Atlas->Texture) return false;
        Atlas->SamplerType=SAMPLERTYPE_Masks;
        G.Bind(TEXT("SurfAtlas"),Atlas);
    }
    if(Clouds) G.Parameter(TEXT("SolarFactor"),TEXT("Daylight"));
    if(Pass==TEXT("Water"))
    {
        G.Coords(TEXT("Field"),2);
        G.Bind(TEXT("Offshore"),G.Node<UMaterialExpressionVertexColor>());
        G.Bind(TEXT("FaceSign"),G.Node<UMaterialExpressionTwoSidedSign>());
        G.Parameter(TEXT("Immersed"),TEXT("Underwater"));
    }
    if(Pass==TEXT("Water")) G.Coords(TEXT("TileOrigin"),3);
    if(Pass==TEXT("Coast")) G.Coords(TEXT("Region"),3);
    auto* P=Mat->GetEditorOnlyData();
    if(Pass==TEXT("Coast"))
    {
        G.Bind(TEXT("BankMask"),G.Node<UMaterialExpressionVertexColor>());
        if(!G.TextureSet(TEXT("Sand"),TEXT("coast_sand_05"),true) ||
           !G.TextureSet(TEXT("Soil"),TEXT("forest_floor")) ||
           !G.TextureSet(TEXT("Rock"),TEXT("mossy_sandstone"),true) ||
           !G.TextureSet(TEXT("Mud"),TEXT("mud_forest"),true)) return false;
    }
    if(Pass==TEXT("Flow"))
    {
        G.Coords(TEXT("Field"),2);
        G.Coords(TEXT("XY"),3);
        FString Drift;
        if(!Read(TEXT("Drift"),Drift)) return false;
        P->WorldPositionOffset.Connect(0,G.Program(Drift,TEXT("Drift"),true,true));
        for(const TCHAR* Key:{TEXT("FootX"),TEXT("FootY"),TEXT("FootAge"),TEXT("FootPower"),
                              TEXT("LastX"),TEXT("LastY"),TEXT("LastAge"),TEXT("LastPower")})
            G.Parameter(Key,Key);
    }
    if(Pass==TEXT("Tropics"))
    {
        if(!G.TextureSet(TEXT("Bark"),TEXT("palm_tree_bark")) ||
           !G.TextureSet(TEXT("Canvas"),TEXT("fabric_pattern_05")) ||
           !G.TextureSet(TEXT("Crag"),TEXT("mossy_rock")) ||
           !G.TextureSet(TEXT("Scan"),TEXT("rock_moss_set_02"),true)) return false;
        G.Parameter(TEXT("Damp"),TEXT("WetSkin"));
    }
    if(Pass==TEXT("Leaves"))
    {
        if(!G.TextureSet(TEXT("Fern"),TEXT("fern_02"),true,true) ||
           !G.TextureSet(TEXT("Grass"),TEXT("grass_medium_02"),true,true)) return false;
    }
    if(Pass==TEXT("Tropics") || Pass==TEXT("Leaves"))
    {
        // Instance-local UVs stay identical across the grove. Evaluate gusts and
        // pigment in world space, before any vertex displacement is applied.
        auto* World=G.Node<UMaterialExpressionWorldPosition>();
        World->WorldPositionShaderOffset=WPT_ExcludeAllShaderOffsets;
        G.Bind(TEXT("WorldCM"),World);
        G.Bind(TEXT("Dye"),G.Node<UMaterialExpressionVertexColor>());
        if(!StaticDebris)
        {
            FString Wind;
            if(!Read(TEXT("Wind"),Wind)) return false;
            auto* Phase=G.Node<UMaterialExpressionPerInstanceCustomData>();
            Phase->DataIndex=0;
            G.Bind(TEXT("AnchorPhase"),Phase);
            auto* Scale=G.Node<UMaterialExpressionPerInstanceCustomData>();
            Scale->DataIndex=1;
            Scale->ConstDefaultValue=1.f;
            G.Bind(TEXT("PlantScale"),Scale);
            G.Coords(TEXT("Growth"),3);
            P->WorldPositionOffset.Connect(0,G.Program(Wind,TEXT("Wind"),true,true));
        }
    }
    auto* RGB=G.Program(Source,TEXT("SurfaceColor"),true);
    if(Clouds) P->EmissiveColor.Connect(0,RGB);
    else
    {
        P->BaseColor.Connect(0,RGB);
        P->Normal.Connect(0,G.Program(Source,TEXT("Slope"),true));
        P->Roughness.Connect(0,G.Program(Source,TEXT("Gloss"),false));
        if(Ocean)
        {
            P->Specular.UseConstant=true;
            P->Specular.Constant=.255f; // 0.08 * 0.255 = 0.0204 for air to water
        }
    }
    if(Pass==TEXT("Leaves"))
    {
        P->SubsurfaceColor.Connect(0,G.Program(Source,TEXT("Transmission"),true));
        // Keep cutout masks and wind motion in shadow maps. Leaf veins
        // and sub-pixel bites are useful only in the colour pass.
        FString Shade;
        if(!Read(TEXT("LeafShadow"),Shade)) return false;
        auto* Mask=G.Node<UMaterialExpressionShadowReplace>();
        Mask->Default.Connect(0,G.Program(Source,TEXT("Coverage"),false));
        Mask->Shadow.Connect(0,G.Program(Shade,TEXT("ShadowMask"),false));
        P->OpacityMask.Connect(0,Mask);
    }
    if(Clouds || Ocean) P->Opacity.Connect(0,G.Program(Source,TEXT("Alpha"),false));
    return Store(Mat);
}
}

bool PrepareIslandMaterials()
{
    using island_editor::Build;
    return Build(TEXT("M_Tropics15"),TEXT("Tropics")) && Build(TEXT("M_Coast15"),TEXT("Coast"))
        && Build(TEXT("M_Leaves15"),TEXT("Leaves"))
        && Build(TEXT("M_Flow15"),TEXT("Flow"))
        && Build(TEXT("M_Water15"),TEXT("Water")) && Build(TEXT("M_Cirrus15"),TEXT("Cirrus"));
}

bool PrepareStaticUnderstoryMaterials()
{
    using island_editor::Build;
    return Build(TEXT("M_Tropics15_Static"),TEXT("Tropics"),true)
        && Build(TEXT("M_Leaves15_Static"),TEXT("Leaves"),true);
}
