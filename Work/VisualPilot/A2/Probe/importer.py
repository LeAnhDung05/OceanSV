from pathlib import Path
here=Path(__file__).resolve().parents[1]
base=here.parent/'Trial/Source/OceanSurvivalEditor'
dest=here/'Trial/Source/OceanSurvivalEditor'
def write(name,s): (dest/name).write_text(s)
file='OceanPrepareCommandlet.cpp'
s=(base/file).read_text()
s=s.replace('    const bool bRebuildV16', '''    if (FParse::Param(*Params,TEXT("N1Pilot")))
    {
        extern bool PreparePilotSurfaces();
        extern bool PreparePilotGrove();
        return PreparePilotSurfaces() && PreparePilotGrove() ? 0 : 1;
    }
    const bool bRebuildV16''')
write(file,s)
file='GroveAssets.cpp'
s=(base/file).read_text().replace('UMaterialInterface* Foliage)','UMaterialInterface* Foliage,bool Pilot=false)').replace('Path=island::groveAsset(Key);','Path=island::groveAsset(Key)+(Pilot?TEXT("_N1"):TEXT(""));')
s=s.replace('const auto Wind=island::windWeight(Key,{},V.z*.01,V.flex);','const auto Wind=island::windWeight(!std::strcmp(Key,"DryLeaves3D")?"Litter":Key,{},V.z*.01,V.flex);')
s=s.replace('if(Stone || Woody ||','if((Pilot && Part.indices.size()>=3*700) || Stone || Woody ||')
s+='''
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
'''
write(file,s)
file='OceanPhotorealisticAssets.cpp'
s=(base/file).read_text().replace('const FString Filename = FPaths::ProjectContentDir() / TEXT("Art/Surfaces") / PngFileName;', '''const FString Filename = AssetName.StartsWith(TEXT("T_N1_"))
        ? FPaths::ProjectSavedDir() / TEXT("N1") / PngFileName
        : FPaths::ProjectContentDir() / TEXT("Art/Surfaces") / PngFileName;''')
s=s.replace('    UMaterialExpressionCustom* Program(','''    // N1 only. Preserve the original material graph and its shared wind/RVT interfaces.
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

    UMaterialExpressionCustom* Program(''')
s=s.replace('&& Link.Key != TEXT("CanopyMask")) continue;', '''&& Link.Key != TEXT("CanopyMask") && Link.Key != TEXT("LeafMask")
                && Link.Key != TEXT("LeafClass")) continue;''')
s=s.replace('bool BuildCoast16(bool bForceRebuild)\n{\n    const FString Name = TEXT("M_Coast16");','bool BuildCoast16(bool bForceRebuild,const FString& Name=TEXT("M_Coast16"))\n{')
for n in ('Leaves','Tropics','Coast'):
    start=s.index('bool Build'+n+'16(')
    end=s.index('\n}',start)
    part=s[start:end]
    pilot='Name.EndsWith(TEXT("_N1"))'
    part=part.replace('    Mat->SetUsageByFlag(MATUSAGE_Nanite, true);','    if (!'+pilot+') Mat->SetUsageByFlag(MATUSAGE_Nanite, true);')
    part=part.replace('    Mat->SetUsageByFlag(MATUSAGE_SkeletalMesh, true);','    if (!'+pilot+') Mat->SetUsageByFlag(MATUSAGE_SkeletalMesh, true);')
    insert={'Leaves':'''        if(!G.PilotSet(TEXT("Leaf"),TEXT("Taro"),true) ||
           !G.PilotSet(TEXT("Grass"),TEXT("Grass"),true) ||
           !G.PilotMap(TEXT("GrassRough"),TEXT("Grass_mask"))) return false;
        // 0 = Taro and grass. 1 = Bamboo crown leaves, 2 = DryLeaves3D (both shaded with real 2K veins/normals inside Leaves16.hlsl!).
        G.Parameter(TEXT("LeafClass"),TEXT("LeafClass"),0.f);
        ShadowCode+=TEXT("\\nif(Attrib.x<9.5 && LeafClass<0.5 && Coord.y>=-0.005) ShadowMask=LeafMask.r;\\n");
        // Bound animated grass displacement including the player push to the exclusion envelope.
        WindCode.ReplaceInline(TEXT("return windWPO + bendWPO;"),TEXT("float3 disp=windWPO+bendWPO; if(Attrib.x>10.5 && Attrib.x<11.5) disp.xy*=min(1.0,4.95*PlantScale/max(0.001,length(disp.xy))); return disp;"));''',
    'Tropics':'''        if(!G.PilotSet(TEXT("Bamboo"),TEXT("Bamboo"),true) ||
           !G.PilotSet(TEXT("Crag"),TEXT("Rock")) ||
           !G.PilotMap(TEXT("CragBumpDetail"),TEXT("Rock_nor"),DetailUV)) return false;''',
    'Coast':'''        auto* Macro=G.Node<UMaterialExpressionTextureCoordinate>();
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
           !G.PilotMap(TEXT("MoistControl"),TEXT("SoilMoisture_mask"),Macro)) return false;'''}[n]
    before='    auto* ColExpr =' if n=='Coast' else '    auto* P = Mat->GetEditorOnlyData();'
    assert before in part
    part=part.replace(before,'''    if (Name.EndsWith(TEXT("_N1")))
    {
        if (!FFileHelper::LoadFileToString(Source,*(FPaths::ProjectSavedDir()/TEXT("N1/'''+n+'''16.hlsl")))) return false;
'''+insert+'''
    }
'''+before,1)
    s=s[:start]+part+s[end:]
s+='''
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
'''
write(file,s)
