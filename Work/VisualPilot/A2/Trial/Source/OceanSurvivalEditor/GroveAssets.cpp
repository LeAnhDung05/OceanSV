#include "CoreMinimal.h"
#include "../OceanSurvival/Visuals/IslandArt.h"
#include "../OceanSurvival/Visuals/Grove.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "UObject/SavePackage.h"

namespace
{
bool GroveMesh(const char* Key,const island::Part& Part,UMaterialInterface* Wood,UMaterialInterface* Foliage,bool Pilot=false)
{
    const FString Path=island::groveAsset(Key)+(Pilot?TEXT("_N1"):TEXT(""));
    const FString File=FPackageName::LongPackageNameToFilename(Path,FPackageName::GetAssetPackageExtension());
    if(FPaths::FileExists(File)) return true;
    auto* Package=CreatePackage(*Path);
    auto* Mesh=NewObject<UStaticMesh>(Package,*FPackageName::GetShortName(Path),RF_Public|RF_Standalone|RF_Transactional);
    auto& Settings=Mesh->AddSourceModel().BuildSettings;
    Settings.bGenerateLightmapUVs=false;
    Settings.bRecomputeNormals=false;
    Settings.bRecomputeTangents=true;
    Settings.bUseMikkTSpace=false;
    Settings.bRemoveDegenerates=true;
    // The game provides its own collision and does not use baked lightmaps.
    Mesh->SetLightMapCoordinateIndex(0);
    FMeshDescription* Data=Mesh->CreateMeshDescription(0);
    FStaticMeshAttributes Attr(*Data);
    Attr.Register();
    auto Position=Attr.GetVertexPositions();
    auto UV=Attr.GetVertexInstanceUVs();
    UV.SetNumChannels(4);
    auto Normal=Attr.GetVertexInstanceNormals();
    auto Color=Attr.GetVertexInstanceColors();
    TArray<FVertexID> Points;
    Points.Reserve(int32(Part.points.size()));
    for(const auto& V:Part.points)
    {
        const auto Id=Data->CreateVertex();
        Points.Add(Id);
        Position.Set(Id,FVector3f(V.x,V.y,V.z));
    }
    FPolygonGroupID Groups[2];
    for(size_t I=0;I<Part.indices.size();I+=3)
    {
        const auto Kind=Part.points[Part.indices[I]].kind;
        const int Slot=(Kind==1 || Kind>=10)?1:0;
        if(Groups[Slot].GetValue()==INDEX_NONE)
        {
            auto Name=FName(Slot?TEXT("Leaves"):TEXT("Solid"));
            Groups[Slot]=Data->CreatePolygonGroup();
            Attr.GetPolygonGroupMaterialSlotNames().Set(Groups[Slot],Name);
            Mesh->GetStaticMaterials().Emplace(Slot?Foliage:Wood,Name,Name);
        }
        FVertexInstanceID Corners[3];
        for(int32 K=0;K<3;++K)
        {
            int32 Index=Part.indices[I+(K?3-K:0)];
            const auto& V=Part.points[Index];
            auto Id=Data->CreateVertexInstance(Points[Index]);
            Corners[K]=Id;
            const auto Wind=island::windWeight(!std::strcmp(Key,"DryLeaves3D")?"Litter":Key,{},V.z*.01,V.flex);
            Normal.Set(Id,FVector3f(V.nx,V.ny,V.nz));
            // StaticMeshBuilder packs vertex colours as sRGB. The island
            // palette stores mask bytes in linear space, as do procedural props.
            const auto Dye=FLinearColor::FromSRGBColor(FLinearColor(V.r,V.g,V.b,1.f).ToFColor(false));
            Color.Set(Id,FVector4f(Dye.R,Dye.G,Dye.B,1.f));
            UV.Set(Id,0,FVector2f(V.u,V.v));
            UV.Set(Id,1,FVector2f(V.kind,float(Wind.flutter)));
            UV.Set(Id,2,FVector2f::ZeroVector);
            UV.Set(Id,3,FVector2f(float(Wind.bend),0));
        }
        Data->CreateTriangle(Groups[Slot],Corners);
    }
    Mesh->CommitMeshDescription(0);
    // These LODs supplement the island-wide species swaps. Pick by
    // projected size so a nearby frond or a zoomed rock keeps its detail.
    const bool Stone=!std::strncmp(Key,"Stone",5) || !std::strcmp(Key,"MossSlab");
    const bool Woody=!std::strcmp(Key,"Bamboo") || !std::strcmp(Key,"Cinnamon") ||
        !std::strcmp(Key,"Fig") || !std::strcmp(Key,"Canopy");
    const bool Distant=std::strstr(Key,"Far")!=nullptr;
    if((Pilot && Part.indices.size()>=3*700) || Stone || Woody || Part.indices.size()>=3*1200 || (Distant && Part.indices.size()>=3*550))
    {
        Mesh->SetAutoComputeLODScreenSize(false);
        Mesh->GetSourceModel(0).ScreenSize.Default=1.f;
        const float Switch=Stone?.46f:(Woody?.69f:(Distant?.14f:.24f));
        for(int Level=1;Level<=2;++Level)
        {
            auto& Model=Mesh->AddSourceModel();
            Model.BuildSettings=Mesh->GetSourceModel(0).BuildSettings;
            Model.ReductionSettings.BaseLODModel=0;
            Model.ReductionSettings.PercentTriangles=Stone?(Level==1?.39f:.105f):(Level==1?.68f:.40f);
            Model.ScreenSize.Default=Level==1?Switch:Switch*.34f;
        }
    }
    TArray<FText> Errors;
    Mesh->Build(true,&Errors);
    if(!Mesh->GetRenderData() || !Mesh->GetNumLODs())
    {
        UE_LOG(LogTemp,Error,TEXT("Cannot build %s"),*Path);
        return false;
    }
    if(Mesh->GetNumLODs()>1)
        UE_LOG(LogTemp,Display,TEXT("OceanGrove LOD %s %d -> %d"),*Path,Mesh->GetNumTriangles(0),
            Mesh->GetNumTriangles(Mesh->GetNumLODs()-1));
    FAssetRegistryModule::AssetCreated(Mesh);
    Package->MarkPackageDirty();
    FSavePackageArgs Args;
    Args.TopLevelFlags=RF_Public|RF_Standalone;
    return UPackage::SavePackage(Package,Mesh,*File,Args);
}
}

