#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <vector>

// The tiny print travels as 960 printable characters, with no executable or
// filesystem payload. Accumulate in 32 bits for large Retina back buffers.
namespace AlderKeepsakes {
constexpr int W=40,H=24;
constexpr char Alphabet[]="0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz_-";
inline int Value(int c){
    if(c>='0'&&c<='9')return c-'0';
    if(c>='A'&&c<='Z')return c-'A'+10;
    if(c>='a'&&c<='z')return c-'a'+36;
    return c=='_'?62:c=='-'?63:0;
}
inline int Shade(int v){return 22+((v&3)*70);}
template<class Pixel> std::array<char,W*H> Downsample(const Pixel* src,int width,int height){
    std::array<char,W*H> out{};
    if(width<W||height<H||width>16384||height>16384||!src)return out;
    const int bw=width*H>height*W?height*W/H:width,bh=height*W>width*H?width*H/W:height;
    const int dx=(width-bw)/2,dy=(height-bh)/2;
    constexpr int dither[4]={-18,9,18,-9};
    for(int y=0;y<H;++y)for(int x=0;x<W;++x){
        int r=0,g=0,b=0,n=0;
        for(int j=dy+y*bh/H;j<dy+(y+1)*bh/H;j+=2)
            for(int i=dx+x*bw/W;i<dx+(x+1)*bw/W;i+=2){
                const auto& px=src[j*width+i];r+=px.R;g+=px.G;b+=px.B;++n;
            }
        const int adjust=dither[(x&1)+2*(y&1)];
        const auto tone=[n,adjust](int sum){int v=(sum/n+adjust+6)/64;return v<0?0:v>3?3:v;};
        out[y*W+x]=Alphabet[(tone(r)<<4)|(tone(g)<<2)|tone(b)];
    }
    return out;
}
struct Snake {
    static constexpr int cols=21,rows=12;
    std::array<int,cols*rows> cells{{110,109,108}};
    int count=3,food=117,dir=1,queued=1;
    bool paused=true,lost=false;
    void turn(int d){
        if(!lost&&d!=-dir&&(d==1||d==-1||d==cols||d==-cols)){queued=d;paused=false;}
    }
    bool has(int target,int end)const{
        for(int i=0;i<end;++i)if(cells[i]==target)return true;
        return false;
    }
    void step(){
        if(paused||lost)return;
        dir=queued;
        const int head=cells[0],x=(head%cols+(dir==1?1:dir==-1?-1:0)+cols)%cols;
        const int next=((head/cols+dir/cols+rows)%rows)*cols+x;
        const bool eat=next==food;
        if(has(next,count-(eat?0:1))){lost=true;return;}
        if(eat)++count;
        for(int i=count-1;i>0;--i)cells[i]=cells[i-1];
        cells[0]=next;
        if(count==cols*rows){food=-1;lost=true;return;}
        if(eat){
            food=(food*37+count*17+31)%(cols*rows);
            while(has(food,count))food=(food+1)%(cols*rows);
        }
    }
};
// Bounded in both time and bytes. Uniform clips normally keep 120 MJPEG
// samples. Large frames under dense snowfall evict the oldest samples.
struct Ring {
    struct Frame{int ms;std::vector<std::uint8_t> jpeg;};
    std::deque<Frame> frames;
    std::size_t bytes=0;
    void add(int stamp,const std::uint8_t* data,std::size_t size){
        if(!data||size<4||size>1024*1024||(!frames.empty()&&frames.back().ms>=stamp))return;
        while(!frames.empty()&&(frames.front().ms<=stamp-30000||bytes+size>12*1024*1024||frames.size()>=120)){
            bytes-=frames.front().jpeg.size();frames.pop_front();
        }
        frames.push_back({stamp,{data,data+size}});bytes+=size;
    }
};
}
