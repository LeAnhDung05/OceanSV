from pathlib import Path
here=Path(__file__).resolve().parents[1]
a0=here.parent/'Trial/Source/OceanSurvival'
a2=here/'Trial/Source/OceanSurvival'
name='World/OceanWorld.h'
s=(a0/name).read_text().replace('#include "Scenery.h"','#include "Scenery.h"\n#include "../Visuals/PilotPlot.h"')
s=s.replace('    UPROPERTY() TObjectPtr<UMaterialInterface> GroundMaterial;', '''    // Only this working copy defaults to the integrated plot. -A2Stage=0 replays the control.
    int32 PilotStage=4;
    bool PilotClay=false, PilotLeafClay=false;
    float PilotSky=1.55f;
    pilot::Plot Plot;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> PilotPlant;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> PilotLeaf;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> PilotBlade;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> PilotLitter;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> PilotGround;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> PilotGrey;
    UPROPERTY() TObjectPtr<UMaterialInterface> GroundMaterial;''')
(a2/name).write_text(s)
name='World/OceanWorld.cpp'
s=(a0/name).read_text()
s=s.replace('    LeafMaterial=Dynamic(','''    FParse::Value(FCommandLine::Get(),TEXT("A2Stage="),PilotStage);
    FParse::Value(FCommandLine::Get(),TEXT("A2Salt="),Plot.Salt);
    FParse::Value(FCommandLine::Get(),TEXT("A2Sky="),PilotSky);
    PilotClay=FParse::Param(FCommandLine::Get(),TEXT("A2Clay"));
    PilotLeafClay=FParse::Param(FCommandLine::Get(),TEXT("A2LeafClay"));
    UE_LOG(LogTemp,Display,TEXT("A2 stage=%d salt=%d clay=%d leafClay=%d skylightFactor=%.3f"),PilotStage,Plot.Salt,PilotClay,PilotLeafClay,PilotStage>=4?PilotSky:1.f);
    if(PilotClay || PilotLeafClay || FParse::Param(FCommandLine::Get(),TEXT("A2FlatLeaf"))) PilotGrey=Dynamic(TEXT("M_A2Clay"));
    if(PilotStage>=1)
    {
        for(const char* Key:{"Bamboo","Taro","Sedge","ShadeGrass","FineGrass","Grass","MossSlab","DryLeaves3D"})
        {
            const auto Path=island::groveAsset(Key)+TEXT("_N1");
            auto* SM=LoadObject<UStaticMesh>(nullptr,*(Path+TEXT(".")+FPackageName::GetShortName(Path)));
            if(SM) GroveModels.Add(FName(*(FString(UTF8_TO_TCHAR(Key))+TEXT("_N1"))),SM);
            else UE_LOG(LogTemp,Error,TEXT("A2 missing %s"),*Path);
        }
    }
    if(PilotStage>=2)
    {
        PilotPlant=Dynamic(TEXT("M_Tropics16_N1"));
        PilotLeaf=Dynamic(TEXT("M_Leaves16_N1"));
        PilotGround=Dynamic(TEXT("M_Coast16_N1"));
        PilotBlade=Dynamic(TEXT("M_Leaves16_N1"));
        PilotLitter=Dynamic(TEXT("M_Leaves16_N1"));
        if(PilotBlade) PilotBlade->SetScalarParameterValue(TEXT("LeafClass"),1);
        if(PilotLitter) PilotLitter->SetScalarParameterValue(TEXT("LeafClass"),2);
        if(!PilotPlant || !PilotLeaf || !PilotGround || !PilotBlade || !PilotLitter)
            UE_LOG(LogTemp,Error,TEXT("A2 missing isolated parent material"));
    }
    LeafMaterial=Dynamic(''')
