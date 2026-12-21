#pragma once

// Mesh names shared by the authoring commandlet, runtime and asset checks.
// Props and limbs keep their deformable or interactive meshes.
namespace island
{
inline constexpr const char* groveSpecies[]={
    "Palm0","Palm1","Palm2","PalmFar","Grass","Canopy","CanopyFar","Fern","Banana","Heliconia","Boulder",
    "Climber","Bamboo","BambooFar","Cinnamon","CinnamonFar","Thicket","ThicketFar","BrushFar",
    "Crag","Cliff","Taro","BirdFern","Liana","Fig","FigFar","Litter","Gravel","StoneA","StoneB","StoneC","StoneD",
    "WildFern","WildFernB","WildFernC","GrassA","GrassB","GrassC","YoungBamboo","Rattan","Laurel","Tideline",
    "FanPalm","Drapes","HillCrown","Pandanus","CoralHead","Karst","SeaPine","SeaPineFar","HillFar","PandanusFar",
    "ShoreRock","ShoreFar","Windfall","CrownFar","PepperVine","GingerSpray","BambooMat","MossSlab","Sedge",
    "ShadeGrass","Reed","ValleyVine","RavineFern","TreeFern","WoodSorrel","FineGrass","SunDaisy",
    "SeaAlmond","SeaAlmondFar","WildPandanus","WildPandanusFar","BeachHibiscus","JungleBanyan","JungleBanyanFar"
};
inline FString groveAsset(const char* Key)
{
    return FString(TEXT("/Game/OceanGrove/SM_"))+UTF8_TO_TCHAR(Key);
}
}
