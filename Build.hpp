#pragma once
#include <array>
#include <compare>
#include <cstdint>
#include <locale>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace vado {
using Pos = std::array<int,3>;
enum Block { Air, Soil, Wood, Stone };
struct Edit { Pos p; Block before, after; };
using Plan = std::vector<Edit>;
using Regions = std::set<Pos>;
constexpr int side=16, limit=10000000;
inline bool valid(Pos p) {
    for(int a:p) if(a < -limit || a > limit) return false;
    return true;
}
inline Pos chunk(Pos p) {
    for(int& a:p) a=a/side-(a%side<0);
    return p;
}
// Only face neighbours are sampled by the intended first mesher.
inline void invalidate(Regions& out, Pos p) {
    out.insert(chunk(p));
    for(int axis=0;axis<3;++axis) for(int d:{-1,1}) {
        auto q=p;
        q[axis]+=d;
        out.insert(chunk(q));
    }
}
enum class Result { Ok, Empty, Invalid, Duplicate, Conflict, Unsupported, Full };
class World {
    std::uint32_t seed;
    std::map<Pos,Block> diff;
    Regions dirty;
    static constexpr std::size_t capacity=1000000;
public:
    explicit World(std::uint32_t s):seed(s){}
    // Flat test site with deterministic subsoil. Change generator version if replaced.
    Block base(Pos p) const {
        if(p[1]>0) return Air;
        auto h=seed ^ (std::uint32_t(p[0])*2654435761u) ^ std::uint32_t(p[2]);
        return p[1]==0 || h%4 ? Soil : Stone;
    }
    Block at(Pos p) const {
        auto it=diff.find(p);
        return it==diff.end()?base(p):it->second;
    }
    Regions takeDirty() { Regions r; r.swap(dirty); return r; }
    std::size_t changes() const { return diff.size(); }

    // A placement requires a solid cell immediately below, including within this plan.
    Result preview(const Plan& plan) const {
        if(plan.empty()) return Result::Empty;
        std::map<Pos,Block> pending;
        auto count=diff.size();
        for(auto [p,a,b]:plan) {
            if(!valid(p)||a==b||b<Air||b>Stone) return Result::Invalid;
            if(!pending.emplace(p,b).second) return Result::Duplicate;
            if(at(p)!=a) return Result::Conflict;
            if(a==base(p)) ++count;
            if(b==base(p)) --count;
        }
        if(count>capacity) return Result::Full;
        for(auto [p,a,b]:plan) if(a==Air && b!=Air) {
            auto below=p;
            --below[1];
            if((pending.contains(below)?pending.at(below):at(below))==Air)
                return Result::Unsupported;
        }
        return Result::Ok;
    }
    Result commit(const Plan& plan) {
        auto result=preview(plan);
        if(result!=Result::Ok) return result;
        for(auto [p,a,b]:plan) {
            if(b==base(p)) diff.erase(p);
            else diff[p]=b;
            invalidate(dirty,p);
        }
        return result;
    }
    std::string save() const {
        std::ostringstream out;
        out.imbue(std::locale::classic());
        out<<"BUILD 1 1 "<<seed<<" "<<diff.size()<<"\n";
        for(auto [p,b]:diff) out<<p[0]<<" "<<p[1]<<" "<<p[2]<<" "<<int(b)<<"\n";
        return out.str()+"END\n";
    }
    bool load(const std::string& data) {
        std::istringstream in(data);
        in.imbue(std::locale::classic());
        std::string tag;
        int schema,gen;
        long long savedSeed,n;
        if(!(in>>tag>>schema>>gen>>savedSeed>>n)||tag!="BUILD"||schema!=1||
           gen!=1||savedSeed!=seed||n<0||n>static_cast<long long>(capacity)) return false;
        std::map<Pos,Block> next;
        for(long long i=0;i<n;++i) {
            Pos p;
            int b;
            if(!(in>>p[0]>>p[1]>>p[2]>>b)||!valid(p)||b<Air||b>Stone||
               b==base(p)||!next.emplace(p,Block(b)).second) return false;
        }
        if(!(in>>tag)||tag!="END"||(in>>tag)) return false;
        for(auto [p,b]:diff) if(!next.contains(p)) invalidate(dirty,p);
        for(auto [p,b]:next) if(at(p)!=b) invalidate(dirty,p);
        diff.swap(next);
        return true;
    }
};
struct Part { Pos offset; Block material; };
inline Plan place(const std::vector<Part>& parts,Pos anchor,unsigned turns) {
    if(!valid(anchor)) return {};
    Plan plan;
    for(auto [p,b]:parts) {
        if(!valid(p)) return {};
        for(unsigned i=0;i<turns%4;++i) p={-p[2],p[1],p[0]};
        for(int i=0;i<3;++i) p[i]+=anchor[i];
        plan.push_back({p,Air,b});
    }
    return plan;
}
}
