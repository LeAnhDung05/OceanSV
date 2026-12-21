// Commands available only in the isolated VisualPilot project.
#include "Editor.h"
#include "Engine/Level.h"
#include "Engine/TriggerBox.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "EngineUtils.h"
#include "FileHelpers.h"
#include "GameFramework/WorldSettings.h"
#include "Misc/PackageName.h"
#include "PlayInEditorDataTypes.h"

namespace
{
const FString PilotMap=TEXT("/Game/VisualPilot/L_A0_12m");
void Baseline(UWorld* W)
{
    int32 Count=0,Actors=0,External=0,PCG=0;
    for(TActorIterator<AActor> It(W);It;++It)
    {
        ++Actors;
        External+=It->IsPackageExternal();
        PCG+=It->GetClass()->GetName().Contains(TEXT("PCG"));
        TInlineComponentArray<UInstancedStaticMeshComponent*> Parts(*It);
        for(auto* P:Parts) Count+=P->GetInstanceCount();
        if(It->IsA<ACameraActor>() || It->IsA<ATriggerBox>())
            UE_LOG(LogTemp,Display,TEXT("A0 marker %s %s %s box=%s"),*It->GetActorLabel(),*It->GetActorLocation().ToString(),*It->GetActorRotation().ToString(),*It->GetComponentsBoundingBox(true).GetSize().ToString());
    }
    UE_LOG(LogTemp,Display,TEXT("A0 editor world=%s wp=%d externalLevel=%d externalActors=%d actors=%d instances=%d pcgActors=%d tags=%d"),
        *W->GetPathName(),W->IsPartitionedWorld(),W->PersistentLevel->IsUsingExternalActors(),External,Actors,Count,PCG,W->GetWorldSettings()->Tags.Num());
}
void CreatePilot()
{
    auto* Old=GEditor->GetEditorWorldContext().World();
    if(!Old || Old->GetOutermost()->IsDirty() || FPackageName::DoesPackageExist(PilotMap)) return;
    Baseline(Old);
    if(Old->IsPartitionedWorld() || Old->PersistentLevel->IsUsingExternalActors()) return;
    TArray<FString> Rows;
    if(!FFileHelper::LoadFileToStringArray(Rows,*(FPaths::ProjectSavedDir()/TEXT("VisualPilot/markers.txt")))) return;
    UWorld* W=UEditorLoadingAndSavingUtils::NewBlankMap(false);
    if(!W || W->IsPartitionedWorld() || W->PersistentLevel->IsUsingExternalActors()) return;
    auto* Bounds=W->SpawnActor<ATriggerBox>(FVector(-6000,-9100,600),FRotator::ZeroRotator);
    Bounds->SetActorLabel(TEXT("A0_12x12m"));
    auto* Box=Bounds->FindComponentByClass<UBoxComponent>();
    Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Box->SetGenerateOverlapEvents(false);
    Box->SetBoxExtent(FVector(600,600,500));
    for(auto& Row:Rows)
    {
        TArray<FString> A;
        if(Row.ParseIntoArrayWS(A)!=6) return;
        auto Num=[&](int I){return FCString::Atod(*A[I]);};
        auto* C=W->SpawnActor<ACameraActor>(FVector(Num(1),Num(2),Num(3)),FRotator(Num(4),Num(5),0));
        C->SetActorLabel(TEXT("A0_")+A[0]);
        C->GetCameraComponent()->SetFieldOfView(84);
        C->GetCameraComponent()->SetConstraintAspectRatio(false);
    }
    Baseline(W);
    bool Saved=UEditorLoadingAndSavingUtils::SaveMap(W,PilotMap);
    UE_LOG(LogTemp,Display,TEXT("A0 saved=%d %s"),Saved,*PilotMap);
}
void PlayPilot()
{
    auto* W=GEditor->GetEditorWorldContext().World();
    if(!W || GEditor->PlayWorld) return;
    Baseline(W);
    GEditor->RequestPlaySession(FRequestPlaySessionParams());
    FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Started=false](float) mutable {
        if(GEditor->PlayWorld)
        {
            Started=true;
            if(GEditor->PlayWorld->GetWorldSettings()->Tags.Contains(TEXT("A0Stop")))
                GEditor->RequestEndPlayMap();
        }
        else if(Started)
        {
            FPlatformMisc::RequestExit(false);
            return false;
        }
        return true;
    }),.5f);
}
FAutoConsoleCommand BuildA0(TEXT("A0Create"),TEXT("Create an isolated 12 m pilot level once"),FConsoleCommandDelegate::CreateStatic(CreatePilot));
FAutoConsoleCommand PlayA0(TEXT("A0PIE"),TEXT("Compare editor and Play In Editor"),FConsoleCommandDelegate::CreateStatic(PlayPilot));
}
