// Tileable, physically stacked relief for underfoot wool. The R and G
// channels store the surface gradient, B includes thin-fibre optical depth
// and A records the light that can reach the free ends of an individual ply.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <vector>
#include <random>
using namespace std;
namespace {
constexpr int W = 2048, mask = W - 1;
constexpr float tau=6.2831853072f;
struct Tuft {
    float roof=0.f, tip=0.f, bias=0.f;
};
vector<Tuft> bed(W*W);
mt19937 engine(4582711);
float rnd(float a=0.f,float b=1.f){
    return a+(b-a)*float(engine() >> 8)*(1.f/16777216.f);
}
int indexAt(int x,int y){return (y&mask)*W+(x&mask);}
float sat(float a){return clamp(a,0.f,1.f);}
uint8_t pack(float f){return uint8_t(sat(f)*255.f+.5f);}
float z(int x,int y){return bed[indexAt(x,y)].roof;}
void card(int pass,int n,float meanWidth,float length,float height){
    for(int i=0;i<n;i++){
        const float a=rnd(0,W),b=rnd(0,W),base=rnd(0,tau);
        const float phase=rnd(0,tau),wave=rnd(0,tau);
        const float f0=rnd(3.8,14.9),f1=rnd(14.,33.);
        const float curl=rnd(-.055,.055),dye=rnd(-.25,.23);
        const float light=pass==2?rnd(.47,1.1):rnd(.097,.465);
        const float twist=rnd(.023,.111),arch=rnd(.16,1.);
        const int pieces=int(length*rnd(.41,1.58));
        const int plies=pass==0?2:(rnd()<.184?3:1);
        const float fuzz=rnd(-.49,.52);
        const float turn=sin(a*tau/W*3.f+1.4f*sin(2.f*tau*b/W))+.77f*cos(5.f*tau*b/W-3.f*tau*a/W);
        for(int j=0;j<plies;j++){
            float angle=base+turn+fuzz+float(j)*rnd(-.16,.16);
            float x=a+j*rnd(-5.,5.),y=b+j*rnd(-5.,5.);
            const float radius=meanWidth*rnd(.626,1.46);
            float h0=height*rnd(.516,1.114);
            float ridge=0.f;
            for(int step=0;step<pieces;step++){
                const float t=(step+.5f)/pieces;
                angle+=curl+.023f*cos(f0*t+phase)+twist*sin(f1*t+wave)+rnd(-.027,.027);
                x+=.845f*cos(angle);y+=.845f*sin(angle);
                const float taper=sat(4.75f*sin(t*3.1415926f));
                float r=radius*(.672f+.374f*taper+.085f*sin(t*21.f+wave));
                float lift=(.36f+.64f*taper)*(.78f+.141f*sin(8.7f*t+phase)+.151f*arch*sin(tau*t*.5f));
                // The next lock is supported by those below it. Compliance
                // limits growth where many turns of the same lock overlap.
                ridge=.91f*ridge+.09f*min(height*.26f,z(int(x),int(y))*.17f);
                const float top=h0*lift+ridge;
                float flash=light*taper*(.521f+.479f*abs(cos(angle+.904f)));
                int lo=int(floorf(x-r)),hi=int(ceilf(x+r));
                for(int cy=int(floorf(y-r));cy<=int(ceilf(y+r));cy++){
                    float dy=y-cy;
                    for(int cx=lo;cx<=hi;cx++){
                        float dx=x-cx,rr=(dx*dx+dy*dy)/(r*r);
                        if(rr>=1.f)continue;
                        float cover=sqrtf(1.f-rr);
                        float level=top*cover*(.91f+.09f*cover);
                        Tuft& p=bed[indexAt(cx,cy)];
                        if(level>p.roof)p={level,flash*cover,dye*cover};
                    }
                }
            }
        }
    }
}
}
int main(int argc,char**argv){
    card(0,23172,3.11f,68.f,2.21f);
    card(1,9046,2.23f,117.f,3.75f);
    card(2,3175,1.92f,142.f,6.33f);
    vector<uint8_t> data(W*W*4);
    double energy=0.,glow=0.;
    for(int j=0;j<W;j++)for(int i=0;i<W;i++){
        int c=indexAt(i,j);
        Tuft p=bed[c];
        float dx=.291f*(z(i-1,j)-z(i+1,j))+.076f*(z(i-2,j)-z(i+2,j));
        float dy=.291f*(z(i,j-1)-z(i,j+1))+.076f*(z(i,j-2)-z(i,j+2));
        float norm=1.f/sqrtf(1.f+dx*dx+dy*dy);
        dx*=norm;dy*=norm;
        float sun=sat(.465f*norm-.572f*dx+.748f*dy);
        float shade=0.f,sky=0.f;
        for(int r=1;r<=16;r++){
            int x=int(roundf(-.623f*r)),y=int(roundf(.782f*r));
            float delta=z(i+x,j+y)-p.roof;
            shade=max(shade,sat((delta-.424f*r)*1.41f/(r+1.73f)));
            if(r<10){
                sky+=sat((delta-.138f*r)/(r+1.141f));
                sky+=sat((z(i-x,j-y)-p.roof-.138f*r)/(r+1.141f));
                sky+=sat((z(i-y,j+x)-p.roof-.138f*r)/(r+1.141f));
                sky+=sat((z(i+y,j-x)-p.roof-.138f*r)/(r+1.141f));
            }
        }
        float optical=.383f+p.roof*.056f+sun*.207f+.391f*p.bias-.294f*shade-.0191f*sky;
        float glint=p.tip*(.218f+.134f*p.roof)*(.724f+.533f*sun)*(1.f-.723f*shade);
        data[4*c]=pack(optical);data[4*c+1]=pack(.5f+.498f*dy);
        data[4*c+2]=pack(.5f+.498f*dx);data[4*c+3]=pack(glint);
        energy+=sat(optical);glow+=sat(glint);
    }
    uint8_t head[18]={0,0,2,0,0,0,0,0,0,0,0,0,W&255,W>>8,W&255,W>>8,32,40};
    FILE* out=fopen(argc>1?argv[1]:"Art/Carded.tga","wb");
    if(!out)return 1;
    fwrite(head,1,sizeof(head),out);
    size_t bytes=fwrite(data.data(),1,data.size(),out);
    fclose(out);
    printf("Wool relief %d square. Average body %.4f, fibre %.4f.\n",W,energy/(W*W),glow/(W*W));
    return bytes==data.size()?0:1;
}
