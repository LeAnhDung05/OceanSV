#pragma once
#include "Explorer.h"

namespace island
{
struct Loadout { const char* hands; const char* prop; bool paired; };
inline Loadout loadout(ocean::Item item)
{
    using namespace ocean;
    switch(item)
    {
        case Axe: return {"Grip","Axe",false};
        case Cleaver: return {"Grip","Cleaver",false};
        case Hammer: return {"Mallet","Hammer",false};
        case Spear: return {"Thrust","Spear",true};
        case Coconut: return {"Hold","Coconut",true};
        case Cooked: return {"Skewer","Cooked",false};
        default: return {"Right",nullptr,false};
    }
}

// Sweep a short corridor at chest height. Reuse the simulation's terrain, tree and
// cabin geometry because procedural render meshes do not provide physics collision.
inline double handClearance(const ocean::Game& g,ocean::Item item)
{
    using namespace ocean;
    if(g.swimming || g.riding()) return 1.;
    const double reach=item==Spear?1.64:.86;
    const V face=dir(g.yaw);
    const V travel=face*(reach*std::cos(g.pitch));
    const double dz=reach*std::sin(g.pitch);
    const double chest=g.z+1.47;
    double clear=1.;
    auto cylinder=[&](V at,double radius,double top)
    {
        V offset=at-g.pos;
        if(offset.len2()>(reach+radius)*(reach+radius)) return;
        double f=std::clamp(offset.dot(travel)/std::max(1.e-6,travel.len2()),0.,1.);
        double d=radius*radius-(offset-travel*f).len2();
        if(f>0 && d>0 && chest+f*dz<top)
            clear=std::min(clear,std::max(0.,f-std::sqrt(d/std::max(1.e-6,travel.len2()))));
    };
    for(auto p:hardwoods(g))
        if((p-g.pos).len2()<5. && !coveredByBuilding(g,p)) cylinder(p,.49,chest+4.);
    for(const auto& s:g.sources)
        if(s.kind==Kind::Palm && s.backAt<=g.time) cylinder(s.home,.39,chest+4.);
    for(const auto& rock:bankObstacles(g))
        if((rock.position-g.pos).len2()<49. && !coveredByBuilding(g,rock.position))
            cylinder(rock.position,rock.radius,rock.top+.16);
    for(int i=1;i<=8 && (i-1)/8.<clear;i++)
    {
        const double f=i/8.;
        V point=g.pos+travel*f;
        double h=chest+dz*f;
        bool solid=terrain(point)+.18>h;
        for(auto& hut:g.buildings)
        {
            if(hut.kind!=Hut || (point-hut.pos).len2()>8.) continue;
            V d=point-hut.pos,bearing=dir(hut.yaw);
            double x=d.dot(bearing),y=std::abs(d.dot(bearing.right()));
            if(std::abs(x)<1.96 && y<1.96 && (x>1.31 || y>1.31 || (x< -1.31 && y>.52)) &&
               h<terrain(hut.pos)+3.7) { solid=true; break; }
        }
        if(solid) { clear=std::min(clear,(i-.5)/8.); break; }
    }
    return clear;
}

struct ViewPose
{
    Frame right,left;
    double lateral=0,vertical=0,roll=0,fov=90,viewScale=1;
};

// Centimetres in camera space. Mouse input still goes to the aim direction immediately.
// Only the held object lags. Contact phase follows actual travel, including shallow water.
struct FirstPerson
{
    double phase=0,walk=0,run=0,side=0,turn=0,look=0,breath=0;
    double terrainLag=0,impact=0,impactSpeed=0,lift=0,draw=0,stroke=0,swim=0;
    ocean::Item previous=ocean::Count;

    double inspect=0,consume=0,guard=0;
    double strideSpeed=0,inertia=0,climb=0,wade=0;
    ocean::Item snack=ocean::Count;

    // Visual follow-through only. Inventory, hunger and saves are authoritative in Game.
    void eat(ocean::Item item)
    {
        if(item!=ocean::Coconut && item!=ocean::Cooked) return;
        snack=item; consume=.79; inspect=0;
    }
    ocean::Item visible(const ocean::Game& g) const
    {
        if(g.riding() || g.plan!=ocean::Count || (g.swimming && g.held!=ocean::Spear))
            return ocean::Count;
        return consume>0 && (g.held==ocean::Count || g.held==snack)?snack:g.held;
    }

