// Offline developer utility. Only its PNG output is used by the game.
#include "Stream.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <png.h>

namespace
{
struct Color { double r,g,b; };
Color blend(Color a,Color b,double k)
{
    k=std::clamp(k,0.,1.);
    return {a.r+(b.r-a.r)*k,a.g+(b.g-a.g)*k,a.b+(b.b-a.b)*k};
}
Color shade(ocean::V p)
{
    using ocean::terrain;
    double h=terrain(p);
    double d=terrain(p+ocean::V{1,-1})-terrain(p-ocean::V{1,-1});
    double light=std::clamp(.25*std::atan(-2*d),-.26,.24);
    Color c;
    if(h>0)
    {
        c=blend({250,227,172},{107,166,103},(h-1.5)*.5);
        c=blend(c,{20,99,71},(h-3)/6);
        c=blend(c,{24,65,55},(h-12)/14);
        c=blend(c,{185,178,132},(h-22)/18);
        if(h>4 && std::fmod(h,4.)<.45) light-=.08;
        if(h<.36) c={255,245,208};
    }
    else
    {
        double ripple=std::sin(p.x*.017+p.y*.009)+.4*std::cos(p.x*.04-p.y*.02);
        c=blend({13,52,69},{17,69,83},.48+.29*ripple);
        c=blend(c,{26,145,146},(h+18)/15);
        c=blend(c,{123,220,192},(h+6)/6);
        if(h>-17.8 && std::fmod(-h,4.)<.22) light+=.07;
        if(h< -17) light=0;
        if(h>-.5) c={219,252,227};
        else if(std::abs(std::remainder(p.x,100))<.45 || std::abs(std::remainder(p.y,100))<.45)
            light+=.085;
    }
    if(-p.x>31 && -p.x<134 && creek::bank(p)<.3) c=creek::falls(p)<4.?Color{216,251,242}:Color{44,180,200};
    return blend(c,light>0?Color{249,255,233}:Color{0,20,29},std::abs(light));
}
}

int main(int argc,char** argv)
{
    if(argc!=2) { std::cerr<<"Supply output PNG path\n"; return EXIT_FAILURE; }
    constexpr int size=2400;
    std::vector<unsigned char> pixels(size*size*3);
    for(int row=0;row<size;row++)
        for(int col=0;col<size;col++)
        {
            double x=1000-(row+.5)*2000/size;
            double y=(col+.5)*2000/size-1000;
            Color c=shade({x,y});
            int offset=3*(row*size+col);
            pixels[offset]=static_cast<unsigned char>(c.r);
            pixels[offset+1]=static_cast<unsigned char>(c.g);
            pixels[offset+2]=static_cast<unsigned char>(c.b);
        }
    png_image out{};
    out.version=PNG_IMAGE_VERSION;
    out.width=size;
    out.height=size;
    out.format=PNG_FORMAT_RGB;
    return png_image_write_to_file(&out,argv[1],0,pixels.data(),0,nullptr) ? EXIT_SUCCESS:EXIT_FAILURE;
}
