// Run from the project root with "sh Tests/atlas.sh" on macOS or Linux.
#include "AlderRoadGraph.h"
#include <cassert>
#include <iostream>
#include <set>
#include <string>

int main()
{
    using namespace AlderRoad;
    Graph g;
    // Same long edge, at-grade crossing, a slip lane ending on the shoulder
    // and an island. A disconnected target only gets a walking indication.
    g.build({{{0,0},{1000,0},8},{{500,70},{500,-70},8},
             {{30,3},{30,50},5},{{30,95},{33,95},5}});
    g.from({13,1});
    assert(g.to({36,2}).metres==26);
    assert(g.to({500,65}).metres==553);
    assert(g.to({30,48}).metres==66);
    assert(g.to({30,95}).line.empty());
    // Changing the origin must discard the previous shortest-path tree.
    g.from({500,65});
    assert(g.to({13,1}).metres==553);
    g.build({{{0,0},{0,100},5},{{0,100},{150,100},5},
             {{150,100},{150,0},5},{{150,0},{0,0},5}});
    g.from({4,0});
    assert(g.to({150,65}).metres==211);

    Point start;
    int roadCount=0,siteCount=0;
    if(!(std::cin>>start.x>>start.z>>roadCount>>siteCount)||roadCount<1||siteCount<1)return 1;
    std::vector<Road> roads(roadCount);
    for(auto& r:roads)if(!(std::cin>>r.a.x>>r.a.z>>r.b.x>>r.b.z>>r.width))return 1;
    g.build(roads);g.from(start);
    std::set<std::string> ids;
    for(int i=0;i<siteCount;++i){
        std::string id;
        Point goal;
        if(!(std::cin>>id>>goal.x>>goal.z)||!ids.insert(id).second)return 1;
        const auto route=g.to(goal);
        if(route.line.empty()&&distance(start,goal)>30){
            std::cerr<<"No connected driving route to "<<id<<"\n";
            return 1;
        }
        assert(std::abs(route.metres-g.to(goal,false).metres)<.01f);
        assert(route.metres+.05f>=distance(start,goal));
        float actual=route.approach+route.walk;
        for(int j=1;j<int(route.line.size());++j)actual+=distance(route.line[j-1],route.line[j]);
        assert(std::abs(actual-route.metres)<.1f);
    }
    for(const auto& r:roads)for(const auto p:{r.a,r.b}){
        if(distance(start,p)>30&&g.to(p).line.empty()){
            std::cerr<<"Isolated road near "<<p.x<<", "<<p.z<<"\n";
            return 1;
        }
    }
    std::cout<<"PASS atlas: "<<roadCount<<" road segments, "<<siteCount<<" destinations\n";
}