    void advance(const ocean::Game& g,V oldPos,double oldZ,double oldVz,double oldYaw,double oldPitch,double dt,bool examining=false)
    {
        if(dt<=0) return;
        auto approach=[dt](double& x,double goal,double rate){ x+=(goal-x)*(1.-std::exp(-dt*rate)); };
        V delta=g.pos-oldPos;
        double speed=std::min(7.,delta.len()/dt);
        bool grounded=!g.swimming && !g.riding() && std::abs(g.vz)<.04;
        const bool ford=grounded && feetInCreek(g);
        approach(wade,ford?1.:0.,9.);
        double grade=grounded && std::abs(g.z-oldZ)<.3?(g.z-oldZ)/std::max(.005,delta.len()):0.;
        approach(climb,std::clamp(grade,-.6,.6),9.);
        double longitudinal=delta.dot(ocean::dir(g.yaw))/dt;
        if(delta.len()>=1.2) { longitudinal=0; strideSpeed=0; inertia=0; }
        approach(strideSpeed,longitudinal,8.4);
        approach(inertia,std::clamp(longitudinal-strideSpeed,-2.4,2.4),15.);
        if(grounded && oldVz< -2.) phase=0.;
        else if(grounded && delta.len()<1.2)
        {
            double cycle=strideMetres(g,speed);
            phase=std::fmod(phase+delta.len()*ocean::tau/cycle,ocean::tau);
        }
        approach(walk,grounded?std::min(1.,speed/3.6):0.,12.);
        approach(run,grounded?creek::ease(3.75,6.6,speed):0.,7.7);
        approach(side,grounded?std::clamp(delta.dot(ocean::dir(g.yaw).right())/(dt*3.75),-1.,1.):0.,12.);
        approach(turn,std::clamp(std::remainder(g.yaw-oldYaw,ocean::tau)/dt,-4.,4.),13.);
        approach(look,std::clamp((g.pitch-oldPitch)/dt,-3.,3.),14.);
        approach(lift,g.swimming || g.riding()?0.:std::clamp(g.vz/5.2,-1.,1.),11.);
        approach(swim,g.swimming?1.:0.,8.);
        breath=std::fmod(breath+dt*(1.65+1.4*run+.66*(1.-g.energy*.01)),ocean::tau);
        stroke=std::fmod(stroke+dt*(2.1+.63*speed),ocean::tau);
        if(grounded && oldVz< -1.6) impactSpeed-=std::min(165.,-oldVz*28.);
        // Analytic critically damped landing response. No frame-rate-dependent spring steps.
        double w=16.,e=std::exp(-w*dt),b=impactSpeed+w*impact;
        impact=(impact+b*dt)*e;
        impactSpeed=(impactSpeed-w*b*dt)*e;
        if(grounded && std::abs(oldZ-g.z)<.38 && std::abs(oldVz)<.5)
            terrainLag=std::clamp(terrainLag+100*(oldZ-g.z),-8.,8.);
        approach(terrainLag,0.,18.);
        consume=std::max(0.,consume-dt);
        if((g.held!=ocean::Count && g.held!=snack) || g.swimming || g.riding() || g.plan!=ocean::Count) consume=0;
        const auto item=visible(g);
        if(item!=previous) { draw=1; previous=item; inspect=0; }
        const double proximity=1.-creek::ease(.06,1.,handClearance(g,item));
        approach(guard,proximity,proximity>guard?25.:9.);
        bool allowed=item!=ocean::Count && !g.swimming && g.swing<=0 && consume<=0 && run<.2;
        approach(inspect,examining && allowed?1.:0.,allowed?9.:22.);
        approach(draw,0.,11.);
    }

