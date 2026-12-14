#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <unordered_map>

// Height field in the same east/south quarter-metre coordinates as fleet.js.
// Only vertices close to changed ground are materialised. The rest of the
// landscape keeps its inexpensive, immutable distant banks.
namespace AlderPowder
{
struct Vertex {
    int cut=0, rim=0;
    float bank=0;
    // The undisturbed map is the hard floor. Give displaced snow space
    // above it and always stop cutting at that floor, even under a plough.
    double rise() const {
        return std::max(.009, (double(bank)+rim-cut)*.01+.009);
    }
};
struct Field {
    static constexpr int stride=32768;
    static constexpr int key(int x,int z){return (x+12288)*stride+z+12288;}
    static constexpr int east(int k){return k/stride-12288;}
    static constexpr int south(int k){return k%stride-12288;}
    std::unordered_map<int,Vertex> nodes;
    Vertex sample(int x,int z) const {
        const auto it=nodes.find(key(x,z));
        return it==nodes.end()?Vertex{}:it->second;
    }
    template<class Ch> bool read(const Ch* data,int count){
        nodes.clear();
        if(count%7||count>7*1100||count<0)return false;
        nodes.reserve(static_cast<unsigned>(count));
        for(int i=0;i<count;i+=7){
            int d[7];
            for(int j=0;j<7;++j){
                d[j]=int(data[i+j])-48;
                if(d[j]<0||d[j]>63){nodes.clear();return false;}
            }
            const int x=(d[0]<<8)+(d[1]<<2)+(d[2]>>4)-8192;
            const int z=((d[2]&15)<<10)+(d[3]<<4)+(d[4]>>2)-8192;
            const int h=((d[4]&3)<<7)+(d[5]<<1)+d[6]-128;
            if(d[6]>1||std::abs(x)>7300||std::abs(z)>7300||h< -60||h>215){
                nodes.clear();return false;
            }
            nodes[key(x,z)].cut=h;
            // Blend a raised shoulder into undisturbed snow only on the two
            // neighbouring rings. A wider/deeper cut piles a taller shoulder.
            const int rim=std::min(16,std::max(2,h));
            for(int u=-2;u<=2;++u)for(int v=-2;v<=2;++v){
                const int r2=u*u+v*v;
                if(r2>5)continue;
                auto& n=nodes[key(x+u,z+v)];
                n.rim=std::max(n.rim,r2<=1?rim:r2<=2?rim*2/3:rim/5);
            }
        }
        return true;
    }
    // A changed bank is replaced in full, including its previously hidden
    // back face. Overlapping banks form one envelope instead of two sheets.
    bool bank(double x,double z,double radius){
        if(nodes.empty()||radius<=0.||radius>8.)return false;
        const double a=x*4,b=z*4,r=radius*4;
        const int x0=int(std::floor(a-r)),x1=int(std::ceil(a+r));
        const int z0=int(std::floor(b-r)),z1=int(std::ceil(b+r));
        bool touched=false;
        for(int i=x0;i<=x1&&!touched;++i)for(int j=z0;j<=z1;++j)
            if((i-a)*(i-a)+(j-b)*(j-b)<r*r&&sample(i,j).cut){touched=true;break;}
        if(!touched)return false;
        const double height=std::clamp(61.*radius,34.,150.);
        for(int i=x0;i<=x1;++i)for(int j=z0;j<=z1;++j){
            const double t=1.-((i-a)*(i-a)+(j-b)*(j-b))/(r*r);
            if(t<=0)continue;
            auto& n=nodes[key(i,j)];
            n.bank=std::max(n.bank,float(t*height));
        }
        return true;
    }
};
}
