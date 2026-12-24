#include "Stream.h"
#include "Weather.h"
#include <algorithm>

namespace ocean
{
// Positive on land. Blend bays and headlands with a rounded join, so neither
// the raft nor a character encounters a seam at a change of landform.
static double joinLand(double a,double b,double width=.095)
{
    double t=std::max(0.,width-std::abs(a-b));
    return std::max(a,b)+t*t/(4.*width);
}
static double oval(V p,double x,double y,double rx,double ry,double shear=0.)
{
    double u=p.x-x,v=p.y-y-shear*u;
    return (1.-std::sqrt(u*u/(rx*rx)+v*v/(ry*ry)))*std::min(rx,ry);
}
// Analytical hydraulic & thermal erosion sculpting applied to elevated mountain massifs:
// rounds sharp conical needles into weathered shoulders, carves meandering radial drainage
// gullies between protruding bedrock ribs, and adds concave talus aprons at the foot-slopes.
// Zero effect below minElev so beaches, camp, creek mouth, trails and OSV saves stay untouched.
static double erodeMassif(V p,double h,double peakX,double peakY,double minElev)
{
    if(h<=minElev) return h;
    const double onset=creek::ease(minElev,minElev+14.,h);
    const double dx=p.x-peakX, dy=p.y-peakY;
    const double rad=std::hypot(dx,dy);
    const double theta=std::atan2(dy,dx);
    // Domain-warped radial drainage network so water-cut channels meander naturally downhill
    const double warp=theta+.34*std::sin(rad*6.8+theta*2.0)+.18*std::cos(rad*13.2-theta*3.0+.6);
    const double g1=1.-std::abs(std::sin(warp*5.5+rad*1.35));
    const double g2=1.-std::abs(std::sin(warp*11.5-rad*2.6+.85));
    const double channel=std::pow(1.-g1,2.15)*.68+std::pow(1.-g2,2.2)*.32;
    const double rib=g1*.62+g2*.38;
    // Mid-slope hydraulic gully carving + subtle bedrock ribs (fades cleanly before the summit crest)
    const double midBand=onset*(1.-.82*creek::ease(50.,68.,h));
    const double gullyCut=(channel*4.2-rib*1.55)*midBand*creek::ease(.08,.26,rad);
    // Thermal summit weathering: relax pinched conical spikes (>58 m) into broader craggy shoulders
    const double excess=std::max(0.,h-58.);
    const double thermal=excess*.14*creek::ease(58.,90.,h);
    // Concave talus / scree foot-slope deposit where eroded debris settles (minElev..minElev+18 m)
    const double talusBell=creek::bell((h-(minElev+7.5))/7.8);
    const double talus=1.65*talusBell*(.45+.55*channel)*creek::ease(minElev,minElev+5.,h);
    // Fine stratified rock benching on exposed upper flanks
    const double bench=.48*std::sin(h*.48+2.2*warp)*midBand;
    return h-gullyCut-thermal+talus+bench;
}
static double oldEdge(V p)
{
    return 1.-p.len()+.060*std::sin(6*p.y+2*p.x)
         +.046*std::sin(8*p.x-5*p.y)+.024*std::sin(13*p.y+15*p.x);
}

static double coast(int i,V p)
{
    double e;
    if(i==0)
    {
        // A forested spine, twin capes and a protected inlet at the stream.
        e=oval(p,-.055,.04,1.08,.776,.215);
        e=joinLand(e,oval(p,-.89,-.34,.354,.383,-.46));
        e=joinLand(e,oval(p,-.53,.65,.416,.322,-.33));
        e=joinLand(e,oval(p,.36,-.6,.51,.289,.46));
        e=joinLand(e,oval(p,.61,.61,.465,.265,.61));
        e=-joinLand(-e,2.7*oval(p,.006,.836,.244,.399),.065);
        e=-joinLand(-e,2.7*oval(p,-.32,-.84,.26,.35,-.13));
    }
    else if(i==1)
    {
        // A hooked coral cay. The lagoon opens to the east through a reef pass.
        e=oval(p,-.043,-.016,1.143,.839,.09);
        e=joinLand(e,oval(p,-.718,.48,.366,.575,-.18));
        e=joinLand(e,oval(p,.783,.414,.244,.393,-.56));
        e=-joinLand(-e,2.7*oval(p,.112,.636,.592,.775,.19),.09);
        e=joinLand(e,oval(p,-.984,-.19,.294,.27,.17));
    }
    else
    {
        // The wave-cut western face is backed by a low, long, inhabited shelf.
        e=oval(p,-.234,-.086,.79,.888,-.33);
        e=joinLand(e,oval(p,.514,-.24,.729,.434,.403));
        e=joinLand(e,oval(p,-.56,.685,.307,.45,.29));
        e=joinLand(e,oval(p,.42,.484,.391,.235,-.31));
        e=-joinLand(-e,2.7*oval(p,.135,.836,.42,.543),.066);
        e=-joinLand(-e,2.7*oval(p,-.047,-.85,.199,.321,-.35));
    }
    e+=.034*std::sin(11*p.y+3*p.x)+.023*std::sin(16*p.x-8*p.y)
       +.014*std::cos(23*p.y+21*p.x)+.009*std::sin(52*p.x+23*p.y);
    if(i==0)
    {
        // Keep the established put-in, stream mouth and camp on the north shore.
        double keep=creek::ease(.49,.753,p.x)*(1.-creek::ease(.215,.42,std::abs(p.y)));
        e+=(oldEdge(p)-e)*keep;
    }
    return e;
}

// Frozen reference only for allocating the resource IDs of existing saves.
static double originalGround(V at)
{
    for(const Island& land:islands)
    {
        V p=(at-land.center)*(1./land.radius);
        if(p.len2()>2.56) continue;
        double edge=oldEdge(p);
        double inland=std::clamp((edge-.19)*2.,0.,1.);
        double ridge=.55+.24*std::sin(8*p.x+3*p.y)+.12*std::cos(14*p.y)+.06*std::sin(22*p.x-18*p.y);
        double peak=&land==islands?39.:(&land==islands+1?19.:53.);
        return (edge>0?edge*13:std::max(-18.,edge*45))+inland*inland*ridge*peak
              +.075*std::sin(at.x*.7)*std::cos(at.y*.56);
    }
    return -18.;
}

static double northernGround(V at)
{
    for(int i=0;i<3;++i)
    {
        const Island& land=islands[i];
        V p=(at-land.center)*(1./land.radius);
        if(p.len2()>2.56) continue;
        double e=coast(i,p), x=p.x,y=p.y;
        double undulation=.075*std::sin(at.x*.7)*std::cos(at.y*.56);
        // Continue the beach slope below mean sea level before dropping
        // into deeper water. Keep all dry elevations and the save ID map.
        double slope=13.+32.*creek::ease(0.,.024,-e);
        double h=std::max(-18.,slope*e)+undulation;
        if(e<=0)
        {
            if(i==1 && e<-.012)
            {
                double r=p.len()-.042*std::sin(13*y+4*x)-.028*std::cos(15*x-9*y);
                double reef=creek::ease(.865,1.107,r)*(1.-creek::ease(1.26,1.49,r));
                double gap=creek::ease(-.75,.25,std::sin(6.1*x+5.1*y)+.51*std::cos(11*y));
                double bed=.26*std::sin(32*x+2.5*std::cos(12*y))*std::cos(26*y+8*x)
                          +.17*std::cos(78*y-41*x+1.7*std::sin(42*x))+.081*std::sin(113*x+37*y);
                double sill=-3.34+gap*2.19+bed;
                double lagoon=creek::ease(-.395,-.143,y)*(1.-creek::ease(.44,.78,std::abs(x)));
                double channel=creek::bell((x-.18*std::cos(5*y))/.14);
                h+=lagoon*std::max(0.,-2.4+.6*std::sin(9*x-3*y)-1.8*channel+bed-h);
                h+=std::max(0.,sill-h)*reef*(1.-channel*lagoon);
            }
            return h+(-18.-h)*creek::ease(1.43,1.598,p.len());
        }
        double low=creek::ease(.09,.42,e),upland=creek::ease(.155,.411,e);
        double relief=std::sin(18*x+2.7*std::cos(6*y))*.61+std::cos(12*y-5*x)*.39;
        if(i==1) return h>2.48 ? 2.48+(h-2.48)*.337+low*(.68+.59*relief) : h;
        double cut=.017*std::sin(28*x+17*y)+.009*std::cos(61*y-34*x)+.005*std::cos(99*x+61*y);
        if(i==0)
        {
            // Folded rainforest ridge. The headwater is carried by a secondary shoulder.
            double spine=creek::ease(-.08,.42,oval(p,-.275,-.123,.802,.398,.342)+cut);
            double crown=creek::ease(-.02,.282,oval(p,-.343,-.172,.303,.296,-.39)+cut);
            double spur=creek::ease(-.075,.249,oval(p,.125,-.055,.344,.259,-.23)+cut);
            double saddle=creek::ease(-.06,.243,oval(p,-.57,.43,.346,.25,.24)+cut);
            low*=creek::ease(13.,33.,(at-spawnPoint()).len());
            // Foothills reach the two capes, but flatten out at the raft landing.
            double apron=creek::ease(.018,.18,e)*(1.-creek::ease(.226,.392,e))
                        *(1.-creek::ease(.40,.65,x));
            h+=apron*(1.86+1.14*relief+.46*std::cos(11*y+21*x));
            h+=low*(2.36+1.38*relief)+upland*(5.+spine*23.6+crown*39.+spur*44.+saddle*26.
                +3.84*relief+1.6*std::cos(32*x+23*y)*std::sin(24*y-7*x));
            h=erodeMassif(p,h,-.343,-.172,16.5);
        }
        else
        {
            // A tilted limestone slab and two lower spurs, with fractured
            // bedding and talus. One side drops directly into the sea.
            double scarp=1.-creek::ease(-.74,-.34,x+.12*y);
            double back=creek::ease(-.1,.379,oval(p,-.243,-.072,.421,.946,.26)+cut);
            double main=creek::ease(.016,.237,oval(p,-.408,.064,.338,.474,-.46)+cut);
            double horn=creek::ease(.006,.173,oval(p,-.475,.624,.214,.279,.27)+cut);
            double spur=creek::ease(-.08,.203,oval(p,-.015,-.478,.28,.288,.2)+cut);
            double crack=creek::bell((x+.241+.29*y+cut)/.034);
            double wall=creek::ease(.002,.063,e)*scarp;
            double broken=std::sin(47*y+6*std::cos(9*x))*.59+.41*std::cos(78*x-33*y);
            double rock=std::max(0.,back*24.+main*37.+horn*32.+spur*24.-crack*14.+broken*1.64);
            h+=low*(3.27+1.78*relief)+wall*(12.2+1.9*relief+1.83*broken)
              +creek::ease(.064,.266,e)*(rock+1.18*std::sin(rock*.596+.64*relief)+4.86);
            h=erodeMassif(p,h,-.408,.064,14.5);
        }
        return h;
    }
    return -18.;
}
// Connect the southern ridge to the existing apron. Only dry land and
// shallow seabed are added; the starting valley and old summits stay fixed.
static double southernGround(V at)
{
    V p{(-at.x-391.)/118.,(at.y+83.)/124.};
    double x=p.x,y=p.y;
    if(x< -1.39 || x>1.54 || std::abs(y)>1.64) return -18.;
    double shore=oval(p,-.12,-.13,1.087,.781,.22);
    shore=joinLand(shore,oval(p,-.44,.48,.57,.481,-.29));
    shore=joinLand(shore,oval(p,.617,.54,.61,.32,.47));
    shore=joinLand(shore,oval(p,.413,-.69,.38,.548,.34));
    shore=-joinLand(-shore,1.6*oval(p,.166,.86,.237,.504,-.48),.075);
    shore=-joinLand(-shore,1.5*oval(p,.19,-.92,.245,.405,.16),.061);
    double folds=.035*std::sin(9.*y+6.*x)+.023*std::cos(17.*y-11.*x)
                +.009*std::sin(47.*y+22.*x)+.006*std::cos(69.*x-13.*y);
    shore+=folds;
    const double edge=creek::ease(1.16,1.38,-x)+creek::ease(1.29,1.53,x)
                     +creek::ease(1.39,1.63,std::abs(y));
    double shelf=shore*(14.+28.*creek::ease(0.,.095,-shore));
    double h=std::max(-18.,shelf);
    if(shore>0.)
    {
        // Tilted strata break into shelves towards a saddle between two crests.
        double beds=.49*std::sin(17.*x+4.*y)+.27*std::cos(42.*x-9.*y)+.24*std::cos(34.*y+17.*x);
        const double crest=creek::ease(-.074,.284,oval(p,.081,-.28,.46,.358,.193)+.5*folds);
        const double buttress=creek::ease(-.08,.24,oval(p,.43,.194,.325,.42,.68)+folds);
        const double wall=creek::ease(-.05,.178,oval(p,-.365,.51,.337,.232,-.42)+folds);
        const double gap=creek::bell((y+.033-.096*std::sin(4.6*x))/.127);
        const double ridge=(crest*49.+buttress*34.+wall*25.)*(1.-.73*gap);
        const double apron=creek::ease(.051,.31,shore);
        h+=apron*(4.2+2.15*beds+ridge+1.16*std::sin(.67*ridge+2.1*beds));
        h=erodeMassif(p,h,.081,-.28,18.0);
        // A winding walkable saddle, with an irregular bank on each side.
        // Blend only the interior so the tidal shoreline stays unchanged.
        const double s=-at.x,across=std::abs(at.y-passEast(at.x));
        const double pass=creek::ease(305.,327.,s)*(1.-creek::ease(462.,481.,s))*
            (1.-creek::ease(2.3,10.1+2.1*std::cos(.14*s),across));
        const double path=11.7+4.4*creek::ease(317.,372.,s)
                         -12.8*creek::ease(419.,471.,s)+.83*std::cos(.111*s)
                         +.19*std::sin(.41*s+.31*at.y)+.064*across*across;
        h+=pass*(path-h);
    }
    return h+(-18.-h)*std::min(1.,edge);
}

// Mega-island expansion (v18): broaden Dao Binh Minh further south, southwest, and southeast
// with lush tropical bays, coastal beaches, emerald valleys, and forested ridges while leaving
// x >= -226 (north shore, spawn, creek, Thac May & Task 1-5 PCG survey) and the passEast corridor untouched.
static double expandedSouthernGround(V at)
{
    V p{(-at.x-505.)/168.,(at.y+108.)/196.};
    double x=p.x,y=p.y;
    if(x< -1.58 || x>1.24 || std::abs(y)>1.52) return -18.;
    // Broad main southern basin + dramatic Southwest Emerald Cape + Southeast Palm Peninsula + Far-South Twin Headlands
    double shore=oval(p,-.16,.02,1.12,.94,.16);
    shore=joinLand(shore,oval(p,-.48,-.78,.68,.54,-.28),.11);   // Southwest Emerald Cape
    shore=joinLand(shore,oval(p,-.52,.82,.64,.50,.32),.11);     // Southeast Palm Peninsula
    shore=joinLand(shore,oval(p,.64,-.36,.52,.56,-.22),.11);    // Far-South West Headland
    shore=joinLand(shore,oval(p,.58,.44,.48,.50,.28),.11);      // Far-South East Headland
    // Carve natural sheltered crescent bays & sandy coves along the expanded coastline
    shore=-joinLand(-shore,1.7*oval(p,.92,.06,.34,.36,.12),.08);
    shore=-joinLand(-shore,1.5*oval(p,.14,-1.08,.30,.38,-.24),.07);
    shore=-joinLand(-shore,1.5*oval(p,.18,1.06,.30,.38,.22),.07);
    double folds=.032*std::sin(8.5*y+5.5*x)+.021*std::cos(15.5*y-10.5*x)
                +.010*std::sin(41.*y+19.*x)+.006*std::cos(63.*x-15.*y);
    shore+=folds;
    const double edge=creek::ease(1.32,1.56,-x)+creek::ease(.98,1.22,x)
                     +creek::ease(1.26,1.50,std::abs(y));
    double shelf=shore*(13.5+28.*creek::ease(0.,.095,-shore));
    double h=std::max(-18.,shelf);
    if(shore>0.)
    {
        double beds=.46*std::sin(14.*x+5.*y)+.29*std::cos(34.*x-8.*y)+.25*std::cos(28.*y+15.*x);
        const double swRidge=creek::ease(-.06,.28,oval(p,-.32,-.66,.46,.34,-.22)+.5*folds);
        const double seRidge=creek::ease(-.06,.26,oval(p,-.36,.68,.44,.32,.26)+.5*folds);
        const double deepPeak=creek::ease(-.05,.30,oval(p,.36,-.26,.42,.36,-.18)+.5*folds);
        const double eastBluff=creek::ease(-.05,.26,oval(p,.34,.38,.36,.32,.22)+.5*folds);
        const double valley=creek::bell((y-.04-.14*std::sin(3.8*x))/.18);
        const double hills=(swRidge*38.+seRidge*34.+deepPeak*48.+eastBluff*36.)*(1.-.62*valley);
        const double apron=creek::ease(.045,.29,shore);
        h+=apron*(3.6+1.85*beds+hills+.92*std::sin(.62*hills+1.8*beds));
        h=erodeMassif(p,h,.36,-.26,18.0);
        // Keep the existing southern pass corridor (x in -485..-305) smoothly walkable
        const double s=-at.x, across=std::abs(at.y-passEast(at.x));
        const double passProtect=creek::ease(305.,327.,s)*(1.-creek::ease(466.,486.,s))
            *(1.-creek::ease(4.5,14.,across));
        h-=passProtect*std::max(0.,h-16.5);
    }
    return h+(-18.-h)*std::min(1.,edge);
}

double baseTerrain(V at) { return creek::carve(at,northernGround(at)); }
double beforeStream(V at)
{
    const double north=northernGround(at);
    if(at.x>=-226. || at.x<=southernLimit || std::abs(at.y+108.)>=315.) return north;
    double combined=north;
    const double south=southernGround(at);
    if(south>-18.) combined=joinLand(combined,south,std::min(2.6,18.+south));
    const double wide=expandedSouthernGround(at);
    if(wide>-18.)
    {
        // Smoothly taper north of x = -236 so x = -226 boundary stays C1 continuous and strictly equal to north.
        const double southFade=creek::ease(-226.,-244.,at.x);
        const double wideFaded=-18.+(wide+18.)*southFade;
        if(wideFaded>-18.) combined=joinLand(combined,wideFaded,std::min(3.0,18.+wideFaded));
    }
    return combined;
}
double terrain(V at) { return creek::carve(at,beforeStream(at)); }

namespace
{
struct Swell { double kx,ky,frequency,amplitude; };
// Stable wave trains. Blend energy, never rotate world coordinates under a crest.
// The last four wave trains carry the approaching squall and short crossing chop.
constexpr Swell swells[]={
    {.57,.31,-2.52,.105}, {-.29,.83,2.94,.053}, {1.62,-.85,-4.24,.024},
    {.216,.093,-1.52,.061}, {-.49,2.17,-4.67,.013},
    {.341,-.092,-1.86,.294}, {.74,-.42,-2.89,.176},
    {1.57,-.94,-4.24,.062},{2.43,-.36,-4.91,.038}
};
}
Wave wave(V p,double time,const Climate& sky)
{
    Wave result{};
    // A long envelope travels more slowly than individual crests. Explicit
    // derivatives keep near-field normals and boat contact on the same surface.
    const double packet=.078*p.x-.041*p.y-.214*time;
    const double group=.945+.118*std::cos(packet)+.054*std::sin(packet*1.7+.42);
    const double dg=-.118*std::sin(packet)+.0918*std::cos(packet*1.7+.42);
    // Intersect a second swell packet travelling obliquely. Refract the
    // shorter wave trains through it, including the chain rule for the
    // surface gradient used by the raft, shore wash and specular highlights.
    const double crossPhase=.151*p.x+.116*p.y-.412*time;
    const double shear=std::sin(crossPhase)*(.42+.36*sky.force);
    const double shearRate=std::cos(crossPhase)*(.42+.36*sky.force);
    int i=0;
    for(const auto& s:swells)
    {
        // Use a stationary basis for direction changes so phases stay continuous
        // even on distant islands. Short waves respond faster than the main swell.
        double energy=i<5?.52+1.03*sky.force:(i<7?sky.swell:sky.force*sky.force);
        if(i>=5) energy*=.77+.23*(s.kx*sky.wind.x+s.ky*sky.wind.y)/std::hypot(s.kx,s.ky);
        const double bend=s.kx*.67-s.ky*.81;
        const double theta=p.x*s.kx+p.y*s.ky+time*s.frequency+1.748*(i++)+bend*shear;
        const double amplitude=s.amplitude*energy;
        // A phase-locked second harmonic narrows crests and rounds troughs.
        const double sn=std::sin(theta),cs=std::cos(theta);
        const double steepness=.028+.048*sky.force;
        const double displacement=amplitude*(sn+steepness*(2.*sn*sn-1.));
        const double slope=amplitude*cs*(1.+4.*steepness*sn);
        result.height+=displacement;
        result.dx+=(s.kx+.151*bend*shearRate)*slope;
        result.dy+=(s.ky+.116*bend*shearRate)*slope;
    }
    result.dx=result.dx*group+result.height*.078*dg;
    result.dy=result.dy*group-result.height*.041*dg;
    result.height*=group;
    // Dispersive crossing swell. Its envelope travels at half the phase
    // velocity. Both dA and dPhase contribute to the contact normal.
    const double travel=-.466*p.x-.588*p.y;
    const double theta=travel-2.714*time+1.32;
    const double envelope=.168*(travel-1.357*time);
    const double strength=.014+.027*sky.swell;
    const double amp=strength*(.61+.39*std::cos(envelope));
    const double gradient=amp*std::cos(theta)-strength*.06552*std::sin(envelope)*std::sin(theta);
    result.height+=amp*std::sin(theta);
    result.dx-=.466*gradient;
    result.dy-=.588*gradient;
    return result;
}

Wave wave(V p,double time) { return wave(p,time,climate(time)); }
double sea(V p,double time) { return wave(p,time).height; }

int islandAt(V p)
{
    if(p.x< -226. && terrain(p)>.22) return 0;
    for(int i=0;i<3;i++)
        if((p-islands[i].center).len()<islands[i].radius*1.6 && terrain(p)>0.22) return i;
    return -1;
}

V spawnPoint() { return {-31,-90}; }

V Source::location(double t) const
{
    if(kind==Kind::Fish) return home+dir(t*.54+phase)*1.25;
    if(kind==Kind::Crab) return home+dir(phase)*std::sin(t*1.3+phase)*0.84;
    return home;
}

double Source::height(double t) const
{
    V p = location(t);
    if(kind==Kind::Fish) return std::max(terrain(p)+.18,sea(p,t)-.68+.17*std::sin(t*1.6+phase));
    return terrain(p);
}

void Game::seedWorld()
{
    // Fixed sequence across compilers. Changing this order requires a new save version.
    uint32_t state=782331;
    auto rand01=[&](){ state=1664525u*state+1013904223u; return (state>>8)/16777216.0; };
    auto add=[&](Kind kind,V p){ sources.push_back({kind,p,rand01()*tau}); };
    V start=spawnPoint();
    add(Kind::Fruit,start+V{1.65,0.85});
    add(Kind::Log,start+V{3.55,1.45});
    add(Kind::Rock,start+V{2.8,-1.2});
    add(Kind::Frond,start+V{1.2,3.8});
    add(Kind::Palm,start+V{-1.2,5.6});
    add(Kind::Palm,start+V{-4.2,-4.6});
    add(Kind::Log,start+V{-1,-3});
    add(Kind::Rock,start+V{-3,-1});
    add(Kind::Frond,start+V{-4,1.7});
    add(Kind::Rock,start+V{-.6,7.3});
    add(Kind::Log,start+V{3,-5.8});
    add(Kind::Fruit,start+V{-3.1,7.4});
    add(Kind::Crab,start+V{6,3});
    add(Kind::Palm,start+V{-10,-8});
    add(Kind::Palm,start+V{-12,6});
    add(Kind::Rock,start+V{-4,-8});
    for(const Island& land:islands)
    {
        int n = int(land.radius*2.7);
        for(int i=0;i<n;i++)
        {
            Kind k = i%3==0 ? Kind::Palm : Kind((i/3+i)%5);
            if(i%19==0) k = Kind::Crab;
            for(int j=0;j<25;j++)
            {
                V p=land.center+dir(rand01()*tau)*(land.radius*(k==Kind::Palm ? .38+.54*rand01() : .71+.38*rand01()));
                // Sample the original terrain for resource IDs in existing saves.
                double h=originalGround(p);
                if(h<(k==Kind::Palm?1.9:.42) || h>(k==Kind::Palm?21:4.3) || (p-start).len()<8.5) continue;
                bool free=true;
                for(const auto& s:sources)
                    if((s.home-p).len2()<(k==Kind::Palm?5.0:1.3)) { free=false; break; }
                if(free) { add(k,p); break; }
            }
        }
        // Place fish just outside the shoreline at regular bearings.
        for(int i=0;i<76;i++)
        {
            V face=dir(i*tau/76);
            for(double d=land.radius*.72;d<land.radius*1.3;d+=1)
            {
                V p=land.center+face*d;
                if(originalGround(p)>-1.55) continue;
                if(originalGround(p+face*2)<-1 && originalGround(p+face*4)<-1)
                    add(Kind::Fish,p+face*(1+rand01()*2));
                break;
            }
        }
    }

    // Keep the original index and respawn state. Only move stranded resources,
    // after the entire legacy sequence has been generated. Search from the old
    // location first so that resource density follows the new headlands.
    for(size_t n=16;n<sources.size();++n)
    {
        auto& item=sources[n];
        const bool fish=item.kind==Kind::Fish,palm=item.kind==Kind::Palm;
        auto suitable=[&](V p)
        {
            double h=baseTerrain(p);
            if(fish) return h< -1.61 && baseTerrain(p+V{1.3,0})<-.64 && baseTerrain(p-V{1.3,0})<-.64;
            if(palm && h>12. && (p-islands[2].center).len2()<14400.) return false;
            if(h<(palm?1.55:.34) || h>(palm?23.:5.7) || creek::bank(p)<.65) return false;
            return std::abs(baseTerrain(p+V{.7,0})-h)<.55 && std::abs(baseTerrain(p+V{0,.7})-h)<.55;
        };
        if(suitable(item.home)) continue;
        for(int k=1;k<=900;++k)
        {
            V q=item.home+dir(k*2.399963+item.phase)*(1.21+.134*k);
            if(!suitable(q) || (q-start).len2()<120) continue;
            bool clear=true;
            for(auto& other:sources)
                if(&item!=&other && (q-other.home).len2()<(palm?5.:1.28)) { clear=false; break; }
            if(clear) { item.home=q; break; }
        }
    }

    // Keep old source order and phase even where fish need a new shoreline.
    for(auto& item:sources)
    {
        if(item.home.x>=-226. || item.kind!=Kind::Fish || terrain(item.home)<-1.61) continue;
        for(int r=2;r<=250;r+=2)
        {
            bool found=false;
            for(int k=0;k<24;k++)
            {
                V q=item.home+dir(item.phase+k*tau/24.)*r;
                if(terrain(q)>-2.35) continue;
                item.home=q;
                found=true;
                break;
            }
            if(found) break;
        }
    }
    // Append a separate resource sequence. Never interleave it with OSV1 IDs.
    state=0x15ac73;
    for(size_t i=0;i<southSources;++i)
    {
        const Kind schedule[]={Kind::Palm,Kind::Log,Kind::Rock,Kind::Fruit,Kind::Frond,Kind::Crab,Kind::Fish,Kind::Palm,Kind::Log};
        const Kind kind=schedule[i%9];
        for(int attempt=0;attempt<4096;attempt++)
        {
            V q{-302.-247.*rand01(),-253.+327.*rand01()};
            const double h=terrain(q);
            if(kind==Kind::Fish ? (h> -2.42 || h< -5.1) :
               (h<.55 || h>(kind==Kind::Crab?1.42:(kind==Kind::Palm?12.:8.)))) continue;
            if(std::abs(terrain(q+V{.9,.2})-h)>.49 || std::abs(terrain(q+V{-.2,.9})-h)>.49) continue;
            bool free=true;
            for(const auto& other:sources)
                if((q-other.home).len2()<9.) { free=false; break; }
            if(free) { add(kind,q); break; }
        }
    }
}
}
