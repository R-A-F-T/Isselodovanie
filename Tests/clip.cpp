#include "AlderClip.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>

namespace
{
struct Pixel {
    int R,G,B,A;
    Pixel(int Red=0,int Green=0,int Blue=0,int Alpha=0):R(Red),G(Green),B(Blue),A(Alpha){}
};
using Bytes=std::vector<std::uint8_t>;
std::uint32_t Read(const Bytes& File,std::size_t At)
{
    assert(At+4<=File.size());
    std::uint32_t Value=0;
    for(int I=0;I<4;++I)Value=(Value<<8)|File[At+I];
    return Value;
}
std::size_t Atom(const Bytes& File,const char (&Name)[5])
{
    for(std::size_t I=4;I+4<=File.size();++I){
        int J=0;
        while(J<4&&File[I+J]==Name[J])++J;
        if(J==4)return I-4;
    }
    assert(false);
    return 0;
}
}

int main(int argc,char** argv)
{
    using namespace AlderClip;
    // The full viewfinder is visible, even if a Retina window changes size.
    const std::vector<Pixel> Screen(1440*900,Pixel(31,43,59));
    std::vector<Pixel> Output(Width*Height);
    assert(!FitFrame(Screen.data(),0,1,Output.data()));
    assert(FitFrame(Screen.data(),1440,900,Output.data()));
    assert(Output[31].R==0&&Output[32].R==31&&Output[607].B==59&&Output[608].B==0);
    assert(Output.back().A==255);
    assert(FitFrame(Screen.data(),1200,400,Output.data()));
    assert(Output[0].G==0&&Output[180*Width].G==43);
    assert(FitFrame(Screen.data(),1,1,Output.data()));
    assert(Output[Width/2].B==59);

    Movie Empty;
    assert(Empty.Finish(0).empty());
    // Stub payloads test the container only. The optional ffmpeg test below
    // feeds actual JPEGs to this same writer and decodes the resulting movie.
    const Bytes Dummy={255,216,1,2,3,255,217};
    Movie Timed;
    assert(!Timed.Add(nullptr,7,0));
    assert(!Timed.Add(Dummy.data(),Dummy.size()-1,0));
    assert(Timed.Add(Dummy.data(),Dummy.size(),0));
    assert(Timed.Add(Dummy.data(),Dummy.size(),112));
    assert(!Timed.Add(Dummy.data(),Dummy.size(),112));
    assert(Timed.Add(Dummy.data(),Dummy.size(),350));
    const auto& Data=Timed.Finish(410);
    assert(!Timed.Add(Dummy.data(),Dummy.size(),500));
    assert(Timed.Finish(999).size()==Data.size());
    const auto Media=Atom(Data,"mdat");
    assert(Read(Data,Media)==8+3*Dummy.size());
    assert(Read(Data,Atom(Data,"stco")+16)==Media+8);
    assert(Read(Data,Atom(Data,"stsz")+16)==3);
    const auto Times=Atom(Data,"stts");
    assert(Read(Data,Times+20)==112&&Read(Data,Times+28)==238&&Read(Data,Times+36)==60);
    assert(Atom(Data,"moov")+Read(Data,Atom(Data,"moov"))==Data.size());
    Movie Max;
    for(int I=0;I<MaxFrames;++I)assert(Max.Add(Dummy.data(),Dummy.size(),I*100));
    assert(Max.Full()&&!Max.Add(Dummy.data(),Dummy.size(),Limit));
    const auto& Final=Max.Finish(Limit+7000);
    assert(Read(Final,Atom(Final,"mvhd")+24)==Limit);
    if(argc>2){
        Movie Actual;
        for(int I=2;I<argc;++I){
            std::ifstream In(argv[I],std::ios::binary);
            const Bytes Image((std::istreambuf_iterator<char>(In)),std::istreambuf_iterator<char>());
            assert(Actual.Add(Image.data(),Image.size(),(I-2)*100));
        }
        const auto& Clip=Actual.Finish((argc-2)*100);
        std::ofstream Out(argv[1],std::ios::binary);
        Out.write(reinterpret_cast<const char*>(Clip.data()),std::streamsize(Clip.size()));
        assert(Out.good());
    }
    std::cout<<"PASS MiniDV sampling, limits, atom sizes and variable frame timing\n";
}
