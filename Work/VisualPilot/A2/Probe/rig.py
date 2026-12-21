from pathlib import Path
here=Path(__file__).resolve().parents[1]
a0=here.parent/'Trial/Source/OceanSurvival/Gameplay'
a2=here/'Trial/Source/OceanSurvival/Gameplay'
s=(a0/'A0Probe.cpp').read_text()
s=s.replace('        VP->SetViewMode(Buffer?', '''        const bool Lumen=Mode==TEXT("Overview") || Mode==TEXT("LumenScene") || Mode==TEXT("SurfaceCache");
        VP->SetCurrentLumenVisualizationMode(Lumen?FName(*Mode):NAME_None);
        VP->SetViewMode(Lumen?VMI_VisualizeLumen:Buffer?''')
s=s.replace('if(Mode==TEXT("Lit")) Inventory','if(Mode==TEXT("Lit") || Mode==TEXT("Regen")) Inventory')
s=s.replace('    if(R.Frame<40) return;', '''    if(R.Frame<40) return;
    if(IStreamingManager::Get().GetRenderAssetStreamingManager().GetNumWantingResources() && R.Frame<300) return;''')
(a2/'A0Probe.cpp').write_text(s)
