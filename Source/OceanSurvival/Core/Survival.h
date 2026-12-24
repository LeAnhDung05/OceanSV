#pragma once

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// Simulation units are metres, seconds and radians. X is north, Y is east.
namespace ocean
{
constexpr double tau = 6.283185307179586;
constexpr double dayLength = 1200;
constexpr double limit = 1000;

struct V
{
    double x = 0, y = 0;
    V operator+(V b) const { return {x+b.x,y+b.y}; }
    V operator-(V b) const { return {x-b.x,y-b.y}; }
    V operator*(double k) const { return {x*k,y*k}; }
    double dot(V b) const { return x*b.x+y*b.y; }
    double len2() const { return dot(*this); }
    double len() const { return std::sqrt(len2()); }
    V right() const { return {-y,x}; }
    V unit() const { return *this*(1.0/(len()+1e-10)); }
};
inline V dir(double a) { return {std::cos(a),std::sin(a)}; }

struct Island { V center; double radius; const char* name; };
inline constexpr Island islands[] = {
    {{-175,-90},146,"Đảo Bình Minh"},
    {{260,140},92,"Đảo San Hô"},
    {{200,-415},78,"Đảo Mỏm Đá"}
};
// The 1.4 landforms remain the deterministic seed domain of existing items.
constexpr size_t originalSources=1096, southSources=180;
constexpr double southernLimit=-715.;
inline double passEast(double north)
{
    const double u=(-north-391.)/118.;
    return -87.1+11.91*std::sin(4.6*u)+.74*std::cos(.34*north);
}
double baseTerrain(V at);
double terrain(V at);
double beforeStream(V at);
struct Wave { double height,dx,dy; };
struct Climate;
Wave wave(V p,double time);
Wave wave(V p,double time,const Climate& sky);
double sea(V at, double time);
int islandAt(V p);
V spawnPoint();

enum Item { Wood, Stone, Leaf, Coconut, RawFish, Cooked, Axe, Spear, Hammer, Fire, Hut, Raft, Cleaver, Count };
inline constexpr const char* names[] = {
    "Gỗ", "Đá", "Lá cọ", "Dừa", "Hải sản tươi", "Đồ nướng",
    "Rìu đá", "Giáo", "Búa đá", "Lửa trại", "Nhà gỗ", "Bè gỗ", "Dao phay"
};
inline constexpr Item slots[] = {Axe,Spear,Hammer,Cleaver,Coconut,Cooked};
inline constexpr Item recipes[] = {Axe,Spear,Hammer,Cleaver,Fire,Hut,Raft};
inline constexpr Item bagOrder[] = {Wood,Stone,Leaf,Coconut,RawFish,Cooked,Axe,Spear,Hammer,Cleaver};
constexpr bool isBuilding(Item item) { return item==Fire || item==Hut || item==Raft; }
constexpr bool isTool(Item item) { return item==Axe || item==Spear || item==Hammer || item==Cleaver; }
constexpr bool isCraftable(Item item) { return isTool(item) || isBuilding(item); }
struct Price { int wood, stone, leaf; };
inline constexpr Price prices[] = {
    {2,2,1},{2,1,1},{2,2,1},{3,3,0},{9,0,5},{10,0,4},{2,4,2}
};
constexpr Price price(Item item) { return prices[int(item)-int(Axe)]; }

enum class Kind { Log, Rock, Frond, Fruit, Palm, Fish, Crab };
struct Source
{
    Kind kind;
    V home;
    double phase;
    double backAt = 0;
    int cuts = 0;
    V location(double t) const;
    double height(double t) const;
};
struct Structure { Item kind; V pos; double yaw; uint32_t uid = 0; };
struct Motion { double forward = 0, side = 0; bool sprint = false, jump = false, dive = false; };
struct Target { int source = -1, building = -1; };
struct Preview { Structure object; std::string reason; };

struct Game
{
    V pos;
    V velocity{}; // transient horizontal momentum, reset on spawn and load
    double z = 0, yaw = 0, pitch = 0, vz = 0;
    double time = 0, health = 100, food = 82, water = 68, energy = 100, oxygen = 100;
    bool swimming = false, exhausted = false, ateFruit = false, landed = false;
    bool sailed = false, fished = false, cooked = false;
    int visited = 1, boat = -1, bed = -1;
    double boatSpeed = 0;
    Item held = Count, plan = Count;
    double turn = 0;
    std::array<int,Count> bag{};
    std::vector<Source> sources;
    std::vector<Structure> buildings;
    std::string notice;
    double ttl = 0, swing = 0;
    unsigned revision = 0;
    uint32_t nextStructureId = 1;

    Game();
    double hour() const { return std::fmod(8.0+time*24.0/dayLength,24.0); }
    int day() const { return 1+int((time+dayLength/3)/dayLength); }
    bool diving() const { return z+1.62 < sea(pos,time)-0.04; }
    bool riding() const { return boat >= 0; }
    bool dead() const { return health <= 0; }
    void tick(double dt, Motion move);
    void say(std::string message);
    Target target() const;
    std::string prompt() const;
    std::string objective() const;
    void interact();
    void use();
    void equip(Item item);
    std::string need(Item item) const;
    void craft(Item item);
    Preview preview() const;
    void place();
    void respawn();
    bool has(Item structure) const;
    double nearestBuildingDistance(Item structure) const;
    std::string cookReason(double maxRange = 3.5) const;
    bool cookAtCampfire(double maxRange = 3.5);
    bool removeBuilding(uint32_t uid);
    std::vector<uint8_t> save() const;
    bool load(const uint8_t* data, size_t length);
private:
    void seedWorld();
    void step(double dt, Motion move);
    bool blocked(V at, double feet) const;
    void pay(Item item);
    void harvest(int id);
    void actAt(int id);
};
}
