#pragma once
#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"

// Authoring coordinates are east, south and height in metres. Convert once when submitting a vertex.
namespace AlderGeo
{
inline FVector Unreal(const FVector& V) { return FVector(-V.Y,V.X,V.Z); }
inline FVector Lift(double H) { return FVector(0,0,H); }
inline FLinearColor Ink(uint32 RGB)
{
    return FLinearColor(FColor(uint8(RGB>>16),uint8(RGB>>8),uint8(RGB),255));
}
enum ESurface { Soil, Trail, Rock, Seam, Bark, Birch, Pine, Needles, Alder, Reeds, Wood, Board, Rust, Zinc, Oxide, Concrete, Glass, Canvas, Water, Ice, Foam, Animal, Paper, Asphalt, SurfaceCount };
inline const TCHAR* Family(int I) {
    static const TCHAR* Names[]={TEXT("Meadow"),TEXT("Soil"),TEXT("Stone"),TEXT("Stone"),TEXT("Bark"),TEXT("Bark"),TEXT("Leaf"),TEXT("Leaf"),TEXT("Leaf"),TEXT("Leaf"),TEXT("Timber"),TEXT("Timber"),TEXT("Steel"),TEXT("Steel"),TEXT("Steel"),TEXT("Stone"),TEXT("Glass"),TEXT("Canvas"),TEXT("Water"),TEXT("Ice"),TEXT("Foam"),TEXT("Bark"),TEXT("Canvas"),TEXT("Asphalt")}; return Names[I];
}
inline FLinearColor Base(int I) {
    static const uint32 C[]={0x6C7150,0xBBAB92,0x978D8C,0xCDBCB1,0x645144,0xE2DFCE,0x304B49,0x597369,0xA1AB69,0xA9A976,0x7F6351,0xB79776,0xAC593E,0x818B86,0x556F68,0xAAA493,0x354A4B,0xD29E63,0x255964,0x91C0C7,0xD5DFD2,0x907C6A,0xDFD5AD,0x444442}; return Ink(C[I]);
}
struct FPart
{
    TArray<FVector> P,N;
    TArray<FVector2D> UV;
    TArray<FColor> C;
    TArray<int32> I;
    TArray<FProcMeshTangent> T;
};
struct FBatch
{
    FPart Sections[SurfaceCount];
    // UV projections follow dominant face orientation. Grain on a vertical trunk or post runs upwards.
    static FVector2D ProjectUV(FVector P,FVector N) {
        if(FMath::Abs(N.Z)>.68) return FVector2D(P.X,P.Y);
        if(FMath::Abs(N.X)>FMath::Abs(N.Y)) return FVector2D(P.Y,-P.Z);
        return FVector2D(P.X,-P.Z);
    }
    void Face(int S,FVector A,FVector B,FVector D,FVector Out,FLinearColor Color,
              FVector NA=FVector::ZeroVector,FVector NB=FVector::ZeroVector,FVector ND=FVector::ZeroVector) {
        FVector Normal=FVector::CrossProduct(B-A,D-A).GetSafeNormal(); if(Normal.IsNearlyZero())return;
        if(FVector::DotProduct(Normal,Out)<0){ Swap(B,D);Swap(NB,ND);Normal=-Normal; }
        auto& M=Sections[S];int32 I=M.P.Num();
        const FVector Pts[]={A,B,D},Ns[]={NA,NB,ND};
        const FVector2D UVa=ProjectUV(A,Normal), UVb=ProjectUV(B,Normal), UVd=ProjectUV(D,Normal);
        const FVector2D AB=UVb-UVa,AD=UVd-UVa;
        double Det=AB.X*AD.Y-AB.Y*AD.X;
        const FVector Tangent=FMath::Abs(Det)>1.e-7? ((B-A)*AD.Y-(D-A)*AB.Y)/Det : B-A;
        const FColor VColor=Color.ToFColor(false);
        for(int J=0;J<3;J++){
            FVector VN=Ns[J].IsNearlyZero()?Normal:Ns[J];
            M.P.Add(Unreal(Pts[J])*100.);M.N.Add(Unreal(VN));M.C.Add(VColor);
            M.UV.Add(ProjectUV(Pts[J],Normal)*.61);M.T.Add(FProcMeshTangent(Unreal((Tangent-VN*FVector::DotProduct(Tangent,VN)).GetSafeNormal()),Det<0));
        }
        // Unreal's front faces use clockwise indices; the authored normals point outward.
        M.I.Add(I);M.I.Add(I+2);M.I.Add(I+1);
    }
    void Quad(int S,FVector A,FVector B,FVector C,FVector D,FVector Out,FLinearColor Tint) {
        Face(S,A,B,C,Out,Tint);Face(S,A,C,D,Out,Tint);
    }
    void Box(int S,FVector P,FVector Size,FLinearColor C,double Yaw=0) {
        FVector V[8]; const double Co=FMath::Cos(Yaw),Si=FMath::Sin(Yaw);
        for(int I=0;I<8;I++){
            const double X=(I&1?.5:-.5)*Size.X,Y=(I&2?.5:-.5)*Size.Y;
            V[I]=P+FVector(X*Co-Y*Si,X*Si+Y*Co,(I&4?.5:-.5)*Size.Z);
        }
        static const int Faces[][4]={{0,1,3,2},{4,6,7,5},{0,4,5,1},{2,3,7,6},{0,2,6,4},{1,5,7,3}};
        for(auto& F:Faces){const FVector Out=(V[F[0]]+V[F[1]]+V[F[2]]+V[F[3]])*.25-P;
            Quad(S,V[F[0]],V[F[1]],V[F[2]],V[F[3]],Out,C);}
    }
    void Rod(int S,FVector A,FVector B,double RA,double RB,int Seg,FLinearColor C) {
        const FVector Dir=(B-A).GetSafeNormal();if(Dir.IsNearlyZero())return;
        const FVector Ref=FMath::Abs(Dir.Z)<.9?FVector::UpVector:FVector::ForwardVector;
        const FVector U=FVector::CrossProduct(Dir,Ref).GetSafeNormal(),V=FVector::CrossProduct(Dir,U);
        for(int J=0;J<Seg;J++){
            double T1=2*PI*J/Seg,T2=2*PI*(J+1)/Seg;
            FVector R1=U*FMath::Cos(T1)+V*FMath::Sin(T1),R2=U*FMath::Cos(T2)+V*FMath::Sin(T2);
            Quad(S,A+R1*RA,A+R2*RA,B+R2*RB,B+R1*RB,R1+R2,C);
            if(RA>.0001)Face(S,A,A+R2*RA,A+R1*RA,-Dir,C);
            if(RB>.0001)Face(S,B,B+R1*RB,B+R2*RB,Dir,C);
        }
    }
    void Blob(int S,FVector P,FVector Radius,FLinearColor C,int Ring=8,int Rows=4,double Weave=.07,float Phase=0.f){
        auto Point=[&](int R,int I){
            const double Ph=PI*(double(R)/Rows-.5), Az=2*PI*(I%Ring)/Ring+((R&1)?.13:0)+Phase;
            const double Noise=1.+Weave*(FMath::Sin(3*Az+2.*Ph+Phase)+.5*FMath::Sin(5*Az-3.*Ph));
            return P+FVector(FMath::Cos(Ph)*FMath::Cos(Az)*Radius.X*Noise,FMath::Cos(Ph)*FMath::Sin(Az)*Radius.Y*Noise,FMath::Sin(Ph)*Radius.Z);
        };
        auto Normal=[&](FVector Q){ const FVector D=Q-P; return FVector(D.X/FMath::Square(Radius.X),D.Y/FMath::Square(Radius.Y),D.Z/FMath::Square(Radius.Z)).GetSafeNormal(); };
        for(int R=0;R<Rows;R++)for(int I=0;I<Ring;I++){
            FVector A=Point(R,I),B=Point(R,I+1),D=Point(R+1,I),E=Point(R+1,I+1);
            const FVector Out=(A+B+D+E)*.25-P;
            const FLinearColor Tone=C*(.97f+.06f*((I+2*R)%5)/4.f);
            if(R!=0) Face(S,A,B,D,Out,Tone,Normal(A),Normal(B),Normal(D));
            if(R!=Rows-1) Face(S,B,E,D,Out,Tone,Normal(B),Normal(E),Normal(D));
        }
    }
    void Install(UProceduralMeshComponent* Mesh,TFunctionRef<UMaterialInterface*(int)> Mat) const {
        for(int S=0;S<SurfaceCount;S++){const FPart& M=Sections[S];if(M.I.IsEmpty())continue;
            Mesh->CreateMeshSection(S,M.P,M.I,M.N,M.UV,M.C,M.T,false);Mesh->SetMaterial(S,Mat(S));}
    }
};
}
