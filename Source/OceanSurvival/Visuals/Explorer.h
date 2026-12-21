#pragma once
#include "../Core/Flora.h"
#include <algorithm>
#include "Footing.h"

// Rigid segments use the same bind coordinates as the mesh bake. No UE dependency.
namespace island
{
struct Axis
{
    double x=0,y=0,z=0;
    Axis operator+(Axis b) const { return {x+b.x,y+b.y,z+b.z}; }
    Axis operator-(Axis b) const { return {x-b.x,y-b.y,z-b.z}; }
    Axis operator*(double k) const { return {x*k,y*k,z*k}; }
    double dot(Axis b) const { return x*b.x+y*b.y+z*b.z; }
};
struct Frame
{
    Axis front{1,0,0},right{0,1,0},up{0,0,1},origin{};
    Axis rotate(Axis p) const { return front*p.x+right*p.y+up*p.z; }
    Axis point(Axis p) const { return origin+rotate(p); }
    Frame operator*(const Frame& b) const
    {
        return {rotate(b.front),rotate(b.right),rotate(b.up),point(b.origin)};
    }
};

inline Frame pivot(Axis at,double pitch,double roll=0,double yaw=0)
{
    double c=std::cos(pitch),s=std::sin(pitch),u=std::cos(roll),v=std::sin(roll);
    double a=std::cos(yaw),b=std::sin(yaw);
    Frame f{{a*c,b*c,-s},{a*s*v-b*u,b*s*v+a*u,c*v},{a*s*u+b*v,b*s*u-a*v,c*u}};
    f.origin=at-f.rotate(at);
    return f;
}

struct PartPose { const char* key=nullptr; Frame frame; };
using Outfit=std::array<PartPose,17>;
struct Gait
{
    double phase=0,forward=0,side=0;
    // Measure actual motion. Striding into a wall should settle back to idle.
    void advance(const ocean::Game& g,V previous,double dt)
    {
        if(dt<=0) return;
        V velocity=g.riding()?V{}:(g.pos-previous)*(1/dt);
        double speed=std::min(7.,velocity.len());
        if(g.swimming) phase=std::fmod(phase+dt*(4.6+1.7*speed),ocean::tau);
        else if(std::abs(g.vz)<.04 && speed*dt<1.2)
            phase=std::fmod(phase+speed*dt*ocean::tau/strideMetres(g,speed),ocean::tau);
        double blend=1.-std::exp(-dt*17);
        V face=ocean::dir(g.yaw);
        forward+=blend*(std::clamp(velocity.dot(face),-7.,7.)-forward);
        side+=blend*(std::clamp(velocity.dot(face.right()),-7.,7.)-side);
    }
};

inline Outfit animate(const ocean::Game& g,const Gait& stride,bool hat,ocean::Item item)
{
    using namespace ocean;
    Outfit out{};
    double speed=std::hypot(stride.forward,stride.side);
    double step=std::min(1.,speed/3.55),run=std::clamp((speed-3.75)/2.95,0.,1.);
    double advance=stride.forward/std::max(1.,speed),strafe=stride.side/std::max(1.,speed);
    double waveCycle=std::sin(stride.phase)*step;
    bool swim=g.swimming,jump=!swim && !g.riding() && g.z>terrain(g.pos)+.36 && std::abs(g.vz)>.01;
    bool raft=g.riding();
    double roll=raft?.047*std::sin(2.5*g.time):0.;
    double lean=swim?(g.diving()?1.44:1.03):0.;
    Frame root=pivot({0,0,92},lean,roll);
    if(swim) root.origin.z+=(g.diving()?26.:33.);
    else if(!jump && !raft) root.origin.z-=step*(2.+3.*waveCycle*waveCycle);
    // Estimate the supporting plane from the heel and toe at each stride target.
    // Keep the synthetic deck and the raised floor of a cabin level.
    double liftAt[2]{},tiltAt[2]{};
    if(!swim && !raft && !jump && std::abs(g.z-terrain(g.pos))<.05)
    {
        V forward=dir(g.yaw);
        for(int i=0;i<2;i++)
        {
            double s=i?1.:-1.;
            double reach=s*waveCycle*(.33+.09*run);
            V ankle=g.pos+forward*(advance*reach)+forward.right()*(s*.13+strafe*reach*.58);
            double heel=terrain(ankle-forward*.074),toe=terrain(ankle+forward*.206);
            tiltAt[i]=-std::clamp(std::atan((toe-heel)/.28),-.57,.57);
            double ground=heel+(toe-heel)*(.074/.28);
            liftAt[i]=std::clamp((ground-g.z)*100.,-15.,15.);
        }
        root.origin.z+=std::min({0.,liftAt[0],liftAt[1]});
    }
    Frame pelvis=root*pivot({0,0,92},0,0,.078*waveCycle*advance);
    double breath=std::sin(g.time*2.17);
    double hit=std::sin(std::clamp(g.swing/(item==Spear?.38:.42),0.,1.)*tau*.5);
    double action=hit*hit;
    Frame chest=root*pivot({0,0,97},.037+.119*run+.015*breath+.13*action,
                           -.042*waveCycle-.037*strafe,-.113*waveCycle*advance-.27*action);
    Frame head=chest*pivot({2,0,149},-.04-.11*run-std::clamp(g.pitch*.36,-.31,.36)-(swim?.66:0),0,.11*waveCycle);
    out[0]={"Hips",pelvis};
    out[1]={"Torso",chest};
    out[2]={"Head",head};
    if(hat && !swim) out[3]={"NonLa",head};
    for(int i=0;i<2;++i)
    {
        bool right=i==1;
        int k=4+i*6;
        double s=right?1.:-1.;
        bool grip=right && item!=Count;
        double arc=s*waveCycle, kick=std::max(0.,s*std::cos(stride.phase))*step;
        double stroke=s*std::sin(4.3*g.time);
        double upper=.112+arc*advance*(.43+.2*run);
        double elbow=-.27-.47*run-.14*step;
        double spread=.062+.07*step+std::max(0.,-arc*strafe)*.45;
        if(grip)
        {
            upper=.09+.19*arc;
            elbow=-.56-.14*run;
            spread=.184;
            if(item==Spear){ upper-=1.57*action; elbow+=.53*action; }
            else if(item==Axe || item==Cleaver || item==Hammer){ upper-=1.32*action; elbow-=.59*hit; }
            else elbow=-1.14;
        }
        if(raft) { upper=-.21; elbow=-.62; spread=.26; }
        if(jump) { upper-=s*.41; spread+=.45; }
        if(swim && !grip) { upper=-1.26-1.27*stroke; spread=.83; elbow=-.61+.38*stroke; }
        if(swim && grip) upper-=1.49;
        Frame arm=chest*pivot({0,20*s,139},upper,s*spread);
        Frame wrist=arm*pivot({0,24*s,110},elbow,-.038*s);
        Frame fingers=wrist*pivot({0,25*s,85},grip?.12:-.03,s*.02);
        out[k]={right?"SleeveR":"SleeveL",arm};
        out[k+1]={right?"WristR":"WristL",wrist};
        out[k+2]={right?(grip?((item==Coconut)?"Cupped":"Closed"):"FingersR"):"FingersL",fingers};
        if(grip)
        {
            const char* prop=item==Axe?"BodyAxe":item==Cleaver?"BodyCleaver":item==Hammer?"BodyHammer":item==Spear?"BodySpear":
                             item==Cooked?"BodyCooked":item==Coconut?"BodyCoconut":nullptr;
            out[16]={prop,fingers};
        }
        // Two equal-length segments reach a planted ankle during stance and lift in swing.
        double reach=arc*(33.+9.*run);
        double dx=reach*advance;
        double lift=kick*(14.+18.*run);
        double vertical=84.+root.origin.z-lift-liftAt[i];
        double angle=std::acos(std::clamp(std::hypot(dx,vertical)/84.,0.,1.));
        double thigh=-std::atan2(dx,vertical)-angle;
        double knee=2*angle;
        double outwards=reach*strafe*.007;
        if(swim) { thigh=.28*stroke; knee=.29-.24*stroke; outwards=s*.09; }
        if(raft) { thigh=-.14; knee=.28; outwards=s*.07; }
        if(jump) { thigh=-.59-.47*s; knee=.87-.16*s; outwards=s*.12; }
        Frame leg=pelvis*pivot({0,10*s,92},thigh,outwards);
        Frame shin=leg*pivot({0,11*s,50},knee);
        Frame foot=shin*pivot({0,13*s,8},swim?.63:-(thigh+knee)+.28*kick+tiltAt[i]*(1.-kick),0,.075*s);
        out[k+3]={right?"ThighR":"ThighL",leg};
        out[k+4]={right?"ShinR":"ShinL",shin};
        out[k+5]={right?"BootR":"BootL",foot};
    }
    return out;
}

struct Boom { V xy; double z; double distance; };
inline Boom cameraBoom(const ocean::Game& g,double yaw,double pitch,double length)
{
    V face=ocean::dir(yaw);
    V ray=face*(-length*std::cos(pitch))+face.right()*.52;
    double dz=-length*std::sin(pitch);
    double anchor=g.swimming?1.6:1.19;
    double range=1.;
    // Cylinder projection shortens the boom before a trunk crosses the near plane.
    auto tree=[&](V trunk,double radius)
    {
        V offset=trunk-g.pos;
        if(offset.len2()>36.) return;
        double f=std::clamp(offset.dot(ray)/ray.len2(),0.,1.);
        double clearance=radius*radius-(offset-ray*f).len2();
        if(clearance>0 && f>0) range=std::min(range,std::max(0.,f-std::sqrt(clearance/ray.len2())));
    };
    for(auto trunk:hardwoods(g))
        if((trunk-g.pos).len2()<36. && !coveredByBuilding(g,trunk)) tree(trunk,.47);
    for(const auto& rock:bankObstacles(g))
        if(g.z+anchor+std::min(0.,dz)<rock.top && !coveredByBuilding(g,rock.position))
            tree(rock.position,rock.radius);
    for(const auto& src:g.sources)
        if(src.kind==ocean::Kind::Palm && src.backAt<=g.time) tree(src.home,.38);
    for(int n=1;n<=32 && n/32.<=range;n++)
    {
        double f=n/32.;
        V at=g.pos+ray*f;
        double h=g.z+anchor+dz*f;
        bool blocked=h<ocean::terrain(at)+.19 || (!g.diving() && h<ocean::sea(at,g.time)+.15);
        for(auto& hut:g.buildings)
        {
            if(hut.kind!=ocean::Hut) continue;
            V d=at-hut.pos,axis=ocean::dir(hut.yaw);
            if(std::abs(d.dot(axis))<2 && std::abs(d.dot(axis.right()))<2 && h<ocean::terrain(hut.pos)+3.7)
                { blocked=true; break; }
        }
        if(blocked) { range=(n-1)/32.; break; }
    }
    return {ray*range,anchor+dz*range,length*range};
}
}
