#include "CoreMinimal.h"
#include "ControlRigBlueprintLegacy.h"
#include "Rigs/RigHierarchyController.h"
#include "Components/SkeletalMeshComponent.h"
#include "Editor.h"
#include "EditorViewportClient.h"
#include "SEditorViewport.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "ToolMenus.h"
#include "UObject/UObjectIterator.h"
#include "Engine/SkeletalMesh.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/SWindow.h"
#include "Widgets/Docking/SDockTab.h"
#include "Framework/Docking/TabManager.h"
#include "ShaderCompiler.h"
#include "ImageUtils.h"

namespace gripeditor
{
constexpr auto Axe=TEXT("/Game/OceanRigs/CR_Riu_Phai.CR_Riu_Phai");
constexpr auto Spear=TEXT("/Game/OceanRigs/CR_Giao_Trai.CR_Giao_Trai");
constexpr auto Look=TEXT("/Game/OceanMaterials/DA_OceanLook.DA_OceanLook");

// Find the preview belonging to this asset only. Do not move the level camera.
FEditorViewportClient* ViewFor(USkeletalMesh* Mesh)
{
    if(!GEditor || !Mesh) return nullptr;
    for(TObjectIterator<USkeletalMeshComponent> It;It;++It)
    {
        if(It->GetSkeletalMeshAsset()!=Mesh) continue;
        UWorld* World=It->GetWorld();
        if(!World || World->WorldType!=EWorldType::EditorPreview) continue;
        for(auto* Client:GEditor->GetAllViewportClients())
            if(Client && Client->GetWorld()==World && Client->GetEditorViewportWidget()) return Client;
    }
    return nullptr;
}

void Open(const TCHAR* Path)
{
    if(!GEditor) return;
    auto* Asset=LoadObject<UObject>(nullptr,Path);
    auto* Editors=GEditor->GetEditorSubsystem<UAssetEditorSubsystem>();
    if(!Asset || !Editors) return;
    const bool AlreadyOpen=Editors->FindEditorForAsset(Asset,false)!=nullptr;
    if(!Editors->OpenEditorForAsset(Asset) || AlreadyOpen) return;
    auto* Blueprint=Cast<UControlRigBlueprint>(Asset);
    if(!Blueprint) return;
    const bool IsSpear=FCString::Strcmp(Path,Spear)==0;
    TWeakObjectPtr<UControlRigBlueprint> Weak=Blueprint;
    // Persona creates the viewport asynchronously, and initially frames the
    // entire spear. Focus the selected knuckle once the preview mesh exists.
    FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Weak,IsSpear,Attempts=0](float) mutable
    {
        if(!Weak.IsValid() || ++Attempts>32) return false;
        auto* Client=ViewFor(Weak->GetPreviewMesh());
        if(!Client) return true;
        const FVector Center=IsSpear?FVector(70.5,-7.6,-8.1):FVector(46.,17.1,-15.2);
        const FVector Eye=Center+(IsSpear?FVector(2.,10.,15.):FVector(-4.,-16.5,4.));
        if(auto* Editor=GEditor->GetEditorSubsystem<UAssetEditorSubsystem>()->FindEditorForAsset(Weak.Get(),false))
        {
            const FTabId HierarchyId(TEXT("RigHierarchy"));
            if(auto Tabs=Editor->GetAssociatedTabManager())
            {
                if(auto Tab=Tabs->FindExistingLiveTab(HierarchyId)) Tab->ActivateInParent(ETabActivationCause::SetDirectly);
                else Editor->InvokeTab(HierarchyId);
            }
        }
        Client->SetNearClipPlane(1.f);
        Client->SetViewLocation(Eye);
        Client->SetViewRotation((Center-Eye).Rotation());
        Client->SetLookAtLocation(Center);
        Client->Invalidate();
        Weak->GetHierarchyController()->SelectElement(FRigElementKey(TEXT("Index_02_CTRL"),ERigElementType::Control),true,true,false);
        UE_LOG(LogTemp,Display,TEXT("Ocean grip focused %s"),*Weak->GetName());
        return false;
    }),.25f);
}

void Menu()
{
    FToolMenuOwnerScoped Owner(FName(TEXT("OceanGripEditor")));
    auto* Tools=UToolMenus::Get()->ExtendMenu(TEXT("LevelEditor.MainMenu.Tools"));
    auto& Group=Tools->FindOrAddSection(TEXT("OceanSurvival"));
    Group.AddSubMenu(TEXT("OceanGripTools"),FText::FromString(TEXT("Ocean Survival")),
        FText::FromString(TEXT("Chỉnh bàn tay và đồ họa trong game")),
        FNewToolMenuDelegate::CreateLambda([](UToolMenu* Submenu)
        {
            auto& List=Submenu->AddSection(TEXT("Grips"),FText::FromString(TEXT("Ocean Survival")));
            auto Add=[&List](FName Id,const TCHAR* Label,const TCHAR* Tip,const TCHAR* Path)
            {
                List.AddMenuEntry(Id,FText::FromString(Label),FText::FromString(Tip),FSlateIcon(),
                    FUIAction(FExecuteAction::CreateLambda([Path](){Open(Path);})));
            };
            const TCHAR* Hint=TEXT("Chọn một khớp _CTRL. Chỉnh Initial trong Details, sau đó Compile, Save và chạy lại Play.");
            Add(TEXT("OceanAxe"),TEXT("Tay phải · Rìu đá"),Hint,Axe);
            Add(TEXT("OceanSpear"),TEXT("Tay trái · Giáo"),Hint,Spear);
            Add(TEXT("OceanLook"),TEXT("Đồ họa và tư thế cầm"),TEXT("Ánh sáng, rừng, mặt nước và vị trí bàn tay"),Look);
        }));
}

// Opt-in automation for a separate unattended editor. Only capture the
// Control Rig editor's own Slate window, never a desktop or another viewport.
void RigStills()
{
    if(!FApp::IsUnattended() || !FParse::Param(FCommandLine::Get(),TEXT("OceanRigStills"))) return;
    FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Index=0,Frame=0,Tries=0](float) mutable
    {
        if(++Tries>420 || Index>=2)
        {
            RequestEngineExit(TEXT("Ocean rig stills complete"));
            return false;
        }
        const TCHAR* Path=Index?Spear:Axe;
        if(Frame++==0) { Open(Path); return true; }
        if(Frame<15 || (GShaderCompilingManager && GShaderCompilingManager->IsCompiling())) return true;
        auto* BP=LoadObject<UControlRigBlueprint>(nullptr,Path);
        auto* Client=BP?ViewFor(BP->GetPreviewMesh()):nullptr;
        if(!Client) return true;
        auto& App=FSlateApplication::Get();
        auto Window=App.FindWidgetWindow(Client->GetEditorViewportWidget().ToSharedRef());
        if(!Window) return true;
        TArray<FColor> Pixels;
        FIntVector Size;
        if(!App.TakeScreenshot(Window.ToSharedRef(),Pixels,Size) || Pixels.Num()!=Size.X*Size.Y) return true;
        TArray64<uint8> PNG;
        FImageUtils::PNGCompressImageArray(Size.X,Size.Y,Pixels,PNG);
        const FString File=FPaths::ProjectSavedDir()/TEXT("IslandStills")/(BP->GetName()+TEXT(".png"));
        if(FFileHelper::SaveArrayToFile(PNG,*File))
            UE_LOG(LogTemp,Display,TEXT("Ocean Rig Editor saved %s (%d x %d)"),*File,Size.X,Size.Y);
        ++Index;
        Frame=0;
        return true;
    }),.4f);
}
}
