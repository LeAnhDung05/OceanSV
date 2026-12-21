// Only the fern and grass cards and distant sprays have large cutouts.
// All other leaves are already modelled to their contour.
float ShadowMask=1.;
if(Attrib.x>11.5)
{
    float span=max(.025,min(Coord.y,1.-Coord.y));
    float axis=abs(Coord.x-.5);
    float teeth=abs(frac(12.4*(Coord.y-.31*axis+.04*sign(Coord.x-.5)))-.5);
    ShadowMask=1.-smoothstep(.74,.99,axis/span+.19*teeth);
}
else if(Attrib.x>9.5)
{
    ShadowMask=lerp(FernMask.r,GrassMask.r,step(10.5,Attrib.x));
}