bool PrepareGrove()
{
    TArray<uint8> Raw;
    island::Library Library;
    if(!FFileHelper::LoadFileToArray(Raw,*(FPaths::ProjectContentDir()/TEXT("Art/Island.osm"))) ||
       !Library.read(Raw.GetData(),Raw.Num())) return false;
    auto* Wood=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/OceanMaterials/M_Tropics15.M_Tropics15"));
    auto* Leaves=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/OceanMaterials/M_Leaves15.M_Leaves15"));
    if(!Wood || !Leaves) return false;
    for(const auto* Key:island::groveSpecies)
    {
        auto It=Library.parts.find(Key);
        if(It==Library.parts.end() || !GroveMesh(Key,It->second,Wood,Leaves)) return false;
    }
    return true;
}

// The existing Bamboo model contains eight independent, pre-leaning culms.
// Recover one culm at a time, including its own shoots, leaves and sheaths.
// Centre rings on the local Z axis so PCG owns the lean and its collision test.
bool PrepareOceanCulms()
{
    TArray<uint8> Raw;
    island::Library Library;
    if (!FFileHelper::LoadFileToArray(Raw,*(FPaths::ProjectContentDir()/TEXT("Art/Island.osm"))) ||
        !Library.read(Raw.GetData(),Raw.Num())) return false;
    auto* Wood=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/OceanMaterials/M_Tropics15.M_Tropics15"));
    auto* Leaves=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/OceanMaterials/M_Leaves15.M_Leaves15"));
    const auto It=Library.parts.find("Bamboo");
    if (!Wood || !Leaves || It==Library.parts.end()) return false;
    const island::Part& Group=It->second;
    TArray<uint32> Start;
    for (uint32 I=0; I<Group.points.size(); ++I)
        if (Group.points[I].kind==7 && Group.points[I].z<-80.f && (!I || Group.points[I-1].z>=-80.f))
            Start.Add(I);
    if (Start.Num()!=8) return false;
    Start.Add(Group.points.size());
    const char* Keys[]={"Bamboo_Culm","Bamboo_Culm_B","Bamboo_Culm_C"};
    int32 Model=0;
    for (int32 Index : {0,4,7})
    {
        const uint32 First=Start[Index], End=Start[Index+1];
        island::Part Single;
        Single.points.assign(Group.points.begin()+First,Group.points.begin()+End);
        if (Single.points.size()<672) return false;
        for (size_t I=0; I<Group.indices.size(); I+=3)
        {
            const bool Inside=Group.indices[I]>=First && Group.indices[I]<End;
            for (int K=0; K<3; ++K)
            {
                const uint32 V=Group.indices[I+K];
                if (Inside!=(V>=First && V<End)) return false;
                if (Inside) Single.indices.push_back(V-First);
            }
        }
        // highlands.py uses 21 nodes, four rings per node, eight vertices per ring.
        TArray<FVector> Axis;
        for (int Ring=0; Ring<84; ++Ring)
        {
            FVector P=FVector::ZeroVector;
            for (int K=0; K<8; ++K)
            {
                const auto& V=Single.points[Ring*8+K];
                if (V.kind!=7 || V.flex!=0) return false;
                P+=FVector(V.x,V.y,V.z);
            }
            Axis.Add(P/8.);
        }
        double Radius=0.;
        for (size_t I=0; I<Single.points.size(); ++I)
        {
            auto& V=Single.points[I];
            int K=1;
            while (K<Axis.Num()-1 && Axis[K].Z<V.z) ++K;
            const FVector D=Axis[K]-Axis[K-1];
            if (D.Z<=0.) return false;
            const FVector P=Axis[K-1]+D*FMath::Clamp((V.z-Axis[K-1].Z)/D.Z,0.,1.);
            V.x-=P.X;
            V.y-=P.Y;
            FVector N(V.nx,V.ny,V.nz);
            N.Z+=(D.X*N.X+D.Y*N.Y)/D.Z;
            N.Normalize();
            V.nx=N.X; V.ny=N.Y; V.nz=N.Z;
            if (I<672) Radius=FMath::Max(Radius,FVector2D(V.x,V.y).Size());
        }
        UE_LOG(LogTemp,Display,TEXT("OceanPCG: culm %d shaft radius %.3f cm, tip %.1f cm"),Model,Radius,Axis.Last().Z);
        if (Radius>9. || Single.indices.empty() || !GroveMesh(Keys[Model++],Single,Wood,Leaves)) return false;
    }
    return true;
}


bool PreparePilotGrove()
{
    island::Library Pilot;
    TArray<uint8> Bytes;
    if (!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectSavedDir()/TEXT("N1/Pilot.osm"))) ||
        !Pilot.read(Bytes.GetData(), Bytes.Num())) return false;
    auto* Solid=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/OceanMaterials/M_Tropics16_N1.M_Tropics16_N1"));
    auto* Leaves=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/OceanMaterials/M_Leaves16_N1.M_Leaves16_N1"));
    if (!Solid || !Leaves) return false;
    for(const char* Key:{"Bamboo","Taro","Grass","FineGrass","Sedge","ShadeGrass","MossSlab","DryLeaves3D"})
    {
        auto It=Pilot.parts.find(Key);
        if (It==Pilot.parts.end() || !GroveMesh(Key,It->second,Solid,Leaves,true)) return false;
        UE_LOG(LogTemp,Display,TEXT("A2 isolated %s_N1"),*island::groveAsset(Key));
    }
    return true;
}
