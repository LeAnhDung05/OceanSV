#include "Visuals/ForestFloor.h"
#include <cstdio>
int main(int argc, char** argv){
 if(argc>2) {double x=atof(argv[1]),y=atof(argv[2]); printf("%.6f\n",ocean::terrain({x,y}));return 0;}
 auto emit=[](const char* name,const island::Instance& obj){
   auto p=obj.position;
   if (name && p.x>=-86 && p.x<=-44 && p.y>=-108 && p.y<=-65)
    printf("%s,%.6f,%.6f,%.5f,%.5f,%.5f,%.5f,%.5f\n", name,p.x,p.y,obj.base,obj.angle,obj.scale,island::forestTrack(p),ocean::terrain(p));
 };
 for(auto& t:island::vegetation(ocean::Game{}))for(auto& obj:t.objects) emit(island::closeStone(obj,obj.variant(true,true,false),true),obj);
 for(int x=-18;x<=-9;++x) for (int y=-22;y<=-13;++y)for(auto& obj:island::floorPatch({x,y}))emit(obj.name,obj);
}
