float2 Field=WorldCM.xy*.01;
// The part category travels separately from the wind weight in UV1.
float3 SurfaceColor = Dye;
float3 Slope = float3(0.,0.,1.);
float Gloss = .7;
float2 p=Coord;
if(Attrib.x>.5 && Attrib.x<1.5)
{
    float axis = abs(p.x-.5);
    float vein = abs(frac((p.y-.41*axis)*19.)-.5);
    float mid = 1.-smoothstep(.001,.027,axis);
    float rib = (1.-smoothstep(.0,.09,vein))*(1.-smoothstep(.004,.045,fwidth(p.y)));
    float leafTone=.96+.058*sin(p.y*19.+p.x*7.)+.043*cos(p.y*41.-p.x*13.);
    float closeLeaf=1.-smoothstep(.004,.056,length(fwidth(p)));
    float2 beads=frac(p*float2(15.,33.))-.5;
    float key=frac(sin(dot(floor(p*float2(15.,33.)),float2(13.57,5.83)))*1319.7);
    float drop=closeLeaf*smoothstep(.78,.91,key)*(1.-smoothstep(.022,.23,length(beads)));
    SurfaceColor*=leafTone*(.89+.39*mid+.13*rib+.085*closeLeaf*sin(89.*p.y+6.*axis));
    Slope=normalize(float3(.13*sign(p.x-.5)*mid,.038*rib,1.));
    Slope=normalize(Slope+float3(beads*drop*1.94,0.));
    Gloss=.405-.097*mid-.21*drop;
}
else if(Attrib.x>=1.5 && Attrib.x<2.5)
{
    float mottling=sin(15.3*p.x+1.68*sin(5.*p.y))*cos(3.71*p.y+sin(7.9*p.x));
    SurfaceColor*=(.13+1.25*BarkTint)*(.978+.146*mottling);
    Slope=normalize(BarkBump*float3(.74,.74,1.));
    float split=exp2(-28.*abs(sin(58.*p.x+sin(7.*p.y)+.53*sin(13.*p.x))));
    float patina=smoothstep(.43,.93,.51+.22*mottling+.27*cos(4.9*p.y+5.2*p.x));
    SurfaceColor*=1.-split*.27;
    SurfaceColor=lerp(SurfaceColor,SurfaceColor*float3(.77,.98,.64),patina*.51);
    Slope=normalize(Slope+float3(split*.14,.068*mottling,0.));
    // Broken lenticels and olive-grey lichen in moist cracks, with a
    // different colony pattern per stem. Filter out the smallest flakes.
    float nearBark=1.-smoothstep(.004,.068,length(fwidth(p)));
    float colonies=sin(9.6*Field.x-13.2*Field.y+p.y*6.)+.5*cos(35.*p.x+23.*p.y);
    float crust=smoothstep(.72,1.29,colonies+.41*mottling+.22*patina)*nearBark;
    float flakes=smoothstep(.08,.79,sin(51.*p.y+1.73*sin(29.*p.x))*cos(86.*p.x+9.*p.y));
    SurfaceColor=lerp(SurfaceColor,float3(.134,.154,.089)*(.59+.51*flakes),crust*(.24+.37*flakes));
    Slope=normalize(Slope+crust*float3(.14*flakes,-.083,0.));
    Gloss=lerp(BarkRough.r,.77,crust);
}
else if(Attrib.x>=2.5 && Attrib.x<3.5)
{
    float2 cell=p*36.;
    float freckle=frac(sin(dot(floor(cell),float2(65.43,97.04)))*4633.35);
    float fleck=1.-smoothstep(.047,.42,length(frac(cell)-.5));
    float fine=sin(p.x*212.+sin(p.y*97.))*cos(p.y*166.);
    float pores=1.-smoothstep(.004,.025,max(length(ddx(p)),length(ddy(p))));
    float stain=sin(p.x*18.+sin(p.y*21.))*cos(p.y*9.7+p.x*3.3);
    float crease=1.-smoothstep(.0,.087,abs(sin(p.x*29.+.74*sin(p.y*7.))));
    SurfaceColor*=.966+.038*stain+pores*(.025*fine-.19*fleck*smoothstep(.93,1.,freckle)-.062*crease);
    // Fine pores, shallow flexion lines and patches of sun-darkened skin.
    float2 dermis=p*float2(51.,61.);
    float2 dcell=floor(dermis);
    float2 uv=frac(dermis)-.5;
    float2 spot=frac(sin(float2(dot(dcell,float2(47.,41.)),dot(dcell,float2(37.,89.))))*361.67);
    uv+=.54*(spot-.5);
    // Filter each pore over the footprint of the visible skin.
    float poresNear=1.-smoothstep(.0024,.012,length(fwidth(p)));
    float microSkin=1.-smoothstep(.004,.016,max(fwidth(p.x),fwidth(p.y)));
    float hollow=poresNear*(1.-smoothstep(.026,.279,length(uv)));
    float ridges=sin(166.*p.x+45.*p.y+2.73*sin(27.*p.y)+.93*cos(53.*p.x));
    float score=exp2(-19.*abs(ridges))*poresNear;
    float sunspot=smoothstep(.89,.984,freckle)*fleck;
    SurfaceColor*=1.+.081*(spot.x-.5)*poresNear-.098*hollow-.092*score-.117*sunspot*microSkin;
    float mottling=sin(12.*p.x+2.1*cos(p.y*11.))*sin(8.*p.y-1.84*cos(21.*p.x));
    SurfaceColor*=float3(1.01,.866,.748)*(.938+.095*mottling);
    SurfaceColor*=1.-.034*pores*abs(cos(88.*p.y+.75*sin(44.*p.x)));
    float capillaries=.5+.5*sin(27.*p.y+7.*p.x+sin(23.*p.x)+1.68*stain);
    SurfaceColor*=SkinLight*float3(1.08,.986,.97)*lerp(1.,.822,Damp);
    SurfaceColor*=1.+float3(.064,.018,-.01)*(capillaries-.51)*poresNear;
    Slope=normalize(float3(float2(.026*fine+.038*crease,.057*(freckle-.5))*microSkin
                   +.25*hollow*uv+.018*ridges*poresNear,1.));
    // Subtle warmer folds and pinprick highlights on the gripping pads.
    float flexTint=poresNear*smoothstep(.45,.91,.51*mottling+.52*capillaries);
    SurfaceColor*=lerp(float3(1.,1.,1.),float3(1.115,.949,.867),flexTint);
    SurfaceColor*=1.-.073*hollow-.037*score;
    Gloss=lerp(.593,.361,Damp)+.049*stain+.041*hollow+.043*score-.034*flexTint;
}
else if(Attrib.x>5.5 && Attrib.x<6.5)
{
    float thread=dot(CanvasTint,float3(.28,.56,.16));
    float wear=.68+.32*smoothstep(.02,.22,thread);
    SurfaceColor*=wear*(.54+2.6*thread)*lerp(1.,.65,Damp);
    Slope=normalize(CanvasBump*float3(.69,.69,1.));
    Gloss=lerp(clamp(CanvasRough.r,.62,.92),.42,Damp);
}
else if(Attrib.x>8.5)
{
    SurfaceColor=ScanTint*Dye*(.89-.25*Moisture);
    float lichens=smoothstep(.26,.8,ScanTint.g*2.4-ScanTint.b+.3*CragTint.g);
    SurfaceColor*=1.+lichens*float3(.043,.151,-.094);
    float seam=sin(12.4*p.y+1.68*sin(6.87*p.x)+CragTint.r*2.5)+.71*sin(8.1*p.x);
    float split=(1.-smoothstep(.021,.18,abs(seam)))*(1.-smoothstep(.014,.066,length(fwidth(p))));
    float fringe=smoothstep(.34,.91,lichens*.53+.39*cos(8.*p.y+1.3*seam)+.34*CragTint.g);
    SurfaceColor*=lerp(float3(1.,1.,1.),float3(.82,1.25,.69),fringe)*(1.-.36*split);
    Slope=normalize(ScanBump+float3(CragBump.xy*.12+float2(-.07,.13)*split*sign(seam),0.));
    // Water darkens stone in the fissures long after the high ridges dry.
    float patinaMix=saturate(.19*split+.35*fringe+.25*CragRough.r);
    // Moss clings to seams and the spray-facing shelves below the falls.
    float mistBand=(1.-smoothstep(3.,23.,length(Field-float2(-111.,-74.))));
    float stain=smoothstep(.24,.77,lichens*.51+split*.21+fringe*.42+.14*mistBand);
    SurfaceColor*=lerp(float3(1.,1.,1.),float3(.65,1.062,.57),stain);
    float dampStone=saturate(Moisture*.81+patinaMix+.22*mistBand);
    SurfaceColor*=lerp(float3(1.12,1.08,.99),float3(.53,.65,.64),dampStone);
    Gloss=lerp(clamp(ScanRough.r*.74,.182,.74),.144,dampStone);
}
else if(Attrib.x>7.5)
{
    float cover=saturate((Dye.g-Dye.b)*3.);
    float moss=smoothstep(.23,.63,cover+CragTint.g*.62-.18);
    SurfaceColor=CragTint*Dye*lerp(float3(.55,.66,.71),float3(.54,.96,.36),moss);
    Slope=normalize(CragBump*float3(.97,.97,1.));
    Gloss=lerp(clamp(CragRough.r*.43,.16,.46),.76,moss);
}
else if(Attrib.x>6.5)
{
    float lines=sin(54.*p.x+1.62*sin(13.*p.y+p.x))+.44*cos(p.x*113.+sin(12.*p.y));
    float dust=frac(sin(dot(floor(p*47.),float2(19.12,74.82)))*4136.25);
    dust=lerp(dust,.5,smoothstep(.005,.025,length(fwidth(p))));
    float fibre=sin(69.3*p.x+.35*sin(14.*p.y)+.51*sin(9.4*p.x));
    float scar=smoothstep(.62,.91,fibre*.57+dust*.54+.14*lines);
    float aged=smoothstep(.38,.91,.45+.2*sin(6.72*p.y+cos(3.24*p.x))+.31*cos(4.44*p.x+7.*p.y));
    SurfaceColor*=.98+.058*lines+.17*dust+.085*fibre;
    SurfaceColor*=lerp(float3(.97,1.06,1.),float3(1.29,1.08,.81),aged);
    SurfaceColor=lerp(SurfaceColor,SurfaceColor*.72+float3(.039,.026,.006),scar);
    Slope=normalize(float3(lines*.054,dust*.021,1.));
    // Waxy bloom in the sheltered face of the cane, scratched along
    // the grain. Recede smoothly when a culm narrows to a few pixels.
    float proximity=1.-smoothstep(.013,.125,length(fwidth(p)));
    float grove=.5+.26*sin(Field.x*5.1+Field.y*8.1)+.23*sin(Field.y*3.3);
    float abrasion=smoothstep(.57,1.2,lines*.43+scar*.43+.29*cos(5.*p.y+2.7*p.x));
    float bloom=proximity*smoothstep(.53,.96,aged*.37+grove*.41+.53*dust);
    SurfaceColor=lerp(SurfaceColor,SurfaceColor*.78+float3(.049,.054,.031),bloom);
    SurfaceColor*=lerp(float3(.86,.97,1.04),float3(1.18,1.04,.83),grove);
    SurfaceColor+=float3(.047,.032,.012)*proximity*abrasion;
    float rind=smoothstep(.47,.86,aged*.44+.36*bloom+.48*abs(lines));
    float ridge=proximity*smoothstep(.46,.92,abs(cos(129.*p.x+1.4*sin(p.y*6.83))));
    SurfaceColor*=.91+.09*rind+.081*ridge;
    Slope=normalize(Slope+float3(.042*ridge,.039*aged,0.));
    Gloss=.39+.086*dust+.14*bloom+.092*abrasion-.055*ridge;
}
else if(Attrib.x>4.5 && Attrib.x<5.5)
{
    // Scattered inclusions and fractures in the freshly knapped tool head.
    float chip=sin(7.*p.y+1.8*sin(4.*p.x))+cos(6.*p.x+1.3*cos(4.2*p.y));
    float edge=1.-smoothstep(.02,.13,abs(chip));
    float grit=dot(CragTint,float3(.30,.55,.15));
    SurfaceColor*=.61+.175*chip+1.96*grit+.21*edge;
    Slope=normalize(float3(CragBump.xy*.42+float2(.14*edge,.093*chip),1.));
    float quartz=smoothstep(.49,.93,.4*edge+grit*1.92+.14*cos(19.*p.y+57.*p.x));
    SurfaceColor*=float3(1.1,1.072,.99)*(.83+.37*quartz+.087*chip);
    SurfaceColor+=float3(.068,.058,.049)*quartz;
    Gloss=lerp(.52,.23,Damp)-.11*edge+.064*chip;
}
else if(Attrib.x>=3.5)
{
    float grain=sin(110.*p.x+47.*p.y+sin(26.*p.y));
    float fissure=frac(sin(dot(floor(p*43.),float2(13.85,8.94)))*1231.87);
    float braid=sin(101.*p.x+3.49*sin(28.*p.y))*cos(79.*p.y+1.39*sin(12.*p.x));
    SurfaceColor*=.88+.21*fissure+.114*grain+.086*braid;
    Slope=normalize(float3(.089*grain,.15*(fissure-.5),1.));
    Gloss=.66;
}
if((Attrib.x>1.5 && Attrib.x<2.5) || (Attrib.x>6.5 && Attrib.x<8.5))
{
    Gloss=lerp(Gloss,.213,Moisture*.83);
    SurfaceColor*=1.-.24*Moisture;
}
