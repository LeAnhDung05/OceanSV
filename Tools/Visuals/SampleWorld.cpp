// Sample the runtime geometry for offline look development. Export is not a UE capture.
#include "Visuals/IslandArt.h"
#include "Visuals/ForestFloor.h"
#include "Visuals/FirstPerson.h"
#include "Visuals/Soundscape.h"
#include "Visuals/Flow.h"
#include <fstream>
#include <iomanip>
#include <iostream>
using namespace ocean;
using namespace island;

void sample(const std::string& path,const Game& game,V eye,double yaw,double pitch,double height=1.62,bool inland=false)
{
    std::ofstream objects(path+".txt");
    const auto sky=climate(game.time);
    const auto sun=sunlight(game.hour(),sky);
    std::ofstream weather(path+".sky");
    weather<<game.time<<" "<<sky.wind.x<<" "<<sky.wind.y<<" "<<sky.force<<" "<<sky.cloud<<" "<<sky.rain<<" "<<sky.wet<<" "<<sky.swell
           <<" "<<sun.horizontal.x<<" "<<sun.horizontal.y<<" "<<sun.height<<" "<<sun.beam<<"\n";
    const auto central=patchAt(eye);
    for(int i=-2;i<=2;i++) for(int j=-2;j<=2;j++)
        for(const auto& obj:floorPatch({central.first+i,central.second+j}))
            objects<<obj.name<<" "<<obj.position.x<<" "<<obj.position.y<<" "<<obj.base<<" "<<obj.angle<<" "<<obj.scale<<"\n";
    std::ofstream drops(path+".drops");
    for(const auto& d:rainfall(eye,terrain(eye)+height,game.time,sky))
        drops<<d.point.x<<" "<<d.point.y<<" "<<d.z<<" "<<d.span<<"\n";
    for(const auto& tile:vegetation(game))
    {
        double range=(tile.center-eye).len();
        if(inland && range>125.) continue;
        for(auto& plant:tile.objects)
        {
            const char* model=plant.variant(range<55.,range<32.,range>231.);
            model=closeStone(plant,model,range<32.);
            if(!model) continue;
            objects<<model<<" "<<plant.position.x<<" "<<plant.position.y<<" "<<plant.base<<" "<<plant.angle<<" "<<plant.scale<<"\n";
        }
    }
    std::ofstream file(path+".bin",std::ios::binary);
    double z=terrain(eye)+height;
    for(double val:{eye.x,eye.y,z,yaw,pitch}) file.write(reinterpret_cast<const char*>(&val),8);
    std::cout<<path<<" ground height "<<z-height<<" m\n";
    for(int pass=0;pass<2;pass++)
    {
        int half=pass==0?262:176;
        uint32_t row=1+half*2;
        file.write(reinterpret_cast<const char*>(&row),4);
        auto coord=[&](int i)
        {
            if(pass==0 && inland)
            {
                double u=std::max(0.,std::abs(i)-171.);
                return i/3.+(i<0?-1.:1.)*.00086*u*u*u;
            }
            double k=pass==0?1.:.175;
            double over=std::max(0.,std::abs(i)-(pass==0?180.:102.));
            return k*i+(i<0?-1.:1.)*over*over*over*(pass==0?.001:.004);
        };
        for(int j=-half;j<=half;j++)
            for(int i=-half;i<=half;i++)
            {
                V p=eye+V{coord(i),coord(j)};
                double h=terrain(p);
                Vertex v{};
                v.x=float(p.x*100); v.y=float(p.y*100);
                v.u=float(p.x/2.4); v.v=float(p.y/2.4);
                if(pass==0)
                {
                    v.z=float(h*100);
                    v.kind=h>2.75?7:6;
                    v.r=float((.59+1.26*weatherRamp(.09,.72,h))*(1.-.40*sky.wet)); v.g=v.r*.83f; v.b=v.r*.57f;
                    if(v.kind==7)
                    {
                        v.r=1.06f; v.g=1.08f; v.b=.82f;
                        if(creek::bank(p)<2.2 || std::sin(.45*p.x)+std::cos(.31*p.y)>.5)
                        {
                            v.kind=19;
                            v.r=.87f; v.g=.80f; v.b=.73f;
                            v.u=float(p.x/1.51); v.v=float(p.y/1.51);
                        }
                        double dx=terrain(p+V{.5,0})-terrain(p-V{.5,0});
                        double dy=terrain(p+V{0,.5})-terrain(p-V{0,.5});
                        if(dx*dx+dy*dy>.8)
                        {
                            v.kind=11;
                            v.r=.58f; v.g=.66f; v.b=.57f;
                            v.u=float(p.x/5.4+h*.053); v.v=float(p.y/5.4+h*.12);
                        }
                    }
                }
                else
                {
                    auto w=sampleWater(p,game.time,sky);
                    float k=float(std::clamp(w.depth/9.,0.,1.));
                    v.z=float(w.height*100);
                    v.kind=8;
                    // Paint alpha controls the foam mask, independent of water colour.
                    v.flex=float(w.foam);
                    v.r=.008f; v.g=.382f-.354f*k; v.b=.32f-.239f*k;
                    v.r+=float(.008*sky.cloud); v.g*=float(1.-.47*sky.rain); v.b*=float(1.-.39*sky.rain);
                }
                file.write(reinterpret_cast<const char*>(&v),sizeof(v));
            }
    }
}

