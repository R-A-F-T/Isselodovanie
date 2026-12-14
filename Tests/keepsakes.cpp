#include "AlderKeepsakes.h"
#include "AlderClip.h"
#include <cassert>
#include <cstdio>
#include <array>
struct Pixel{int R=0,G=255,B=0;};
int main(){
    using namespace AlderKeepsakes;
    std::array<Pixel,64*48> solid{};
    const auto art=Downsample(solid.data(),64,48);
    for(char c:art)assert(Value(c)==12);
    for(int t=0;t<64;++t)assert(Value(Alphabet[t])==t);
    Snake game;
    game.turn(-1);assert(game.paused);
    game.turn(1);for(int i=0;i<7;++i)game.step();
    assert(game.count==4&&!game.has(game.food,game.count));
    game.turn(-Snake::cols);game.step();game.turn(-1);game.step();
    assert(!game.lost);
    const std::uint8_t sample[]={255,216,3,255,217};
    Ring ring;
    for(int i=0;i<400;++i)ring.add(250*i,sample,sizeof(sample));
    assert(ring.frames.size()==120&&ring.bytes==120*5&&ring.frames.front().ms==70000);
    AlderClip::Movie film(true);
    for(const auto& f:ring.frames)assert(film.Add(f.jpeg.data(),f.jpeg.size(),f.ms-ring.frames.front().ms));
    const auto& bytes=film.Finish(30000);
    bool found=false;
    for(std::size_t n=0;n+24<bytes.size();++n)if(bytes[n]=='m'&&bytes[n+1]=='v'&&bytes[n+2]=='h'&&bytes[n+3]=='d'){
        found=true;assert(bytes[n+22]==117&&bytes[n+23]==48);
    }
    assert(found);
    std::vector<std::uint8_t> large(1024*1024);
    for(int i=1;i<=18;++i)ring.add(100000+i*250,large.data(),large.size());
    assert(ring.bytes<=12*1024*1024);
    puts("PASS 30-second camera loop, pinned prints, keypad snake");
}