s=s.replace('                Terrain.upload(Patch);','''                // Keep a single ground surface. Move only triangles in the plot into section 1.
                if(PilotGround && PrimaryIsland && Terrain.P.Num() &&
                   Terrain.P[0].X<=-5400 && Terrain.P.Last().X>=-6600 &&
                   Terrain.P[0].Y<=-8500 && Terrain.P.Last().Y>=-9700)
                {
                    scenery::Mesh Inset;
                    TMap<int32,int32> Remap;
                    TArray<int32> Outside;
                    for(int32 I=0; I<Terrain.Indices.Num();I+=3)
                    {
                        auto* Tri=Terrain.Indices.GetData()+I;
                        const auto Center=(Terrain.P[Tri[0]]+Terrain.P[Tri[1]]+Terrain.P[Tri[2]])/300.;
                        if(!pilot::Inside({Center.X,Center.Y})) { Outside.Append(Tri,3); continue; }
                        for(int32 J=0;J<3;++J)
                        {
                            const int32 K=Tri[J];
                            if(!Remap.Contains(K))
                            {
                                const auto P=Terrain.P[K];
                                auto Paint=Terrain.Colors[K];
                                const double D=island::forestTrack({P.X*.01,P.Y*.01});
                                Paint.G=float(.02+.98*(1.-creek::ease(.58,1.72,D)));
                                Remap.Add(K,Inset.P.Num());
                                Inset.P.Add(P); Inset.Colors.Add(Paint); Inset.N.Add(Terrain.N[K]);
                                Inset.Tangents.Add(Terrain.Tangents[K]); Inset.UV.Add(Terrain.UV[K]);
                                Inset.Aux.Add(Terrain.Aux[K]); Inset.Field.Add(Terrain.Field[K]); Inset.Extra.Add(Terrain.Extra[K]);
                            }
                            Inset.Indices.Add(Remap.FindChecked(K));
                        }
                    }
                    Terrain.Indices=MoveTemp(Outside);
                    Patch->SetMaterial(1,PilotGround);
                    Inset.upload(Patch,false,1);
                    UE_LOG(LogTemp,Display,TEXT("A2 terrain %s section=1 vertices=%d triangles=%d outside=%d"),*Patch->GetName(),Inset.P.Num(),Inset.Indices.Num()/3,Terrain.Indices.Num()/3);
                }
                Terrain.upload(Patch);''')
s=s.replace('''    for(const auto& Stem:Stems)
    {
        auto& Batch=Group[Stem.name];
        Batch.Next.Emplace(FQuat(FVector::UpVector,Stem.angle),
                           scenery::point(Stem.position,Stem.base),FVector(Stem.scale));
    }''','''    int32 Inputs=0,Rejected=0,Debris=0;
    for(auto Stem:Stems)
    {
        std::string Key=Stem.name;
        FQuat Rotation(FVector::UpVector,Stem.angle);
        if(pilot::Inside(Stem.position))
        {
            ++Inputs;
            const bool Changed=Key=="Bamboo" || Key=="Taro" || Key=="MossSlab" || Key=="Grass" ||
                               Key=="FineGrass" || Key=="ShadeGrass" || Key=="Sedge";
            if(PilotStage>=3)
            {
                // Use eligible existing litter sites. Dry leaves conform to the local tangent.
                if(Key=="BambooMat" && island::forestTrack(Stem.position)>1.1 &&
                   island::forestTrack(Stem.position)<3.1)
                {
                    Stem.name="DryLeaves3D";
                    Key=Stem.name;
                    auto P=Stem.position;
                    const double dx=(ocean::terrain(P+ocean::V{.15,0})-ocean::terrain(P-ocean::V{.15,0}))/.3;
                    const double dy=(ocean::terrain(P+ocean::V{0,.15})-ocean::terrain(P-ocean::V{0,.15}))/.3;
                    const FVector Normal=FVector(-dx,-dy,1.).GetSafeNormal();
                    Rotation=FQuat::FindBetweenNormals(FVector::UpVector,Normal)*Rotation;
                    Stem.base=ocean::terrain(P)+.002;
                    Stem.scale=std::clamp(Stem.scale,.58,.88);
                }
                if(!Plot.Place(Stem)) { ++Rejected; continue; }
                if(Key=="DryLeaves3D") ++Debris;
                else Rotation=FQuat(FVector::UpVector,Stem.angle);
            }
            // Split the same local batches for the control, so the hue seed/order is comparable.
            if(Changed || Key=="DryLeaves3D") Key+=PilotStage>=1?"_N1":"_A0";
        }
        auto& Batch=Group[Key];
        Batch.Next.Emplace(Rotation,scenery::point(Stem.position,Stem.base),FVector(Stem.scale));
    }
    if(Inputs && FParse::Param(FCommandLine::Get(),TEXT("A2Audit")))
        UE_LOG(LogTemp,Display,TEXT("A2 placement floor=%d input=%d reject=%d output=%d dry=%d"),&Group==&Understory,Inputs,Rejected,Inputs-Rejected,Debris);''')
s=s.replace('                auto* Model=GroveModels.FindRef(FName(UTF8_TO_TCHAR(It->first.c_str()))).Get();','''                FString Key(UTF8_TO_TCHAR(It->first.c_str()));
                const bool TrialKey=Key.EndsWith(TEXT("_N1")) || Key.EndsWith(TEXT("_A0"));
                FString Species=TrialKey?Key.LeftChop(3):Key;
                auto* Model=GroveModels.FindRef(FName(*(Key.EndsWith(TEXT("_A0"))?Species:Key))).Get();''')