void writeFlow(const std::string& folder)
{
    std::ofstream out(folder+"/ravine.water",std::ios::binary);
    for(const auto& patch:creek::buildFlow(creek::submergedRocks(Game{})))
    {
        uint32_t dims[]={uint32_t(patch.cols),uint32_t(patch.points.size()/patch.cols)};
        out.write(reinterpret_cast<const char*>(dims),8);
        for(const auto& p:patch.points)
        {
            float data[]={float(p.pos.x),float(p.pos.y),float(p.z),float(p.u),float(p.v),float(p.kind),float(p.weight),float(p.depth),float(p.travel)};
            out.write(reinterpret_cast<const char*>(data),sizeof(data));
        }
    }
}

void walkthrough(const std::string& path,bool sunlight=false)
{
    Game g;
    g.pos=sunlight?creek::center(86.7)+V{0,-.21}:creek::center(83.25);
    g.z=terrain(g.pos);
    g.bag[Axe]=1;
    g.equip(Axe);
    FirstPerson motion;
    motion.previous=Axe;
    g.yaw=sunlight?3.113:3.079;
    g.pitch=sunlight?.214:.058;
    std::ofstream file(path+".motion");
    std::ofstream audio(path+".pcm",std::ios::binary);
    Soundscape field;
    file<<std::setprecision(12);
    constexpr double dt=1./24.;
    int frames=sunlight?96:72;
    for(int frame=0;frame<frames;frame++)
    {
        auto eye=motion.sample(g,Axe);
        int samples=(frame+1)*Soundscape::rate/24-frame*Soundscape::rate/24;
        int16_t pcm[920];
        field.track(g);
        field.render(g,pcm,samples);
        audio.write(reinterpret_cast<const char*>(pcm),samples*sizeof(int16_t));
        V loc=g.pos+dir(g.yaw).right()*(eye.lateral*.01);
        file<<"camera "<<loc.x<<" "<<loc.y<<" "<<g.z+1.62+.01*eye.vertical<<" "<<g.yaw<<" "<<g.pitch
            <<" "<<eye.roll<<" "<<eye.fov<<"\n";
        for(auto key:{"Grip","Axe","Left"})
        {
            const Frame& f=key[0]=='L'?eye.left:eye.right;
            file<<key<<" "<<f.origin.x*.01<<" "<<f.origin.y*.01<<" "<<f.origin.z*.01;
            for(auto axis:{Axis{1,0,0},Axis{0,1,0},Axis{0,0,1}})
                file<<" "<<f.front.dot(axis)<<" "<<f.right.dot(axis)<<" "<<f.up.dot(axis);
            file<<"\n";
        }
        V prior=g.pos;
        double oldZ=g.z,oldVz=g.vz,oldPitch=g.pitch,oldYaw=g.yaw;
        double t=frame/double(frames-1);
        g.pitch=.058+.258*creek::ease(.09,.96,t);
        g.yaw=3.079+.131*creek::ease(.04,.89,t);
        if(sunlight)
        {
            g.yaw=3.113+.116*creek::ease(.06,.83,t);
            g.pitch=.214+.121*creek::ease(.19,.98,t);
        }
        V heading=(creek::center(-prior.x+.65)-prior+V{0,sunlight?-.3:0.}).unit();
        double speed=1.-creek::ease(sunlight?.34:.84,sunlight?.52:.98,t);
        g.tick(dt,{speed*heading.dot(dir(g.yaw)),speed*heading.dot(dir(g.yaw).right())});
        motion.advance(g,prior,oldZ,oldVz,oldYaw,oldPitch,dt,sunlight && t>.48 && t<.762);
    }
}

