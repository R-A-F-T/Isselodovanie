#pragma once

// A short, silent QuickTime track made from independent JPEGs. This file is
// independent of Slate so the exact bytes produced in a build can be tested
// on a machine without UE or a hardware video encoder.
#include <cstddef>
#include <cstdint>
#include <vector>

namespace AlderClip
{
constexpr int Width=640,Height=360;
constexpr int FramesPerSecond=10,Seconds=15;
constexpr int MaxFrames=FramesPerSecond*Seconds;
constexpr int TimeScale=1000,Limit=Seconds*TimeScale;

// Keep the whole viewfinder, even on a 16:10 laptop or after a window resize.
// Four taps per pixel put an upper bound on the CPU cost at Retina resolutions.
template<class Color>
bool FitFrame(const Color* Source,int W,int H,Color* Dest)
{
    if(!Source||!Dest||W<1||H<1||W>32768||H>32768)return false;
    const bool Wide=W*Height>=H*Width;
    const int DrawW=Wide?Width:(W*Height/H);
    const int DrawH=Wide?(H*Width/W):Height;
    if(!DrawW||!DrawH)return false;
    const int Left=(Width-DrawW)/2,Top=(Height-DrawH)/2;
    int X1[Width],X2[Width];
    for(int X=0;X<DrawW;++X){
        X1[X]=(4*X+1)*W/(4*DrawW);
        X2[X]=(4*X+3)*W/(4*DrawW);
    }
    for(int Y=0;Y<Height;++Y){
        Color* Row=Dest+Y*Width;
        if(Y<Top||Y>=Top+DrawH){
            for(int X=0;X<Width;++X)Row[X]=Color(0,0,0,255);
            continue;
        }
        for(int X=0;X<Left;++X)Row[X]=Color(0,0,0,255);
        const auto* Upper=Source+((4*(Y-Top)+1)*H/(4*DrawH))*W;
        const auto* Lower=Source+((4*(Y-Top)+3)*H/(4*DrawH))*W;
        for(int X=0;X<DrawW;++X){
            const auto &A=Upper[X1[X]],&B=Upper[X2[X]],&C=Lower[X1[X]],&D=Lower[X2[X]];
            Row[X+Left]=Color((A.R+B.R+C.R+D.R+2)/4,(A.G+B.G+C.G+D.G+2)/4,(A.B+B.B+C.B+D.B+2)/4,255);
        }
        for(int X=Left+DrawW;X<Width;++X)Row[X]=Color(0,0,0,255);
    }
    return true;
}

class Movie
{
    using Byte=std::uint8_t;
    using Word=std::uint32_t;
    struct Sample { Word Bytes,Start; };
    std::vector<Sample> Samples;
    std::vector<Byte> Data;
    Word Media=0;
    bool Done=false;
    int DurationLimit=Limit;
    void U16(Word V){Data.push_back(Byte(V>>8));Data.push_back(Byte(V));}
    void U32(Word V){U16(V>>16);U16(V);}
    void Four(const char (&Code)[5]){Data.insert(Data.end(),Code,Code+4);}
    void Zero(Word Count){Data.insert(Data.end(),Count,Byte(0));}
    Word Begin(const char (&Code)[5])
    {
        const auto At=Word(Data.size());U32(0);Four(Code);return At;
    }
    void End(Word At)
    {
        const auto Size=Word(Data.size())-At;
        for(int I=0;I<4;++I)Data[At+I]=Byte(Size>>(24-I*8));
    }
    void Matrix()
    {
        for(int I=0;I<9;++I)U32(I==8?0x40000000u:(I==0||I==4)?0x10000u:0);
    }
    void Handler(const char (&Kind)[5],const char (&Name)[5])
    {
        const auto At=Begin("hdlr");U32(0);Four(Kind);Four(Name);Zero(13);End(At);
    }
    // A single chunk at the start of mdat. No interleaving or B-frames.
    void SampleTable(Word Duration)
    {
        const auto N=Word(Samples.size());
        const auto Table=Begin("stbl");
        const auto Description=Begin("stsd");U32(0);U32(1);
        const auto Codec=Begin("jpeg");
        Zero(6);U16(1);Zero(16);
        U16(Width);U16(Height);U32(72<<16);U32(72<<16);U32(0);U16(1);
        Data.push_back(4);Four("JPEG");Zero(27);U16(24);U16(0xffff);
        End(Codec);End(Description);
        // Actual capture times keep slow frames and missed ticks in sync.
        const auto Times=Begin("stts");U32(0);U32(N);
        for(Word I=0;I<N;++I){
            U32(1);U32((I+1<N?Samples[I+1].Start:Duration)-Samples[I].Start);
        }
        End(Times);
        const auto Chunks=Begin("stsc");U32(0);U32(1);U32(1);U32(N);U32(1);End(Chunks);
        const auto Sizes=Begin("stsz");U32(0);U32(0);U32(N);
        for(const auto& Frame:Samples)U32(Frame.Bytes);
        End(Sizes);
        const auto Offset=Begin("stco");U32(0);U32(1);U32(Media+8);End(Offset);
        End(Table);
    }
public:
    explicit Movie(bool Dash=false):DurationLimit(Dash?30000:Limit)
    {
        Data.reserve(2*1024*1024);Samples.reserve(MaxFrames);
        const auto Type=Begin("ftyp");Four("qt  ");U32(0);Four("qt  ");End(Type);
        Media=Begin("mdat");
    }
    bool Empty()const{return Samples.empty();}
    bool Full()const{return Samples.size()>=MaxFrames;}
    bool Add(const Byte* Jpeg,std::size_t Size,int Millis)
    {
        if(Done||Full()||!Jpeg||Size<4||Size>1024*1024||Millis<0||Millis>=DurationLimit)return false;
        if(Data.size()+Size>24*1024*1024||Jpeg[0]!=255||Jpeg[1]!=216||
           Jpeg[Size-2]!=255||Jpeg[Size-1]!=217)return false;
        if(!Empty()&&Word(Millis)<=Samples.back().Start)return false;
        Samples.push_back({Word(Size),Empty()?0u:Word(Millis)});
        Data.insert(Data.end(),Jpeg,Jpeg+Size);
        return true;
    }
    const std::vector<Byte>& Finish(int Millis)
    {
        if(Done)return Data;
        Done=true;
        if(Empty()){Data.clear();return Data;}
        const auto Minimum=Samples.back().Start+1;
        const Word Duration=Millis>=DurationLimit?Word(DurationLimit):Millis<int(Minimum)?Minimum:Word(Millis);
        End(Media);
        const auto MovieAtom=Begin("moov");
        const auto Header=Begin("mvhd");
        Zero(12);U32(TimeScale);U32(Duration);U32(1<<16);U16(1<<8);
        Zero(10);Matrix();Zero(24);U32(2);End(Header);
        const auto Track=Begin("trak");
        const auto Tk=Begin("tkhd");
        U32(7);Zero(8);U32(1);U32(0);U32(Duration);Zero(16);Matrix();
        U32(Width<<16);U32(Height<<16);End(Tk);
        const auto Stream=Begin("mdia");
        const auto Info=Begin("mdhd");Zero(12);U32(TimeScale);U32(Duration);Zero(4);End(Info);
        Handler("mhlr","vide");
        const auto Video=Begin("minf");
        const auto Settings=Begin("vmhd");U32(1);Zero(8);End(Settings);
        Handler("dhlr","alis");
        const auto DataInfo=Begin("dinf");
        const auto References=Begin("dref");U32(0);U32(1);
        const auto Local=Begin("alis");U32(1);End(Local);
        End(References);End(DataInfo);
        SampleTable(Duration);
        End(Video);End(Stream);End(Track);End(MovieAtom);
        return Data;
    }
};
}
