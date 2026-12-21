from pathlib import Path
d=Path(__file__).resolve().parents[1]
ref=d.parent/'Trial/Source/OceanSurvival/Gameplay'
here=d/'Trial/Source/OceanSurvival/Gameplay'
p='OceanPawn.cpp'
s=(ref/p).read_text().replace('const FString RunSlot=TEXT("BeyondTheHorizon_01");','''FString PilotSaveSlot()
{
#if !UE_BUILD_SHIPPING
    FString Mode;
    if(FParse::Param(FCommandLine::Get(),TEXT("A2Walk"))) return TEXT("Ocean_A2_Explore");
    if(FParse::Value(FCommandLine::Get(),TEXT("A0="),Mode) && Mode==TEXT("Check")) return TEXT("Ocean_A2_Readback");
#endif
    return TEXT("BeyondTheHorizon_01");
}''').replace('RunSlot,0','PilotSaveSlot(),0')
s=s.replace('    TitleView();','''    TitleView();
#if !UE_BUILD_SHIPPING
    if(FParse::Param(FCommandLine::Get(),TEXT("A2Walk")))
    {
        Page=EOceanScreen::Game;
        Framing=0;
        Session.pos={-54.562865,-90.475875};
        Session.z=ocean::terrain(Session.pos);
        Session.yaw=-2.9615927;
        Session.pitch=-.0125003;
        Session.time=105;
        UE_LOG(LogTemp,Display,TEXT("A2 walk separate slot=%s"),*PilotSaveSlot());
    }
#endif''',1)
(here/p).write_text(s)
p='A0Run.cpp'
s=(ref/p).read_text().replace('    if(R.Pass>=(Clip?1:3))', '''    static const bool Single=FParse::Param(FCommandLine::Get(),TEXT("A2Single"));
    if(R.Pass>=((Clip||Single)?1:3))''').replace('        UE_LOG(LogTemp,Display,TEXT("A0 warm','        if(Pending && R.Pass==0 && GetWorld()->GetTimeSeconds()<45.f) return;\n        UE_LOG(LogTemp,Display,TEXT("A0 warm')
s=s.replace('    if(Mode!=TEXT("Bench")','    if(Mode!=TEXT("Check") && Mode!=TEXT("Bench")')
s=s.replace('    PilotPose(-54.562865', '''    if(Mode==TEXT("Check"))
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
    PilotPose(-54.562865''',1)
s=s.replace('    const bool Clip=R.Mode==TEXT("Clip");','''    if(R.Mode==TEXT("Check"))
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
    const bool Clip=R.Mode==TEXT("Clip");''')
s=s.replace('#include "ContentStreaming.h"', '''#include "ContentStreaming.h"
#include "Engine/StaticMesh.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Materials/Material.h"''')
(here/p).write_text(s)