void writePose(std::ostream& file,const Game& g,const Gait& gait,bool hat,Item held)
{
    for(auto part:animate(g,gait,hat,held))
    {
        if(!part.key) continue;
        auto t=pivot({},0,0,g.yaw)*part.frame;
        file<<part.key<<" "<<g.pos.x+t.origin.x*.01<<" "<<g.pos.y+t.origin.y*.01<<" "<<g.z+t.origin.z*.01;
        for(auto axis:{Axis{1,0,0},Axis{0,1,0},Axis{0,0,1}})
            file<<" "<<t.front.dot(axis)<<" "<<t.right.dot(axis)<<" "<<t.up.dot(axis);
        file<<"\n";
    }
}

// Two 24 fps camera studies. Movement uses real game ticks and the same rig as the pawn.
void sequence(const std::string& path,bool walking)
{
    Game g;
    g.pos=walking?V{-46,-90.22}:V{-30.35,-70};
    g.z=terrain(g.pos);
    g.yaw=walking?tau*.5:-.85;
    g.pitch=-.067;
    Gait gait;
    gait.forward=walking?3.75:0.;
    std::ofstream file(path+".motion");
    file<<std::setprecision(12);
    for(int i=0;i<60;++i)
    {
        double t=i/59.;
        double yaw=walking?3.12:2.18+1.17*t;
        double pitch=walking?.043:.006-.036*t;
        double radius=walking?4.4:4.99-.22*t;
        V eye=g.pos-dir(yaw)*(radius*std::cos(pitch));
        file<<"camera "<<eye.x<<" "<<eye.y<<" "<<g.z+1.01-radius*std::sin(pitch)<<" "<<yaw<<" "<<pitch<<"\n";
        writePose(file,g,gait,true,Axe);
        V last=g.pos;
        g.tick(1./24.,{walking?1.:0.});
        gait.advance(g,last,1./24.);
    }
}

void portrait(const std::string& path,Game& g,V p,double facing,double angle,double elevation,
              double radius,double fov,bool walking,bool hat,Item held=Axe)
{
    g.pos=p;
    g.z=terrain(p);
    g.time=1.3;
    g.yaw=facing;
    g.pitch=-.067;
    V eye=p-dir(angle)*(radius*std::cos(elevation));
    sample(path,g,eye,angle,elevation,g.z+1.01-radius*std::sin(elevation)-terrain(eye));
    std::ofstream file(path+".pose");
    file<<std::setprecision(12)<<fov<<"\n";
    Gait gait;
    if(walking) { gait.forward=3.75; gait.phase=1.03; }
    writePose(file,g,gait,hat,held);
}

