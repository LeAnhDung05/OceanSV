#include "Visuals/ForestFloor.h"
#include <cstdio>
int main()
{
    double x,y;
    while(std::scanf("%lf%lf",&x,&y)==2)
    {
        ocean::V p{x*.01,y*.01};
        std::printf("%.7f %.7f %.7f\n",100.*ocean::terrain(p),island::forestTrack(p),creek::bank(p));
    }
}
