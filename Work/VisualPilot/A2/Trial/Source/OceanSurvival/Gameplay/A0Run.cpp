// Trial copy only. A scripted first-person path, with no access to any save slot.
#include "A0Run.h"
#include "OceanPawn.h"
#if !UE_BUILD_SHIPPING
#include "../World/OceanWorld.h"
#include "Camera/CameraComponent.h"
#include "ContentStreaming.h"
#include "Engine/StaticMesh.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Materials/Material.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "ProfilingDebugging/CsvProfiler.h"
#include "UnrealClient.h"
#if WITH_EDITOR
#include "ShaderCompiler.h"
#endif

bool AOceanPawn::StartPilot()
{
    FString Mode;
    if(!FParse::Value(FCommandLine::Get(),TEXT("A0="),Mode)) return false;
    if(Mode!=TEXT("Check") && Mode!=TEXT("Bench") && Mode!=TEXT("Clip")
#if WITH_EDITOR
        && Mode!=TEXT("Still")
#endif
    ) return false;
    Pilot=MakeShared<FA0Run>();
    auto& R=*Pilot;
    R.Mode=Mode;
    R.Folder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("VisualPilot")/Mode);
    IFileManager::Get().MakeDirectory(*R.Folder,true);
    UE_LOG(LogTemp,Display,TEXT("A0 start %s path=%s world=%s partition=%d"),*Mode,*R.Folder,*GetWorld()->GetPathName(),GetWorld()->IsPartitionedWorld());
    Page=EOceanScreen::Game;
    Framing=2;
    Session.held=ocean::Count;
    Islands=GetWorld()->SpawnActor<AOceanWorld>();
#if WITH_EDITOR
    if(Mode==TEXT("Still"))
    {
        FFileHelper::LoadFileToStringArray(R.Plan,*(R.Folder/TEXT("plan.txt")));
        return true;
    }
#endif
    if(Mode==TEXT("Check"))
    {
        bool OK=false;
        const bool Read=FParse::Param(FCommandLine::Get(),TEXT("A2Read"));
        if(Read) OK=LoadRun();
        else
        {
            if(Session.target().source==0) Session.interact();
            Session.pos={-60.719006,-91.34};
            Session.yaw=-2.8215927;
            Session.pitch=-.4444928;
            Session.z=ocean::terrain(Session.pos);
            OK=SaveRun();
        }
        UE_LOG(LogTemp,Display,TEXT("A2 check read=%d ok=%d coconut=%d source0=%.5f pos=%.6f,%.6f"),
            Read,OK,int(Session.bag[ocean::Coconut]),Session.sources[0].backAt,Session.pos.x,Session.pos.y);
        Present(0);
        return true;
    }
    PilotPose(-54.562865,-90.475875,1.634759,-2.9615927,-.0125003,105,0);
    return true;
}

void AOceanPawn::PilotPose(double X,double Y,double Height,double Heading,double Pitch,double Clock,float Dt)
{
    Session.time=Clock;
    Session.pos={X,Y};
    Session.z=ocean::terrain(Session.pos)+Height-1.62;
    Session.yaw=Heading;
    Session.pitch=Pitch;
    Present(Dt);
    // Exact pose, suppress gait sway on the measuring rig.
    View->SetRelativeLocationAndRotation(FVector(0,0,162.),FRotator(FMath::RadiansToDegrees(Pitch),FMath::RadiansToDegrees(Heading),0));
    View->SetFieldOfView(84.f);
}

