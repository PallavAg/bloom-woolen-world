#pragma once
// The Blender mesh format and a triangle hierarchy shared by the light bake and fiber tests.
#include <simd/simd.h>
#include <atomic>
#include <chrono>
#include <cmath>
#include <string>
#include <cstdio>
#include <vector>
#include <algorithm>
#include <thread>
#include <cassert>
#include <numeric>
#include <filesystem>
using namespace std;
using V=simd_float3;
inline V vec(float x,float y,float z){return V{x,y,z};}
inline V v(float x){return vec(x,x,x);}
inline V norm(V a){float r=simd_dot(a,a);return r>1.e-16f?a/sqrtf(r):V{0,0,1};}
inline V axis(V n){return norm(simd_cross(n, fabsf(n.x)>.9f ? V{0,1,0} : V{1,0,0}));}
const V L=norm(V{-.566f,.705f,.427f}), X=axis(L), Y=simd_cross(L,X);
inline float saturate(float x){return max(0.f,min(1.f,x));}
struct Sample {
    float x,y,z,nx,ny,nz,u,v,k,size,sky,sun,warm,fill,r,g,b,f;
    V pos()const{return {x,y,z};}
    V normal()const{return norm(V{nx,ny,nz});}
    V tint()const{return V{r,g,b}*V{r,g,b};}
};
struct Piece{
    char name[48];unsigned int nv,nt,layer;float pivot[3];
};
static_assert(sizeof(Piece)==72 && sizeof(Sample)==72);
struct Face{int a,b,c;};
struct Mesh{
    Piece p; vector<Sample> vertices;vector<Face> faces;
    vector<pair<int,int>> spans;
};
struct Ray {
    V O,D,R;
    Ray(V a,V b):O(a),D(b),R(v(1.f)/b){}
};
struct Box{
    V lo=v(1.e9f),hi=v(-1.e9f);
    void add(const V p){lo=simd_min(lo,p);hi=simd_max(hi,p);}
    void add(const Box& b){lo=simd_min(lo,b.lo);hi=simd_max(hi,b.hi);}
    float area()const {V w=hi-lo;return max(0.f,w.x*w.y+w.z*(w.x+w.y));}
    inline float intersect(const Ray& r,float d)const{
        V a=(lo-r.O)*r.R,b=(hi-r.O)*r.R;
        float l=simd_reduce_max(simd_min(a,b));
        float h=simd_reduce_min(simd_max(a,b));
        return min(h,d)>=max(0.f,l)? l:1.e11f;
    }
};
struct Tri{
    V a,e,f,tint;
    inline float hit(const Ray &r)const{
        V p=simd_cross(r.D,f);
        V s=r.O-a;
        float det=simd_dot(e,p);
        float u=simd_dot(s,p)/det;
        V q=simd_cross(s,e);
        float t=simd_dot(f,q)/det;
        float w=simd_dot(r.D,q)/det;
        return u>=0 && w>=0 && u+w<=1 && t>1.e-5f?t:1.e11f;
    }
};
struct BuildTri { Box b;V c;unsigned idx; };
struct Node{ Box box;int a=0,n=0; };
struct Tree{
    vector<Node> nodes;
    vector<Tri> tris;
    vector<BuildTri> build;
    void add(Mesh& m, bool cloudsOnly=false){
        if(m.p.layer!=0)return;
        for(auto [i,j,k]:m.faces){
            const auto &a=m.vertices[i],&b=m.vertices[j],&c=m.vertices[k];
            if((a.k==5)!=cloudsOnly || a.k==14 || a.k==22 || a.k==23 || a.k==27 || a.k==32 || a.k==34 || a.k==35)continue;
            V p=a.pos(),q=b.pos(),r=c.pos();
            V nor=simd_cross(q-p,r-p);
            if(simd_dot(nor,nor)<1e-19f)continue;
            V tx=(a.tint()+b.tint()+c.tint())*(1.f/3.f);
            tx*=.45f+.83f*saturate(simd_dot(a.normal(),L));
            BuildTri item;
            item.b.add(p);item.b.add(q);item.b.add(r);
            item.c=(p+q+r)*(1.f/3.f);
            item.idx=unsigned(tris.size());
            build.push_back(item);
            tris.push_back({p,q-p,r-p,tx});
        }
    }
    void split(int i,int a,int n,int depth){
        Box bb,cc;
        for(int k=a;k<a+n;k++){bb.add(build[k].b);cc.add(build[k].c);}
        nodes[i].box=bb;
        if(n<=5||depth>=50){nodes[i].a=a;nodes[i].n=n;return;}
        constexpr int B=12;
        float cost=1.e20f;
        int best=-1;
        float cut=0;
        for(int axis=0;axis<3;axis++){
            float lo=cc.lo[axis], step=(cc.hi[axis]-lo)/B;
            if(step<1e-8f)continue;
            Box bin[B];int count[B]{};
            float div=1.f/step;
            for(int k=a;k<a+n;k++){
                int j=min(B-1,int((build[k].c[axis]-lo)*div));
                bin[j].add(build[k].b);count[j]++;
            }
            Box left,right;int n0=0,n1=0;
            float costs[B]{};
            for(int k=0;k<B-1;k++){
                if(count[k]){left.add(bin[k]);n0+=count[k];}
                costs[k]=left.area()*n0;
            }
            for(int k=B-1;k>0;k--){
                if(count[k]){right.add(bin[k]);n1+=count[k];}
                float d=costs[k-1]+right.area()*n1;
                if(n1>0 && n1<n && d<cost){cost=d;best=axis;cut=lo+k*step;}
            }
        }
        int mid=a+n/2;
        if(best>=0)mid=int(partition(build.begin()+a,build.begin()+a+n,[&](const auto& t){return t.c[best]<cut;})-build.begin());
        if(mid==a||mid==a+n)mid=a+n/2;
        int next=(int)nodes.size();nodes[i].a=next;
        nodes.resize(next+2);
        split(next,a,mid-a,depth+1);split(next+1,mid,a+n-mid,depth+1);
    }
    void finish(){
        nodes.reserve(tris.size()*2);nodes.resize(1);
        split(0,0,(int)tris.size(),0);
        vector<Tri> sorted;sorted.reserve(tris.size());
        for(auto& f:build)sorted.push_back(tris[f.idx]);
        tris.swap(sorted);build.clear();build.shrink_to_fit();
    }
    int shoot(const Ray& r,float& limit,bool any)const{
        int stack[96],top=0;
        int node=0,result=-1;
        while(true){
            auto const& h=nodes[node];
            if(h.n){
                for(int k=h.a;k<h.a+h.n;k++){
                    float t=tris[k].hit(r);
                    if(t<limit){limit=t;result=k;if(any)return k;}
                }
            } else {
                int a=h.a;
                float u=nodes[a].box.intersect(r,limit);
                float w=nodes[a+1].box.intersect(r,limit);
                if(min(u,w)<limit){
                    bool t=u>w;
                    if(max(u,w)<limit)stack[top++]=a+1-t;
                    node=a+t;continue;
                }
            }
            if(top==0)break;
            node=stack[--top];
        }
        return result;
    }
};
