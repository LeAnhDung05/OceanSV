#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Core/Survival.h"
#include "OceanLook.h"
#include "ControlRig.h"
#include "Rigs/RigHierarchy.h"
#include "Visuals/FingerSkin.h"
#include "Visuals/Grove.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Misc/PackageName.h"
#include "Visuals/FingerPose.h"
#include "Math/Float16.h"
#include "World/Scenery.h"
#include "Materials/MaterialInterface.h"
#include "Misc/AutomationTest.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOceanAssetTest,"OceanSurvival.Content.Required",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FOceanAssetTest::RunTest(const FString& Parameters)
{
    TestNotNull(TEXT("Editable look"),LoadObject<UOceanLook>(nullptr,TEXT("/Game/OceanMaterials/DA_OceanLook.DA_OceanLook")));
    for(const TCHAR* Name:{TEXT("M_Shore"),TEXT("M_Tropics15"),TEXT("M_Leaves15"),TEXT("M_Coast15"),TEXT("M_Water15"),TEXT("M_Flow15"),TEXT("M_Cirrus15"),TEXT("M_Light")})
    {
        const FString Asset=FString::Printf(TEXT("/Game/OceanMaterials/%s.%s"),Name,Name);
        TestNotNull(*Asset, LoadObject<UMaterialInterface>(nullptr,*Asset));
    }
    auto* Surf=LoadObject<UTexture2D>(nullptr,TEXT("/Game/OceanMaterials/T_Surf15.T_Surf15"));
    TestTrue(TEXT("Linear foam and sand masks"),Surf && !Surf->SRGB && Surf->Source.GetSizeX()==1024);
    for(const char* Key:island::groveSpecies)
    {
        const FString Path=island::groveAsset(Key);
        const FString Asset=Path+TEXT(".")+FPackageName::GetShortName(Path);
        auto* Mesh=LoadObject<UStaticMesh>(nullptr,*Asset);
        if(!TestNotNull(*Asset,Mesh)) continue;
        TestTrue(*Path,Mesh->GetNumLODs()>0 && Mesh->GetNumTriangles(0)>0 && Mesh->GetNumTexCoords(0)>=4);
        if(!std::strncmp(Key,"Stone",5))
            TestTrue(TEXT("Each river stone reduces to less than 20% of its original geometry"),
                Mesh->GetNumLODs()==3 && Mesh->GetNumTriangles(2)*5<Mesh->GetNumTriangles(0));
        for(int32 LOD=1;LOD<Mesh->GetNumLODs();++LOD)
            TestTrue(*Asset,Mesh->GetNumTriangles(LOD)>0 && Mesh->GetNumTriangles(LOD)<=Mesh->GetNumTriangles(LOD-1)
                            && Mesh->GetNumTexCoords(LOD)>=4);
        for(const auto& Slot:Mesh->GetStaticMaterials())
            TestTrue(*Asset,Slot.MaterialInterface && (Slot.MaterialSlotName==TEXT("Leaves") || Slot.MaterialSlotName==TEXT("Solid")));
    }
    for(const TCHAR* Name:{TEXT("Interface12.png"),TEXT("camp.jpg"),TEXT("storm.jpg"),TEXT("archipelago.jpg"),TEXT("chart.png"),TEXT("Fingers.osf"),TEXT("Island.osm")})
    {
        FString Filename=FPaths::ProjectContentDir()/TEXT("Art")/Name;
        TestTrue(*Filename,FPaths::FileExists(Filename));
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOceanRigTest,"OceanSurvival.ControlRig.Fingers",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FOceanRigTest::RunTest(const FString& Parameters)
{
    using namespace oceanhand;
    FHands Hands;
    island::Library Models;
    TArray<uint8> Bytes;
    if(!TestTrue(TEXT("Binding data"), Hands.Load() &&
       FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Art/Island.osm"))) &&
       Models.read(Bytes.GetData(),Bytes.Num()))) return false;
    for(bool Spear:{false,true})
    {
        UControlRig* Rig=EvaluateGrip(GetTransientPackage(),Spear);
        if(!TestNotNull(Spear?TEXT("Spear rig"):TEXT("Axe rig"),Rig)) return false;
        auto* H=Rig->GetHierarchy();
        auto Transform=[H](int I){return H->GetGlobalTransform(FRigElementKey(Bone(I),ERigElementType::Bone));};
        const auto& Bind=Hands.Bind[Spear?1:0];
        scenery::Mesh Base;
        Base.asset(Models,Spear?"Thrust":"Grip");
        int First=Spear?int32(Models.parts.at("Grip").points.size()):0;
        if(!TestEqual(TEXT("Vertex count"),Base.P.Num()-First,Bind.Vertices.Num())) return false;
        for(int I=1;I<=Joints;++I)
        {
            FRigElementKey Key(Control(I),ERigElementType::Control);
            if(!TestTrue(*Key.Name.ToString(),H->Contains(Key))) return false;
            FTransform Before=Transform(I);
            int Other=I<=3?4:1;
            const auto Anchor=Transform(Other);
            TestTrue(TEXT("Bind pivot"),H->GetInitialGlobalTransform(FRigElementKey(Bone(I),ERigElementType::Bone))
                .GetLocation().Equals(Bind.Pivots[I],.001));
            auto Original=H->GetControlValue(Key);
            auto Change=Original.Get<FVector3f>();
            Change.Y+=12;
            H->SetControlValue(Key,FRigControlValue::Make(Change),ERigControlValueType::Current);
            Rig->Evaluate_AnyThread();
            TestFalse(*Bone(I).ToString(),Before.GetRotation().Equals(Transform(I).GetRotation(),.001));
            TestTrue(TEXT("Stationary pivot"),Before.GetLocation().Equals(Transform(I).GetLocation(),.001));
            TestTrue(TEXT("Fixed tool"),Transform(0).Equals(FTransform::Identity,.001));
            TestTrue(TEXT("Other finger isolated"),Transform(Other).Equals(Anchor,.001));
            scenery::Mesh Posed=Base;
            PoseGrip(Posed,First,Spear,Rig);
            scenery::Mesh Rest=Base;
            H->SetControlValue(Key,Original,ERigControlValueType::Current);
            Rig->Evaluate_AnyThread();
            PoseGrip(Rest,First,Spear,Rig);
            int Changed=0,Tip=0;
            const int Last=((I-1)/3+1)*3;
            for(int J=0;J<Bind.Vertices.Num();++J)
                if(!Posed.P[J+First].Equals(Rest.P[J+First],.001))
                {
                    ++Changed;
                    if(Bind.Vertices[J].Bones[0]==Last && Bind.Vertices[J].Weights[0]>.999f) ++Tip;
                }
            TestTrue(TEXT("Distal pad and nail follow the chain"),Tip>=100);
            TestTrue(TEXT("Skin follows selected joint"),Changed>25);
            TestTrue(TEXT("Restored"),Before.Equals(Transform(I),.001));
        }
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOceanGeometryTest,"OceanSurvival.Geometry.Buffers",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FOceanGeometryTest::RunTest(const FString& Parameters)
{
    const auto Valid=[](const scenery::Mesh& Part)
    {
        if(Part.P.IsEmpty() || Part.P.Num()!=Part.N.Num() || Part.P.Num()!=Part.Colors.Num()) return false;
        if(Part.Indices.IsEmpty() || Part.Indices.Num()%3!=0) return false;
        for(int32 Id:Part.Indices) if(!Part.P.IsValidIndex(Id)) return false;
        for(auto& Position:Part.P) if(Position.ContainsNaN()) return false;
        return true;
    };
    ocean::Game Session;
    for(const auto& Island:ocean::islands)
    {
        scenery::LandGrid Grid(Island);
        TArray<FVector> Border;
        Border.SetNum(Grid.North.Num());
        int32 Triangles=0;
        for(int Y=0;Y<Grid.East.Num()-1;Y+=scenery::LandGrid::Cells)
        {
            TArray<FVector> Previous;
            for(int X=0;X<Grid.North.Num()-1;X+=scenery::LandGrid::Cells)
            {
                scenery::Mesh Land;
                Land.land(Grid,X,Y);
                if(!TestTrue(TEXT("Terrain buffers"),Valid(Land) && Land.P.Num()==Land.Field.Num() &&
                    Land.P.Num()==Land.Extra.Num())) return false;
                const int Row=FMath::Min(scenery::LandGrid::Cells+1,Grid.North.Num()-X);
                Triangles+=Land.Indices.Num()/3;
                for(int I=0;I<Row;I++)
                {
                    // The previous tile already replaced its shared corner.
                    if(Y && (!X || I) && !TestTrue(TEXT("East seam"),Land.P[I]==Border[X+I])) return false;
                    Border[X+I]=Land.P[Land.P.Num()-Row+I];
                }
                const int Rows=Land.P.Num()/Row;
                if(!X) Previous.SetNum(Rows);
                for(int I=0;I<Rows;I++)
                {
                    if(X && !TestTrue(TEXT("North seam"),Land.P[I*Row]==Previous[I])) return false;
                    Previous[I]=Land.P[(I+1)*Row-1];
                }
            }
        }
        TestEqual(TEXT("Exact terrain coverage"),Triangles,2*(Grid.North.Num()-1)*(Grid.East.Num()-1));
    }
    island::Library Models;
    TArray<uint8> Bytes;
    if(!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Art/Island.osm"))) ||
       !Models.read(Bytes.GetData(),Bytes.Num()))
    {
        AddError(TEXT("Missing or corrupt Island.osm"));
        return false;
    }
    TestTrue(TEXT("Separate wrist ranges"),Models.parts.at("Thrust").points.size()==
        Models.parts.at("Grip").points.size()+Models.parts.at("Left").points.size());
    for(const auto& Pair:Models.parts)
    {
        scenery::Mesh Detail;
        Detail.asset(Models,Pair.first.c_str(),{30,12},.5,.62,.85);
        TestTrue(TEXT("Transformed art buffers"),Valid(Detail) && Detail.P.Num()==Detail.Tangents.Num() &&
            Detail.P.Num()==Detail.UV.Num() && Detail.P.Num()==Detail.Extra.Num() && Detail.P.Num()==Detail.Aux.Num() && Detail.P.Num()==Detail.Field.Num());
    }
    scenery::SeaMesh A,B;
    scenery::Mesh Props;
    scenery::Mesh River;
    River.watercourse(Session);
    TestTrue(TEXT("Stream, falls and spray"),Valid(River) && River.P.Num()==River.Aux.Num() && River.P.Num()==River.UV.Num() &&
        River.P.Num()==River.Field.Num() && River.P.Num()==River.Extra.Num());
    A.waves(Session.pos,0);
    B.waves({128,600},7);
    TestTrue(TEXT("Constant wave topology"),Valid(A) && Valid(B) && A.Indices==B.Indices);
    if(!TestTrue(TEXT("Split water coordinates"),A.P.Num()==A.Extra.Num() && B.P.Num()==B.Extra.Num() &&
        A.P.Num()==A.UV.Num() && B.P.Num()==B.UV.Num())) return false;
    auto Quantized=[](double Value) { return double(float(FFloat16(float(Value)))); };
    for(int32 Index=0;Index<B.P.Num();Index+=47)
    {
        FVector2D Local=B.UV[Index],Tile=B.Extra[Index];
        FVector2D Projected(Quantized(Local.X)+Quantized(Tile.X),Quantized(Local.Y)+Quantized(Tile.Y));
        FVector2D Expected(B.P[Index].X*.01,B.P[Index].Y*.01);
        if(!TestTrue(TEXT("Half precision sea coordinates within 3 mm"),Projected.Equals(Expected,.003))) return false;
    }
    TestTrue(TEXT("Swell derivatives"),A.P.Num()==A.Field.Num() && B.P.Num()==B.Field.Num());
    for(int32 Index=0;Index<A.Field.Num();Index+=79)
    {
        auto Slope=A.Field[Index];
        auto Expected=FVector(-Slope.X,-Slope.Y,1.).GetSafeNormal();
        TestTrue(TEXT("Wave normal matches the displacement field"),A.N[Index].Equals(Expected,1.e-6));
    }
    // Reuse and move across a cell, including a reversal of the time of day.
    for(double Offset:{0.,.01,.27,-.39})
    {
        const ocean::V Eye=Session.pos+ocean::V{Offset,Offset*.53};
        const double Clock=233.+Offset;
        A.waves(Eye,Clock);
        scenery::SeaMesh Fresh;
        Fresh.waves(Eye,Clock);
        TestTrue(TEXT("Cached sea equals fresh grid"),A.P==Fresh.P && A.Field==Fresh.Field &&
            A.Aux==Fresh.Aux && A.UV==Fresh.UV && A.Extra==Fresh.Extra && A.Indices==Fresh.Indices);
        const int32 Mid=A.P.Num()/2;
        const auto Check=island::sampleWater({A.P[Mid].X*.01,A.P[Mid].Y*.01},Clock);
        TestTrue(TEXT("Center matches physics"),std::abs(100.*Check.height-A.P[Mid].Z)<1.e-6 &&
            std::abs(A.Aux[Mid].X-Check.depth)<1.e-6);
    }
    for(ocean::V Eye:{ocean::V{-63.,-90.},ocean::V{-22.,-75.},ocean::V{128.,600.}})
    {
        B.waves(Eye,303.);
        scenery::SeaMesh Fresh;
        Fresh.waves(Eye,303.);
        TestTrue(TEXT("Shore, dry land and deep water restore identical normals and depth"),
            B.N==Fresh.N && B.P==Fresh.P && B.Field==Fresh.Field && B.Aux==Fresh.Aux);
    }
    for(int I=0;I<13;I++) Props.resource(Session.sources[I]);
    for(auto Kind:{ocean::Fire,ocean::Raft,ocean::Hut}) Props.building({Kind,Session.pos,1.0},0);
    TestTrue(TEXT("Prop buffers"),Valid(Props));
    return true;
}
#endif
