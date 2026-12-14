// CPU test of the actual avatar meshes. The only substitutes are the UE
// value types, containers and the final renderer submission interface.
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <functional>
#include <iostream>
#include <vector>

using int32=int32_t;
using uint32=uint32_t;
using uint8=uint8_t;
using TCHAR=char;
#define PI 3.14159265358979323846f
#define TEXT(x) x
#define Swap std::swap
template<class T>using TFunctionRef=std::function<T>;
template<class T>struct TArray:std::vector<T>{
    int32 Num()const{return int32(this->size());}
    bool IsEmpty()const{return this->empty();}
    void Add(const T& t){this->push_back(t);}
};
struct FMath{
    static double Cos(double v){return std::cos(v);}
    static double Sin(double v){return std::sin(v);}
    static double Square(double v){return v*v;}
    static double Abs(double v){return std::abs(v);}
    static double Max(double a,double b){return std::max(a,b);}
};
struct FVector{
    double X,Y,Z;
    FVector(double a=0,double b=0,double c=0):X(a),Y(b),Z(c){}
    FVector operator+(FVector q)const{return {X+q.X,Y+q.Y,Z+q.Z};}
    FVector operator-(FVector q)const{return {X-q.X,Y-q.Y,Z-q.Z};}
    FVector operator*(double k)const{return {X*k,Y*k,Z*k};}
    FVector operator/(double k)const{return *this*(1./k);}
    FVector operator-()const{return {-X,-Y,-Z};}
    static double DotProduct(FVector a,FVector b){return a.X*b.X+a.Y*b.Y+a.Z*b.Z;}
    static FVector CrossProduct(FVector a,FVector b){return {a.Y*b.Z-a.Z*b.Y,a.Z*b.X-a.X*b.Z,a.X*b.Y-a.Y*b.X};}
    bool IsNearlyZero()const{return DotProduct(*this,*this)<1.e-8;}
    FVector GetSafeNormal()const{return IsNearlyZero()?FVector{}:*this/std::sqrt(DotProduct(*this,*this));}
    static const FVector UpVector,ForwardVector,ZeroVector;
};
const FVector FVector::UpVector{0,0,1}, FVector::ForwardVector{1,0,0},FVector::ZeroVector{};
struct FVector2D{
    double X,Y;
    FVector2D(double a,double b):X(a),Y(b){}
    FVector2D operator-(FVector2D q)const{return {X-q.X,Y-q.Y};}
    FVector2D operator*(double k)const{return {X*k,Y*k};}
};
struct FColor{FColor(uint8,uint8,uint8,uint8){}};
struct FLinearColor{
    FColor Value;
    explicit FLinearColor(FColor colour):Value(colour){}
    FLinearColor operator*(double)const{return *this;}
    FColor ToFColor(bool)const{return Value;}
};
struct FProcMeshTangent{FProcMeshTangent(FVector,bool){}};
struct UMaterialInterface{};
struct UProceduralMeshComponent{
    template<class... T>void CreateMeshSection(T&&...){}
    void SetMaterial(int,UMaterialInterface*){}
};
#include "AlderGeometry.h"
using namespace AlderGeo;
#include "AlderTailor.inl"

struct Bounds{
    double bottom=1000.,top=-1000.,halfWidth=0.,depth=0.;
    int triangles=0;
};
static Bounds Measure(const FBatch& b){
    Bounds out;
    const auto& m=b.Sections[Canvas];
    const int size=m.P.Num();
    assert(size%3==0&&size==m.N.Num()&&size==m.UV.Num()&&size==m.T.Num());
    assert(size==m.I.Num()&&size==m.C.Num());
    for(int i=0;i<size;++i){
        const auto& p=m.P[i];
        assert(std::isfinite(p.X)&&std::isfinite(p.Y)&&std::isfinite(p.Z));
        assert(m.I[i]>=0&&m.I[i]<size);
        assert(std::abs(FVector::DotProduct(m.N[i],m.N[i])-1.)<1.e-5);
        out.bottom=std::min(out.bottom,p.Z);
        out.top=std::max(out.top,p.Z);
        out.halfWidth=std::max(out.halfWidth,std::abs(p.Y));
        out.depth=std::max(out.depth,std::abs(p.X));
    }
    out.triangles=size/3;
    return out;
}
int main(){
    int peak=0;
    for(uint32 style=0;style<4;style++)for(bool cold:{false,true}){
        FBatch head,coat,powder,local,localPowder;
        TailorFace(head,style,cold,Ink(0x344E72));
        TailorCoat(coat,powder,style,cold,false,Ink(0x344E72));
        TailorCoat(local,localPowder,style,cold,true,Ink(0x344E72));
        const auto face=Measure(head),jacket=Measure(coat),snow=Measure(powder);
        assert(face.halfWidth<13.&&face.halfWidth>9.&&face.depth<14.);
        assert(face.top-face.bottom>22.&&face.top-face.bottom<30.);
        assert(jacket.top<37.&&jacket.bottom>=-36.1&&jacket.halfWidth<22.);
        assert(Measure(local).top<27.); // no hood at eye level in first person
        assert((snow.triangles>0)==cold&&Measure(localPowder).triangles==snow.triangles);
        // Chin overlaps the neck in all three rigs. The neck stays below the eyes.
        for(double spine:{57.,62.,74.}){
            const auto pose=TorsoFit(spine);
            const double collar=pose.Chest+pose.Scale*jacket.top;
            assert(collar>=pose.Head+face.bottom&&collar<pose.Head);
        }
        int total=face.triangles+jacket.triangles+snow.triangles;
        for(double side:{-1.,1.}){
            FBatch palm;
            TailorHand(palm,side,cold,style);
            const auto hand=Measure(palm);
            assert(hand.halfWidth<5.&&hand.depth<7.&&hand.top-hand.bottom<10.);
            assert(hand.top-hand.bottom>7.);
            total+=hand.triangles;
        }
        peak=std::max(peak,total);
    }
    assert(peak<8500);
    std::cout<<"Wardrobe, 8 variants. Peak head, torso, hands and snow "<<peak<<" triangles\n";
}