s=s.replace('                Batch.Component=Part;', '''                Batch.Component=Part;
                Part->InstancingRandomSeed=int32((FCrc::StrCrc32(*Species)^913754u)&0x7fffffff) | 1;''')
s=s.replace('                for(int32 I=0;I<Model->GetStaticMaterials().Num();++I)','''                if(PilotStage>=3 && TrialKey && (Species==TEXT("MossSlab") || Species==TEXT("DryLeaves3D")))
                {
                    Part->SetCastShadow(true);
                    Part->bAffectDistanceFieldLighting=Species==TEXT("MossSlab");
                }
                static const bool NoCanopyShadow=FParse::Param(FCommandLine::Get(),TEXT("A2NoCanopyShadow"));
                static const bool ShortWind=FParse::Param(FCommandLine::Get(),TEXT("A2ShortWind"));
                static const bool FlatLeaf=FParse::Param(FCommandLine::Get(),TEXT("A2FlatLeaf"));
                static const bool OldFloorShadow=FParse::Param(FCommandLine::Get(),TEXT("A2OldFloorShadow"));
                if(NoCanopyShadow && Model->GetStaticMaterials().ContainsByPredicate(
                    [](const FStaticMaterial& Slot){return Slot.MaterialSlotName==TEXT("Leaves");}))
                    Part->SetCastShadow(false);
                if(ShortWind) Part->WorldPositionOffsetDisableDistance=1000;
                if(OldFloorShadow && TrialKey && (Species==TEXT("MossSlab") || Species==TEXT("DryLeaves3D")))
                {
                    Part->SetCastShadow(false);
                    Part->bAffectDistanceFieldLighting=false;
                }
                for(int32 I=0;I<Model->GetStaticMaterials().Num();++I)''')
s=s.replace('                    Part->SetMaterial(I,Leaf?LeafMaterial.Get():PlantMaterial.Get());','''                    UMaterialInterface* Active=Leaf?LeafMaterial.Get():PlantMaterial.Get();
                    if(TrialKey && PilotStage>=2)
                    {
                        if(!Leaf) Active=PilotPlant.Get();
                        else if(Species==TEXT("Bamboo")) Active=PilotBlade.Get();
                        else if(Species==TEXT("DryLeaves3D")) Active=PilotLitter.Get();
                        else Active=PilotLeaf.Get();
                    }
                    if(Leaf && FlatLeaf && PilotGrey) Active=PilotGrey.Get();
                    if(TrialKey && (PilotClay || (PilotLeafClay && Species==TEXT("Taro")))) Active=PilotGrey.Get();
                    Part->SetMaterial(I,Active);''')
s=s.replace('    RefreshFloor(State,Rebuilt);','''    if(PilotStage>=3 && Rebuilt) Plot.Cache(State);
    RefreshFloor(State,Rebuilt);''')
s=s.replace('    UntilUpdate-=DeltaTime;', '''    if(PilotStage>=2 && Look && (LastTime!=State.time || LastRevision!=State.revision || LookSerial!=Look->Serial))
    {
        for(auto* M:{PilotLeaf.Get(),PilotBlade.Get(),PilotLitter.Get(),PilotPlant.Get(),PilotGround.Get()})
        {
            if(!M) continue;
            M->SetScalarParameterValue(TEXT("OceanTime"),float(State.time));
            M->SetScalarParameterValue(TEXT("Gale"),float(Weather.force));
            M->SetScalarParameterValue(TEXT("WindX"),float(Weather.wind.x));
            M->SetScalarParameterValue(TEXT("WindY"),float(Weather.wind.y));
            M->SetScalarParameterValue(TEXT("Moisture"),float(Weather.wet));
            M->SetScalarParameterValue(TEXT("Rainfall"),float(Weather.rain));
            M->SetScalarParameterValue(TEXT("Cloudiness"),float(Weather.cloud));
            M->SetScalarParameterValue(TEXT("BreezeScale"),Look->Breeze);
            M->SetScalarParameterValue(TEXT("LeafLight"),Look->Foliage);
            M->SetScalarParameterValue(TEXT("ReliefScale"),Look->Relief);
        }
    }
    UntilUpdate-=DeltaTime;''')
s=s.replace('    AmbientLight->SetIntensity(float(Fill)*Look->Skylight);','''    const double PlotWeight=creek::ease(0.,1.8,std::min(6.-std::abs(State.pos.x+60.),6.-std::abs(State.pos.y+91.)));
    AmbientLight->SetIntensity(float(Fill)*Look->Skylight*(PilotStage>=4?float(1.+(PilotSky-1.)*PlotWeight):1.f));''')
s=s.replace('FloorStems[Slot]=island::floorPatch(Id);','FloorStems[Slot]=Plot.Patch(Id);')
(a2/name).write_text(s)