void AOceanPawn::PilotTick(float Dt)
{
    auto& R=*Pilot;
#if WITH_EDITOR
    if(GShaderCompilingManager && GShaderCompilingManager->IsCompiling()) return;
    if(R.Mode==TEXT("Still")) { ProbeFrame(Dt); return; }
#endif
    if(FScreenshotRequest::IsScreenshotRequested()) return;
    if(R.Mode==TEXT("Check"))
    {
        if(++R.Frame==100)
        {
            TInlineComponentArray<UInstancedStaticMeshComponent*> Parts(Islands.Get());
            for(auto* Part:Parts)
            {
                UStaticMesh* Mesh=Part->GetStaticMesh();
                if(!Mesh || !Mesh->GetName().EndsWith(TEXT("_N1"))) continue;
                for(int I=0;I<Part->GetNumMaterials();++I)
                {
                    auto* Mat=Part->GetMaterial(I);
                    UE_LOG(LogTemp,Display,TEXT("A2 playing %s count=%d slot=%d material=%s"),
                        *Mesh->GetName(),Part->GetInstanceCount(),I,*GetNameSafe(Mat?Mat->GetMaterial():nullptr));
                }
            }
            FScreenshotRequest::RequestScreenshot(R.Folder/TEXT("loaded.png"),false,false,false);
        }
        if(R.Frame>102) FPlatformMisc::RequestExit(false);
        return;
    }
    const bool Clip=R.Mode==TEXT("Clip");
    if(R.Saving.IsValid() && !R.Saving.IsReady()) return;
    static const bool Single=FParse::Param(FCommandLine::Get(),TEXT("A2Single"));
    if(R.Pass>=((Clip||Single)?1:3)) { FPlatformMisc::RequestExit(false); return; }
    if(R.Frame<100)
    {
        if(!R.Frame)
        {
            if(!Clip && !R.Pass) GEngine->Exec(GetWorld(),TEXT("stat unit"));
            ++Session.revision;
            PilotPose(-54.562865,-90.475875,1.634759,-2.9615927,-.0125003,105,Dt);
        }
        ++R.Frame;
        return;
    }
    if(R.Frame==100)
    {
        const int32 Pending=IStreamingManager::Get().GetRenderAssetStreamingManager().GetNumWantingResources();
        if(Pending && R.Pass==0 && GetWorld()->GetTimeSeconds()<45.f) return;
        UE_LOG(LogTemp,Display,TEXT("A0 warm pass=%d pending=%d viewport=%s"),R.Pass+1,Pending,*GetWorld()->GetGameViewport()->Viewport->GetSizeXY().ToString());
        if(!Clip)
        {
            FCsvProfiler::Get()->BeginCapture(-1,R.Folder,FString::Printf(TEXT("ue%d.csv"),R.Pass+1));
            R.Rows={TEXT("index,t_s,wall_ms,delta_ms,unit_ms,game_ms,draw_ms,gpu_ms,resident_bytes,wanting")};
            R.Rows.Reserve(1800);
        }
        R.Last=R.Start=FPlatformTime::Seconds();
    }
    const double Now=FPlatformTime::Seconds();
    const int32 N=R.Frame-100;
    const double Time=Clip?N/24.:Now-R.Start;
    if(!Clip && N)
    {
        auto* U=GetWorld()->GetGameViewport()->GetStatUnitData();
        const int32 Want=IStreamingManager::Get().GetRenderAssetStreamingManager().GetNumWantingResources();
        static uint64 Bytes=0;
        if(N%20==1) Bytes=FPlatformMemory::GetStats().UsedPhysical;
        R.Rows.Add(FString::Printf(TEXT("%d,%.6f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%llu,%d"),N,Time,
            (Now-R.Last)*1000.,Dt*1000.,U->RawFrameTime,U->RawGameThreadTime,U->RawRenderThreadTime,U->RawGPUFrameTime[0],Bytes,Want));
    }
    R.Last=Now;
    if(Time>=(Clip?10.:30.))
    {
        if(!Clip)
        {
            R.Saving=FCsvProfiler::Get()->EndCapture();
            FFileHelper::SaveStringArrayToFile(R.Rows,*(R.Folder/FString::Printf(TEXT("path%d.csv"),R.Pass+1)),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        }
        UE_LOG(LogTemp,Display,TEXT("A0 end pass=%d frames=%d seconds=%.3f"),R.Pass+1,N,Time);
        ++R.Pass;
        R.Frame=0;
        return;
    }
    // 0..6 approach, 6..10 pan across the understory, 10..20 return, 20..30 repeat.
    double T=Time<10.?Time:Time<20.?20.-Time:Time-20.;
    const double A=FMath::SmoothStep(0.,6.,T);
    const double Pan=FMath::SmoothStep(6.,8.,T)-2.*FMath::SmoothStep(8.,10.,T);
    PilotPose(FMath::Lerp(-54.562865,-60.719006,A),FMath::Lerp(-90.475875,-91.340000,A),
        FMath::Lerp(1.634759,1.427176,A),FMath::Lerp(-2.9615927,-2.8215927,A)+.65*Pan,
        FMath::Lerp(-.0125003,-.4444928,A),105.+Time,Clip?1.f/24.f:Dt);
    if(Clip) FScreenshotRequest::RequestScreenshot(R.Folder/FString::Printf(TEXT("move%04d.png"),N),false,false,false);
    ++R.Frame;
}
#endif
