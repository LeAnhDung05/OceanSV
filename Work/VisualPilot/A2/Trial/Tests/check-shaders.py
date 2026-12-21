"""Exercise the exact HLSL bodies and custom-node return expressions without the UE editor."""
from pathlib import Path
import os
import subprocess
import tempfile

source=Path(__file__).resolve().parents[1]/'Source/OceanSurvivalEditor/Shading'
passes={
    'Water':('float2 Coord,float2 Attrib,float PhaseSeconds,float3 Gaze',['SurfaceColor','Slope','Gloss','Alpha']),
    'Coast':('float2 Coord,float2 Attrib,float PhaseSeconds,float3 SandTint,float3 SandRough,float3 SandBump,float3 SoilTint,float3 SoilRough,float3 SoilBump,float3 RockTint,float3 RockBump,float3 RockRough,float3 BankMask',['SurfaceColor','Slope','Gloss']),
    'Tropics':('float2 Coord,float2 Attrib,float PhaseSeconds,float3 Dye,float3 BarkTint,float3 BarkBump,float3 BarkRough,float3 CanvasTint,float3 CanvasBump,float3 CanvasRough,float3 CragTint,float3 CragBump,float3 CragRough,float Damp',['SurfaceColor','Slope','Gloss']),
    'Cirrus':('float2 Coord,float PhaseSeconds,float SolarFactor',['SurfaceColor','Alpha']),
    'Wind':('float2 Coord,float2 Attrib,float PhaseSeconds,float3 WorldCM,float2 Growth,float AnchorPhase,float PlantScale',['']),
    'Drift':('float2 Coord,float2 Attrib,float PhaseSeconds,float2 Field',['']),
    'LeafShadow':('float2 Coord,float2 Attrib,float3 FernMask,float3 GrassMask',['ShadowMask']),
    'Leaves':('float2 Coord,float2 Attrib,float PhaseSeconds,float3 Dye',['SurfaceColor','Slope','Gloss','Transmission'])
}
passes['Flow']=(passes['Water'][0]+',float BottomZ,float SurfaceZ,float2 Field,float2 XY,float FootX,float FootY,float FootAge,float FootPower,float LastX,float LastY,float LastAge,float LastPower',passes['Water'][1])
passes['Water']=(passes['Water'][0]+',float2 Field,float3 Offshore,float BottomZ,float SurfaceZ,float FaceSign,float Immersed,float2 TileOrigin',passes['Water'][1])
for shader,(inputs,outputs) in passes.items():
    inputs+={'Wind':',float BreezeScale','Tropics':',float SkinLight,float3 WorldCM','Leaves':',float LeafLight,float3 WorldCM',
             'Flow':',float WaterClarity,float SprayScale','Coast':',float ReliefScale',
             'Water':',float ChopScale,float FoamScale'}.get(shader,'')
    if shader in ('Water','Flow','Cirrus'): inputs+=',float SunEast,float SunNorth,float SunHeight,float Beam'
    if shader=='Coast': inputs+=',float2 Region'
    inputs+=',float WindX,float WindY,float Gale'
    if shader not in ('Drift','Wind'):
        inputs+=',float Rainfall,float Moisture,float Cloudiness'
    for group in {'Tropics':['Scan'],'Leaves':['Fern','Grass'],'Coast':['Mud']}.get(shader,[]):
        for field in ['Tint','Bump','Rough']+(['Mask'] if shader=='Leaves' else []):
            inputs+=',float3 '+group+field
    if shader=='Leaves': outputs.append('Coverage')
    passes[shader]=(inputs,outputs)
with tempfile.TemporaryDirectory() as work:
    for name,(params,outputs) in passes.items():
        body=(source/(name+'.hlsl')).read_text()
        stage='vert' if name in ('Wind','Drift') else 'frag'
        for output in outputs:
            scalar=output in ('ShadowMask','Gloss','Alpha','Coverage')
            args=','.join(('v.xy' if p.startswith('float2') else 'v.xyz' if p.startswith('float3') else 'v.w') for p in params.split(','))
            texture = ('Texture2D SurfAtlas; SamplerState SurfAtlasSampler;\n'
                       '#define Texture2DSampleGrad(T,S,U,X,Y) T.SampleGrad(S,U,X,Y)\n') if name in ('Coast','Water','Flow') else ''
            function=texture+('float' if scalar else 'float3')+' Shade('+params+') {\n'+body
            if output: function+='\nreturn '+output+';'
            function+='\n}\nfloat4 main(float4 v:TEXCOORD0):'+('SV_Position' if stage=='vert' else 'SV_Target')+'{\n'
            function+='return float4(Shade('+args+')'+('.xxx' if scalar else '')+',1.);}\n'
            path=Path(work)/(name+output+'.hlsl')
            path.write_text(function)
            result=subprocess.run([os.environ.get('GLSLANG','glslang'),'-D','-V','-S',stage,'-e','main',str(path),'-o',str(path)+'.spv'],capture_output=True,text=True)
            if result.returncode: raise SystemExit(result.stdout+result.stderr)
        print('PASS',name,len(outputs),'outputs')