    ViewPose sample(const ocean::Game& g,ocean::Item item) const
    {
        using namespace ocean;
        ViewPose pose;
        double step=std::sin(phase),plant=std::cos(2*phase-.24);
        double stride=walk*(1.+.55*run+.29*wade);
        double inhale=std::sin(breath)+.13*std::sin(2*breath+.57);
        double heave=std::sin(stroke);
        double sway=std::sin(phase-.47)*stride;
        pose.lateral=step*stride*.76+.07*inhale;
        pose.vertical=terrainLag+impact+.115*inhale+stride*(plant*.86+.108*std::sin(4*phase-.92)+.135*std::sin(phase+.31))+.85*swim*heave;
        pose.roll=-.48*side-.25*sway-.62*swim*heave;
        pose.fov=90.+2.26*run;
        double t=1.-std::clamp(g.swing/(item==Cleaver?.34:(item==Spear?.38:.42)),0.,1.);
        double windup=creek::ease(0.,.24,t)*(1.-creek::ease(.24,.49,t));
        double hit=creek::ease(.23,.56,t)*(1.-creek::ease(.59,1.,t));
        double cut=(item==Axe || item==Cleaver)?hit:(item==Hammer?.81*hit:0.),jab=item==Spear?hit:0.;
        double pull=(item==Axe || item==Cleaver || item==Spear || item==Hammer)?windup:0.;
        double paddle=item==Spear?0.:swim;
        double depth=run*3.3+draw*9.5+(g.riding()?4.:0.);
        double armZ=std::sin(2*phase-.9)*.74*stride-impact*.47-lift*2.35;
        double lag=-turn*.58-side*1.11;
        double damp=inhale*.34-look*.57+armZ+1.06*climb-.35*inertia;
        // Grip centres match the baked hand meshes, in camera-local centimetres.
        Axis rightGrip=item==Count?Axis{30.8,25.,-27.8}:Axis{36.4,22.2,-13.8};
        if(item==Axe || item==Cleaver) rightGrip={46.12618,17.36182,-15.46904};
        if(item==Spear) rightGrip={70.219,-6.536,-8.266};
        if(item==Coconut) rightGrip={40,0,-13.85};
        pose.right=pivot(rightGrip,.024*look+.057*sway+.71*cut-.34*pull+.027*jab,
                         .064*side-.23*cut+.09*pull-.087*run,.047*turn-.031*sway-.22*cut+.218*jab);
        pose.right.origin=pose.right.origin+Axis{1.6*sway-.69*inertia+16*jab+7*cut-4.7*pull+8*heave*paddle,
            lag+.87*sway-10*cut-2*jab+2*pull+2*run-4*heave*paddle,
            damp-depth-5.6*cut+3.8*pull+1.6*jab+4*std::cos(stroke)*paddle};
        if(item==Count)
        {
            // Empty hands rest below the frame. Opposite shoulders drive the recovery stroke.
            pose.right.origin=pose.right.origin+Axis{2.8*run*step,-2.1*run,run*(7.9+4.9*step)+swim*5.4};
        }
        // Rotate at the grip, then translate. Paired hands and the prop always
        // share this frame, including when the spear is thrust or the fruit is tilted.
        double study=creek::ease(0,1,inspect);
        double bite=1.-consume/.79;
        double drink=creek::ease(0.,.49,bite)*(1.-creek::ease(.64,1.,bite));
        double weight=item==Hammer?1.:item==Axe?.74:item==Cleaver?.62:item==Spear?.44:.2;
        double settle=weight*(.017*inertia+.023*look+.051*lift-.012*impact);
        // The weight of the head trails the elbow half a step. Rotate the
        // rigid hand/tool frame about its contact point, never the lens.
        const double pendulum=std::sin(phase-.96)*stride;
        const double relax=(1.-study)*(1.-hit)*(1.-pull);
        const double recoil=creek::ease(.56,.73,t)*(1.-creek::ease(.73,.98,t));
        Frame adjust=pivot(rightGrip,settle,.061*weight*sway,-.024*weight*turn);
        if(item==Spear)
        {
            adjust=adjust*pivot(rightGrip,-.14*study-.035*relax+.014*pendulum,
                                .23*study-.052*relax-.024*recoil,-.17*study+.147*relax);
            adjust.origin=adjust.origin+Axis{-.76*recoil,-1.68*relax,-1.85*relax+.17*inhale};
            adjust.origin=adjust.origin+Axis{-6.1-2.6*study,-3.5+.83*study,-1.04+4.5*study};
        }
        else if(item==Coconut)
        {
            adjust=adjust*pivot(rightGrip,.33*study-.97*drink,-.17*study,.14*study);
            adjust.origin=adjust.origin+Axis{-7.*study-20.5*drink,11.4*(1.-drink)*(1.-.58*study),6.9*study+7.1*drink};
        }
        else if(item!=Count)
        {
            adjust=adjust*pivot(rightGrip,-.11*study-.83*drink,.37*study+.09*drink,.34*study+.12*drink);
            adjust.origin=adjust.origin+Axis{-3.7*study-13.*drink,-10.5*study-20.9*drink,2.6*study-1.4*drink};
        }
        // Uniform scaling about the camera changes depth without changing projection.
        // The visible wrist also tucks in as an obstacle comes within reach.
        pose.viewScale=1.-guard*(item==Spear?.74:.61);
        double tuck=guard*(1.-hit)*(.98-.62*study)*(1.-drink);
        adjust=adjust*pivot(rightGrip,-tuck*(item==Spear?.38:.16),.08*tuck);
        adjust.origin=adjust.origin+Axis{-5.2*tuck,2.3*tuck,-2.4*tuck};
        if(item==Axe || item==Cleaver)
        {
            adjust=adjust*pivot(rightGrip,.055*relax+.016*pendulum-.056*recoil,
                                .009*relax+.017*pendulum+(item==Cleaver?-.10*relax:0.),
                                .032*relax+.024*recoil+(item==Cleaver?.14*relax:0.));
            adjust.origin=adjust.origin+Axis{1.44-.48*recoil,1.6+.35*pendulum+(item==Cleaver?-.6:0.),
                                             2.48-1.5*cut+.18*inhale+(item==Cleaver?-1.2:0.)};
        }
        pose.right=pose.right*adjust;
        pose.left=pivot({30.8,-25.,-27.8},-.068*sway+.028*look-.18*swim*heave,
                        -.043*sway+.18*run+.25*swim*heave,.034*turn+.09*sway-.24*swim*heave);
        pose.left.origin=pose.left.origin+Axis{-3.64*sway-.52*inertia-8.7*swim*heave-2.6*hit,
            lag*.73-.85*sway-1.67*hit-2.8*swim*heave,
            .5*armZ-.29*inhale-.43*look+run*(4.1-3.9*step)+3.6*climb-1.8*hit+swim*(6.-5.*std::cos(stroke))};
        return pose;
    }
};
}
