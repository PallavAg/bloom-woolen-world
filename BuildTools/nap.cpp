// A tile of actual bent, tapering wool staples. Five depths of fibres are
// composited before converting the tangle into a normal and optical density.
#include <cmath>
#include <vector>
#include <cstdio>
#include <algorithm>
#include <random>
using namespace std;
constexpr int n=1024, N=n*n;
inline int at(int x,int y){return (x & (n-1)) + (y & (n-1))*n;}
static vector<float> H(N), D(N), top(N), pigment(N);
mt19937 rng(734917);
float r(){return (float(rng())+.5f)*(1.f/4294967296.f);}
float gauss(){return float(r()+r()+r()+r()+r()+r()-3)*1.4142f;}
void staple(bool ply,int layer){
    float x=r()*n, y=r()*n, t=r()*6.28318f;
    float phase=t; float k=.048*gauss(), w=(ply?.85f:1.04f)*(.60f+.84f*r());
    float length=(ply?260:154)*(.42f+.94f*r());
    if(ply){t=1.5708f+.145f*gauss(); k*=.09f;}
    bool corkscrew=!ply && r()<.16f; if(corkscrew) k=(.026f+.08f*r())*(r()>.5f?1:-1);
    float tint=.36f*gauss()+.1f*layer;
    int steps=int(length*1.07f);
    for(int i=0;i<steps;i++){
        float u=float(i)/steps;
        float elev=clamp(min(u,1-u)*9.f+.2f, .2f,1.f);
        float h=.32f+.68f*elev+.22f*sinf(phase+i*.045f);
        float rad=w*(.7f+.30f*elev);
        float inv=.5f/(rad*rad);
        float yy=y;
        int a=int(ceilf(rad*2.f));
        for(int j=int(yy)-a; j<=int(yy)+a;j++)for(int ix=int(x)-a;ix<=int(x)+a;ix++){
            float d2=((ix-x)*(ix-x)+(j-yy)*(j-yy))*inv;
            if(d2>2.46f) continue;
            int z=at(ix,j);
            float weight=h*expf(-d2);
            D[z]+=weight*.255f;
            if(weight>top[z]){
               top[z]=weight; pigment[z]=tint;
            }
        }
        k=clamp(k*(corkscrew?.999f:.972f)+gauss()*(ply?.00085f:.006f),-.11f,.11f);
        t+=k;
        if(ply)t=(t-1.57f)*.97f+1.57f;
        x+=cosf(t)*.94f; y+=sinf(t)*.94f;
    }
}
int main(int argc,char** argv){
    bool ply=argc>1;
    vector<float> col(N);
    for(int layer=0;layer<5;layer++){
        fill(top.begin(),top.end(),0); fill(pigment.begin(),pigment.end(),0);
        int nfibres=int((ply?5600:8400)*powf(.68f,layer));
        for(int i=0;i<nfibres;i++)staple(ply,layer);
        for(int i=0;i<N;i++){
            H[i]=H[i]*(1.f-.62f*min(1.f,top[i]))+top[i]*(.8f+layer*.14f);
            col[i]+=min(1.f,top[i])*(pigment[i]-col[i]);
        }
    }
    auto write=[&](auto &v){fwrite(v.data(),sizeof(float),N,stdout);};
    write(H);write(col);write(D);write(top);
}
