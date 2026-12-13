#pragma once

// Units are metres in the simulation's east / south coordinate system.
// Kept independent of Slate so the same graph can be exercised on exported roads.
#include <algorithm>
#include <cmath>
#include <functional>
#include <queue>
#include <vector>

namespace AlderRoad
{
struct Point
{
    float x=0, z=0;
    Point operator+(Point b) const {return {x+b.x,z+b.z};}
    Point operator-(Point b) const {return {x-b.x,z-b.z};}
    Point operator*(float t) const {return {x*t,z*t};}
};
inline float dot(Point a,Point b){return a.x*b.x+a.z*b.z;}
inline float cross(Point a,Point b){return a.x*b.z-a.z*b.x;}
inline float length(Point a){return std::sqrt(dot(a,a));}
inline float distance(Point a,Point b){return length(b-a);}
inline Point project(Point p,Point a,Point b)
{
    const auto d=b-a;
    return a+d*std::clamp(dot(p-a,d)/std::max(.000001f,dot(d,d)),0.f,1.f);
}
struct Road {Point a,b;float width;};
struct Path
{
    std::vector<Point> line; // only the part on roads, including both projected ends
    float metres=0, approach=0, walk=0;
};

class Graph
{
    struct Link {int a,b;};
    struct Edge {int to;float metres;};
    struct Node {Point p;std::vector<Edge> next;};
    struct Snap {int link=-1;Point p;float gap=1.e20f;};
    std::vector<Node> nodes;
    std::vector<Link> links;
    std::vector<float> costs;
    std::vector<int> previous;
    Point origin;
    Snap start;

    int node(Point p)
    {
        for(int i=0;i<int(nodes.size());++i){
            const auto v=nodes[i].p-p;
            if(dot(v,v)<.0025f)return i;
        }
        nodes.push_back({p,{}});
        return int(nodes.size())-1;
    }
    void join(int a,int b)
    {
        if(a==b)return;
        for(auto edge:nodes[a].next)if(edge.to==b)return;
        const float m=distance(nodes[a].p,nodes[b].p);
        nodes[a].next.push_back({b,m});
        nodes[b].next.push_back({a,m});
        links.push_back({a,b});
    }
    Snap nearest(Point p) const
    {
        Snap result;
        for(int i=0;i<int(links.size());++i){
            const auto l=links[i];
            const Point q=project(p,nodes[l.a].p,nodes[l.b].p);
            const float m=distance(p,q);
            if(m<result.gap)result={i,q,m};
        }
        return result;
    }
public:
    void build(const std::vector<Road>& roads)
    {
        nodes.clear();links.clear();start=Snap{};
        const int n=int(roads.size());
        std::vector<std::vector<int>> cuts(n);
        for(int i=0;i<n;++i){
            const auto& road=roads[i];
            const Point v=road.b-road.a;
            if(length(v)<.05f)continue;
            cuts[i].push_back(node(road.a));
            cuts[i].push_back(node(road.b));
            for(int j=0;j<i;++j){
                const auto& other=roads[j];
                const Point u=other.b-other.a;
                const float det=cross(v,u);
                if(std::abs(det)<.00001f)continue;
                const float t=cross(other.a-road.a,u)/det,s=cross(other.a-road.a,v)/det;
                if(t<0||t>1||s<0||s>1)continue;
                const int k=node(road.a+v*t);
                cuts[i].push_back(k);cuts[j].push_back(k);
            }
        }
        // A slip lane may stop at the edge of a wider road. Only join dangling
        // ends to strips that actually touch. Don't weld parallel side streets.
        std::vector<int> count(nodes.size(),0);
        for(const auto& row:cuts)for(int k:row)++count[k];
        for(int i=0;i<n;++i){
            if(cuts[i].size()<2)continue;
            for(int k:{cuts[i][0],cuts[i][1]}){
                if(count[k]>1)continue;
                const auto p=nodes[k].p;
                float best=1.e20f;
                Point q;
                int at=-1;
                for(int j=0;j<n;++j)if(i!=j){
                    const auto& r=roads[j];
                    const auto a=project(p,r.a,r.b);
                    const float gap=distance(a,p);
                    if(gap>=(roads[i].width+r.width)*.5f+.15f||gap>=best)continue;
                    best=gap;q=a;at=j;
                }
                if(at<0)continue;
                const int end=node(q);
                cuts[at].push_back(end);join(k,end);
            }
        }
        for(int i=0;i<n;++i){
            auto& row=cuts[i];
            const auto a=roads[i].a,d=roads[i].b-a;
            std::sort(row.begin(),row.end(),[&](int l,int r){return dot(nodes[l].p-a,d)<dot(nodes[r].p-a,d);});
            for(int j=1;j<int(row.size());++j)join(row[j-1],row[j]);
        }
    }

    // One shortest-path tree serves the entire destination list, including
    // queries with both endpoints in the middle of the same long road.
    void from(Point p)
    {
        origin=p;start=nearest(p);
        if(start.link<0)return;
        costs.assign(nodes.size(),1.e20f);previous.assign(nodes.size(),-1);
        using Visit=std::pair<float,int>;
        std::priority_queue<Visit,std::vector<Visit>,std::greater<Visit>> queue;
        const auto first=links[start.link];
        for(int k:{first.a,first.b}){
            costs[k]=distance(start.p,nodes[k].p);
            queue.emplace(costs[k],k);
        }
        while(!queue.empty()){
            const auto item=queue.top();queue.pop();
            const int k=item.second;
            if(costs[k]<item.first)continue;
            for(const auto e:nodes[k].next){
                const float m=item.first+e.metres;
                if(m>=costs[e.to])continue;
                costs[e.to]=m;previous[e.to]=k;
                queue.emplace(m,e.to);
            }
        }
    }
    Path to(Point goal,bool geometry=true) const
    {
        Path result;
        const float direct=distance(origin,goal);
        result.metres=result.walk=direct;
        if(start.link<0||direct<.05f)return result;
        const auto last=nearest(goal);
        const auto pair=links[last.link];
        int end=-1;
        float best=last.link==start.link?distance(last.p,start.p):1.e20f;
        for(int k:{pair.a,pair.b}){
            const float m=costs[k]+distance(nodes[k].p,last.p);
            if(m<best){best=m;end=k;}
        }
        // Already on the foot approach, or no connected route. Never draw
        // a straight driving line across fields, water or disconnected islands.
        if(best>1.e19f||best<.1f||direct<=last.gap+1.f||
           (direct<24.f&&best+last.gap+start.gap>direct*1.35f))return result;
        result.metres=best+last.gap+start.gap;
        result.approach=start.gap;result.walk=last.gap;
        if(geometry){
            result.line.push_back(last.p);
            for(int k=end;k>=0;k=previous[k])
                if(distance(nodes[k].p,result.line.back())>.04f)result.line.push_back(nodes[k].p);
            if(distance(start.p,result.line.back())>.04f)result.line.push_back(start.p);
            std::reverse(result.line.begin(),result.line.end());
        }
        return result;
    }
};
}