int main(int argc,char** argv)
{
    if(argc<2) return 1;
    std::string folder=argv[1];
    Game g;
    writeFlow(folder);
    if(argc>2 && std::string(argv[2])=="stills")
    {
        auto stream=[&](const char* name,double time,double station,double shift,double aim,double pitch,double lens)
        {
            g.time=time;
            V eye=creek::center(station)+V{0,shift};
            V delta=creek::center(aim)-eye;
            sample(folder+"/"+name,g,eye,std::atan2(delta.y,delta.x),pitch,lens,true);
        };
        stream("green",128.,83.58,.13,113.,.159,1.62);
        stream("hollow",108.,80.6,3.63,87.,-.235,1.29);
        stream("bank",155.,96.,-3.69,104.,-.132,1.16);
        stream("dapple",138.,90.4,3.41,110.,.121,1.62);
        stream("jade",97.,74.49,-.48,86.,.035,1.58);
        stream("cascade",146.,91.2,-.38,115.,.254,1.62);
        stream("moss",361.,88.,2.51,94.,-.193,.93);
        stream("rain",231.,83.58,.13,113.,.159,1.62);
        stream("gold",405.,75.8,.81,102.,.041,1.62);
        stream("fern",362.,81.,-2.27,91.,-.094,.83);
        auto coast=[&](const char* name,double t,V at,double bearing,double pitch,double h)
        {
            g.time=t;
            sample(folder+"/"+name,g,at,bearing,pitch,h,at.x< -50.);
        };
        coast("surf",13.,{-24.,-90.},.74,-.087,1.62);
        coast("squall",247.,{-24.,-90.},.74,-.087,1.62);
        coast("lagoon",22.,{-24.,-102.},1.29,-.099,1.62);
        coast("monsoon",247.,{-24.,-102.},1.29,-.099,1.62);
        coast("shore",13.,{-35.6,-83.9},.32,-.091,1.62);
        coast("storm",247.,{-35.6,-83.9},.32,-.091,1.62);
        coast("coral",22.,{-18.7,-89.},.53,-.105,1.59);
        coast("tempest",247.,{-18.7,-89.},.53,-.105,1.59);
        coast("bamboo",128.,{-64.,-96.},-2.95,-.12,1.12);
        coast("glade",127.,{-58.58,-89.6},3.,-.29,.64);
        coast("trail",91.,{-91.2,-107.9},-2.25,-.06,1.31);
        coast("ground",135.,{-56.5,-91.5},-2.73,-.196,.61);
        coast("dawn",27.,{-55.6,-90.3},3.08,-.175,1.5);
        coast("fronds",152.,{-58.45,-88.89},-3.09,-.131,.52);
        coast("grove",360.,{-54.,-91.},3.14,-.13,1.44);
        return 0;
    }
    walkthrough(folder+"/forest");
    walkthrough(folder+"/falls",true);
    auto vista=[&](const char* name,double station,double offset,double aim,double pitch)
    {
        auto eye=creek::center(station)+V{0,offset};
        V delta=creek::center(aim)-eye;
        sample(folder+"/"+name,g,eye,std::atan2(delta.y,delta.x),pitch,1.62,true);
    };
    vista("falls",90.7,-.36,116.,.316);
    vista("forest",83.2,.15,110.,.242);
    vista("rapids",99.4,.28,115.,.26);
    vista("gorge",93.4,1.84,115.,.307);
    vista("spring",106.,-.4,116.,.47);
    vista("brook",72.1,.18,86.,.094);
    if(argc>2) return 0;
    sequence(folder+"/traveller",false);
    sequence(folder+"/walk",true);
    portrait(folder+"/traveller",g,{-30.35,-70},-.85,2.86,.018,4.9,45,false,true);
    portrait(folder+"/walk",g,{-52.35,-90.22},3.04,3.12,.04,4.47,62,true,true);
    portrait(folder+"/tre",g,{-52.02,-90.22},-.65,3.01,-.06,4.14,55,false,false);
    portrait(folder+"/que",g,{-74.15,-87.86},2.8,2.96,.059,3.77,64,false,true,Spear);
    portrait(folder+"/bay",g,{-36,-82},1.12,1.42,-.04,5.36,52,true,true);
    sample(folder+"/islet",g,{23,-139},2.91,.081,41.);
    sample(folder+"/mountains",g,{-20,-145},2.82,.176,35.);
    sample(folder+"/karst",g,{-146,30},-1.84,.167,24.);
    sample(folder+"/highlands",g,{-77,-26},-2.48,.17,30.);
    sample(folder+"/bamboo",g,{-52,-91},3.14,.31);
    sample(folder+"/cinnamon",g,{-72,-89},3.04,.24);
    sample(folder+"/trail",g,spawnPoint()+V{-41,6},-2.68,.077);
    sample(folder+"/ridge",g,spawnPoint()+V{-51,-6},2.17,.035);
    sample(folder+"/path",g,spawnPoint()+V{-20,2},3.12,.018);
    sample(folder+"/shore",g,spawnPoint()+V{.65,20},-1.06,-.095);
    sample(folder+"/grove",g,spawnPoint()+V{-33,3},-2.33,.065);
    sample(folder+"/lagoon",g,spawnPoint()+V{10,-10},.92,-.164);
}
