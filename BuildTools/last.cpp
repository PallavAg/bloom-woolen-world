// A shoemaker's last. Record the exact top surface of each traversable
// triangle in the hand-built set. Small fibres are free to overlap the sole.
#include <vector>
#include <string>
#include <cstdio>
#include <cmath>
#include <algorithm>
#include <cassert>
using namespace std;
struct Header {unsigned id,n,nx,ny; float x0,y0,step,lo,hi,s0,s1;};
struct Piece {char name[48];unsigned nv,nf,layer;float p[3];};
struct Sample {float x,y,z,nx,ny,nz,u,v,k,attr[9];};
struct Face {unsigned a,b,c;};
int main(){
    FILE* target=fopen("Content/Loom/Trail.bin","r+b");
    assert(target);
    Header h;fread(&h,sizeof h,1,target);
    assert(h.id==0x31305742u);
    size_t origin=sizeof h+h.n*9*4;
    fseek(target,origin,SEEK_SET);
    vector<float> floor(h.nx*h.ny,-999.f),source(floor.size());
    fread(source.data(),4,source.size(),target);
    for(string path:{"Work/Folds.raw","Work/Bridge.raw"}){
        FILE* file=fopen(path.c_str(),"rb");assert(file);
        unsigned hd[2];fread(hd,4,2,file);assert(hd[0]==0x314D4F4C);
        for(int g=0;g<hd[1];g++){
            Piece p;fread(&p,sizeof p,1,file);
            if(p.layer){fseek(file,p.nv*sizeof(Sample)+p.nf*sizeof(Face),SEEK_CUR);continue;}
            vector<Sample> v(p.nv);vector<Face> f(p.nf);
            fread(v.data(),sizeof(Sample),p.nv,file);fread(f.data(),sizeof(Face),p.nf,file);
            for(auto& a:v){a.x=(a.x-h.x0)/h.step;a.y=(a.y-h.y0)/h.step;}
            for(auto [ia,ib,ic]:f){
                auto &a=v[ia],&b=v[ib],&c=v[ic];
                if(a.k!=1&&a.k!=2)continue;
                float ux=b.x-a.x,uy=b.y-a.y,vx=c.x-a.x,vy=c.y-a.y;
                float d=ux*vy-uy*vx;
                if(fabsf(d)<1e-7f)continue;
                int x0=max(0,int(ceilf(min({a.x,b.x,c.x}))));
                int x1=min(int(h.nx)-1,int(floorf(max({a.x,b.x,c.x}))));
                int y0=max(0,int(ceilf(min({a.y,b.y,c.y}))));
                int y1=min(int(h.ny)-1,int(floorf(max({a.y,b.y,c.y}))));
                for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){
                    float u=((x-a.x)*vy-(y-a.y)*vx)/d,w=((y-a.y)*ux-(x-a.x)*uy)/d;
                    if(u<-.00002f||w<-.00002f||u+w>1.00002f)continue;
                    auto& at=floor[y*h.nx+x];at=max(at,a.z+(b.z-a.z)*u+(c.z-a.z)*w);
                }
            }
        }
        fclose(file);
    }
    int missing=0;double avg=0.;float worst=0.;
    for(int i=0;i<floor.size();i++){
        if(floor[i]<-900.f){floor[i]=source[i];++missing;}
        float d=abs(floor[i]-source[i]);
        worst=max(worst,d);
        avg+=d;
    }
    printf("Footfall map: %zu cells, %d holes, mean change %.5fm, peak %.4fm\n",floor.size(),missing,avg/floor.size(),worst);
    fseek(target,origin,SEEK_SET);
    fwrite(floor.data(),4,floor.size(),target);fclose(target);
}
