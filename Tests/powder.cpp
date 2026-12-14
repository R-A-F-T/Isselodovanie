#include "AlderSnowSurface.h"
#include <cassert>
#include <string>
#include <iostream>
int main(){
    std::string packed;
    std::getline(std::cin,packed);
    AlderPowder::Field grid;
    assert(grid.read(packed.data(),int(packed.size())));
    assert(grid.sample(-1,-1).cut==5);
    assert(grid.sample(0,0).cut==-12);
    assert(grid.sample(4,-4).cut==150);
    assert(grid.sample(-7200,7200).cut==19);
    assert(grid.sample(7123,-7012).cut==-25);
    assert(!grid.bank(90,86,1.8));
    assert(grid.bank(1.,-1.,2.2));
    const auto crest=grid.sample(4,-4);
    assert(crest.bank>134&&crest.bank<135);
    assert(crest.rise()<.011&&grid.sample(4,-3).rise()>1.3);
    const auto edge=grid.sample(0,0);
    assert(edge.rise()>edge.bank*.01+.11);
    assert(grid.bank(1.,-1.,1.)&&grid.sample(4,-4).bank==crest.bank);
    assert(!grid.read("ab",2)&&grid.nodes.empty());
    assert(!grid.read("xxxxxxx",7)&&grid.nodes.empty());
    assert(!grid.read("",7707));
    assert(grid.read("",0)&&grid.nodes.empty());
}
