#include "OceanPrepareCommandlet.h"
#include "IslandMaterials.h"
#include "../OceanSurvival/OceanLook.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "HAL/FileManager.h"
#include "MaterialEditingLibrary.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionVertexColor.h"
#include "Misc/CoreDelegates.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"

#include "ToolMenus.h"
namespace gripeditor { void Menu(); void RigStills(); }
bool PrepareOceanRigs();
bool PrepareGrove();

namespace
{
// Only create missing assets. Artists can edit them later without losing changes.
bool MakeMaterial(const FString& Name, bool Luminous)
{
    const FString Path = TEXT("/Game/OceanMaterials/") + Name;
    const FString File = FPackageName::LongPackageNameToFilename(Path, FPackageName::GetAssetPackageExtension());
    if (FPaths::FileExists(File))
        return LoadObject<UMaterial>(nullptr, *(Path + TEXT(".") + Name)) != nullptr;

    UPackage* Package = CreatePackage(*Path);
    UMaterial* Mat = NewObject<UMaterial>(Package, *Name, RF_Public | RF_Standalone | RF_Transactional);
    Mat->PreEditChange(nullptr);
    Mat->TwoSided = true;
    if (Luminous) Mat->SetShadingModel(MSM_Unlit);
    UMaterialExpression* Color = UMaterialEditingLibrary::CreateMaterialExpression(
        Mat, UMaterialExpressionVertexColor::StaticClass(), -360, 0);
    if (!Color) return false;
    auto* Props = Mat->GetEditorOnlyData();
    if (Luminous) Props->EmissiveColor.Connect(0, Color);
    else Props->BaseColor.Connect(0, Color);
    Props->Roughness.UseConstant = true;
    Props->Roughness.Constant = .78f;
    Mat->PostEditChange();
    FAssetRegistryModule::AssetCreated(Mat);
    Package->MarkPackageDirty();
    FSavePackageArgs Args;
    Args.TopLevelFlags = RF_Public | RF_Standalone;
    Args.SaveFlags = SAVE_NoError;
    return UPackage::SavePackage(Package, Mat, *File, Args);
}

bool MakeLook()
{
    const FString Name=TEXT("DA_OceanLook");
    const FString Path=TEXT("/Game/OceanMaterials/")+Name;
    const FString File=FPackageName::LongPackageNameToFilename(Path,FPackageName::GetAssetPackageExtension());
    if(FPaths::FileExists(File)) return LoadObject<UOceanLook>(nullptr,*(Path+TEXT(".")+Name))!=nullptr;
    auto* Package=CreatePackage(*Path);
    auto* Look=NewObject<UOceanLook>(Package,*Name,RF_Public|RF_Standalone|RF_Transactional);
    FAssetRegistryModule::AssetCreated(Look);
    Package->MarkPackageDirty();
    FSavePackageArgs Args;
    Args.TopLevelFlags=RF_Public|RF_Standalone;
    return UPackage::SavePackage(Package,Look,*File,Args);
}

bool Prepare(bool bForceV16 = false)
{
    IFileManager::Get().MakeDirectory(*(FPaths::ProjectContentDir()/TEXT("OceanMaterials")), true);
    bool Ok = MakeLook() && MakeMaterial(TEXT("M_Shore"),false)
           && PrepareIslandMaterials()
           && PrepareStaticUnderstoryMaterials()
           && PreparePhotorealisticAssets(bForceV16)
           && MakeMaterial(TEXT("M_Light"),true);
    if (!Ok) UE_LOG(LogTemp, Error, TEXT("Cannot create or load /Game/OceanMaterials. Check Content write access."));
    return Ok;
}
}

class FOceanSurvivalEditorModule final : public IModuleInterface
{
    FDelegateHandle Init,MenuHandle;
public:
    virtual void StartupModule() override
    {
        if(!IsRunningCommandlet())
            MenuHandle=UToolMenus::RegisterStartupCallback(FSimpleMulticastDelegate::FDelegate::CreateStatic(&gripeditor::Menu));
        Init = FCoreDelegates::GetOnPostEngineInit().AddLambda([]()
        {
            if (GIsEditor && !IsRunningCommandlet()) { Prepare(); gripeditor::RigStills(); }
        });
    }
    virtual void ShutdownModule() override
    {
        FCoreDelegates::GetOnPostEngineInit().Remove(Init);
        if(MenuHandle.IsValid())
        {
            UToolMenus::UnRegisterStartupCallback(MenuHandle);
            UToolMenus::UnregisterOwner(FName(TEXT("OceanGripEditor")));
        }
    }
};
IMPLEMENT_MODULE(FOceanSurvivalEditorModule, OceanSurvivalEditor)

UOceanPrepareCommandlet::UOceanPrepareCommandlet()
{
    IsEditor = true;
    IsServer = false;
    IsClient = false;
    LogToConsole = true;
}
int32 UOceanPrepareCommandlet::Main(const FString& Params)
{
    if (FParse::Param(*Params,TEXT("N1Pilot")))
    {
        extern bool PreparePilotSurfaces();
        extern bool PreparePilotGrove();
        return PreparePilotSurfaces() && PreparePilotGrove() ? 0 : 1;
    }
    const bool bRebuildV16 = FParse::Param(*Params, TEXT("RebuildV16"));
    const bool bSkipNanite = FParse::Param(*Params, TEXT("NoNanite"));
    return Prepare(bRebuildV16) && PrepareGrove() && (bSkipNanite || PrepareNaniteFoliage(bRebuildV16)) && PrepareOceanRigs() ? 0 : 1;
}
