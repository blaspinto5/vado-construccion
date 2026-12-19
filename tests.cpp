#include "Build.hpp"
#include <iostream>
#include <fstream>
#include <iterator>
using namespace vado;
#define CHECK(...) do { if(!(__VA_ARGS__)){ std::cerr<<"FAIL "<<__LINE__<<"\n"; return 1;} ++checks; } while(false)
int main(int argc,char** argv) {
    int checks=0;
    World w(42);
    std::vector<Part> wall;
    for(int x=0;x<3;x++) for(int y=2;y>=0;y--) wall.push_back({{x,y,0},Wood});
    const auto plan=place(wall,{15,1,2},0);
    CHECK(w.preview(plan)==Result::Ok);
    CHECK(!w.changes() && w.takeDirty().empty());
    CHECK(w.commit(plan)==Result::Ok);
    CHECK(w.takeDirty()==Regions{{0,0,0},{1,0,0}});
    CHECK(w.changes()==9);
    CHECK(w.commit(plan)==Result::Conflict);
    CHECK(w.commit(place(wall,{13,1,2},0))==Result::Conflict);
    CHECK(w.at({13,1,2})==Air && w.takeDirty().empty());
    CHECK(w.commit(place(wall,{4,3,5},0))==Result::Unsupported);
    CHECK(w.commit({{{4,1,3},Air,Wood},{{4,1,3},Air,Wood}})==Result::Duplicate);
    CHECK(chunk({-17,-16,-1})==Pos{-2,-1,-1});
    CHECK(w.commit(place(wall,{-1,1,-2},1))==Result::Ok);
    CHECK(w.at({-1,3,0})==Wood);
    CHECK(w.commit({{{3,0,2},Soil,Air}})==Result::Ok);
    auto saved=w.save();
    World copy(42);
    CHECK(copy.load(saved)&&copy.save()==saved&&copy.at({3,0,2})==Air);
    CHECK(!World(43).load(saved));
    CHECK(!copy.load(saved.substr(0,saved.size()-5)));
    CHECK(!copy.load("BUILD 1 2 42 0 END"));
    CHECK(!copy.load("BUILD 1 1 42 2 0 1 0 2 0 1 0 2 END"));
    CHECK(!copy.load("BUILD 1 1 42 1 0 1 0 99 END"));
    CHECK(copy.save()==saved);
    CHECK(copy.commit({{{3,0,2},Air,Soil}})==Result::Ok);
    CHECK(copy.changes()==18);
    Plan remove;
    for(auto e:plan) remove.push_back({e.p,e.after,e.before});
    CHECK(copy.commit(remove)==Result::Ok && copy.changes()==9);
    CHECK(copy.load(World(42).save()) && !copy.changes());
    Regions corner;
    invalidate(corner,{-1,0,0});
    CHECK(corner==Regions{{-1,0,0},{0,0,0},{-1,-1,0},{-1,0,-1}});
    if(argc==2) {
        std::ofstream out(argv[1],std::ios::binary);
        out<<saved;
        out.close();
        CHECK(out.good());
        std::ifstream in(argv[1],std::ios::binary);
        std::string data((std::istreambuf_iterator<char>(in)),{});
        CHECK(copy.load(data)&&copy.save()==saved);
    }
    std::cout<<checks<<" checks OK\n";
}
