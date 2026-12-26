// Test complete curls after lighting. Remove the ones sewn inside a solid or
// buried under other strands. The editable Blender models retain every fiber.
#include "geometry.h"

void require(bool ok){
    if(!ok){fprintf(stderr,"Invalid mesh layout or an incomplete file operation.\n");exit(1);}
}
struct Swatch {
    int piece,first,last;
    bool kept=true;
};
Tree surface;
vector<V> eyes;
vector<Mesh> setPieces;
vector<Swatch> swatches;
bool exposed(const Mesh& m,int l,int r) {
    bool water=m.vertices[l].k==9;
    V samples[24];
    int n=0;
    // Test the center of each edge along the strip. A strand is kept in its
    // entirety if even one of these points can see out of the fabric.
    if((r-l)%2)return true;
    for(int i=l;i+1<r;i+=2) {
        if(n>=24)return true;
        samples[n++]=(m.vertices[i].pos()+m.vertices[i+1].pos())*.5f;
    }
    require(n>=1);
    swap(samples[0],samples[n/2]);
    for(int i=0;i<n;i++) {
        V point=samples[i];
        for(const auto& view:eyes) {
            if(water && view.z<0)continue;
            float far=.9f;
            if(surface.shoot(Ray(point,view),far,true)<0)return true;
        }
    }
    return false;
}
int main(int argc,char** argv){
    if(argc!=3)return 2;
    auto begin=chrono::steady_clock::now();
    // Broader than the lens and lateral movement envelope, including the
    // changing elevation at the bridge and a returning view from the crane.
    for(float alt:{29.f,8.f,51.f,69.f,-14.f,18.f,42.f})
        for(float az:{0.f,62.f,-36.f,27.f,97.f,-58.f,121.f,-18.f,47.f,79.f}){
            float a=(az+.061f)*.01745329252f,b=alt*.01745329252f;
            eyes.push_back(V{-sinf(a)*cosf(b),-cosf(a)*cosf(b),sinf(b)});
        }
    FILE* file=fopen(argv[1],"rb");
    require(file);
    uint32_t h[2];require(fread(h,8,1,file)==1 && h[0]==0x314d4f4c && h[1]<6000);
    setPieces.resize(h[1]);
    for(int i=0;i<h[1];++i){
        Mesh& m=setPieces[i];
        require(fread(&m.p,72,1,file)==1);
        m.vertices.resize(m.p.nv);m.faces.resize(m.p.nt);
        require(fread(m.vertices.data(),sizeof(Sample),m.p.nv,file)==m.p.nv);
        require(fread(m.faces.data(),sizeof(Face),m.p.nt,file)==m.p.nt);
        if(string(m.p.name)=="Sails")continue;
        surface.add(m);
        if(m.p.layer!=1||m.vertices.empty()||m.vertices.front().k==5)continue;
        int start=0,last=-1;
        for(const Face& f:m.faces){
            if(f.a>last && last!=-1){
                swatches.push_back({i,start,last+1});
                start=f.a;
            }
            last=max(last,max(f.a,max(f.b,f.c)));
        }
        swatches.push_back({i,start,(int)m.p.nv});
    }
    fclose(file);surface.finish();
    printf("%zu ribbons, %zu solid triangles, %zu directions\n",swatches.size(),surface.tris.size(),eyes.size());fflush(stdout);
    atomic<int> cursor{0};vector<thread> pool;
    auto worker=[&cursor](){
        while(true){
            int base=cursor.fetch_add(96);
            if(base>=swatches.size())break;
            for(int j=base;j<min<int>(swatches.size(),base+96);++j){
                auto& s=swatches[j];
                s.kept=exposed(setPieces[s.piece],s.first,s.last);
            }
        }
    };
    for(unsigned i=0;i<min(12u,max(2u,thread::hardware_concurrency()));++i)pool.emplace_back(worker);
    for(auto& t:pool)t.join();
    for(const auto& s:swatches)if(s.kept)setPieces[s.piece].spans.push_back({s.first,s.last});
    FILE* dst=fopen(argv[2],"wb");require(dst);
    require(fwrite(h,8,1,dst)==1);
    int total=0,left=0;
    for(Mesh& m:setPieces){
        total+=m.p.nt;
        if(!m.spans.empty()){
            int count=0;
            vector<int> remap(m.p.nv,-1);
            for(auto [a,b]:m.spans){
                for(int j=a;j<b;j++){
                    remap[j]=count;
                    m.vertices[count++]=m.vertices[j];
                }
            }
            int k=0;
            for(Face f:m.faces) {
                if(remap[f.a]<0)continue;
                require(remap[f.b]>=0 && remap[f.c]>=0);
                m.faces[k++]={remap[f.a],remap[f.b],remap[f.c]};
            }
            printf("%20s  %8u to %8d triangles\n",m.p.name,m.p.nt,k);
            m.p.nv=count;m.p.nt=k;
        }
        left+=m.p.nt;
        require(fwrite(&m.p,72,1,dst)==1);
        require(fwrite(m.vertices.data(),sizeof(Sample),m.p.nv,dst)==m.p.nv);
        require(fwrite(m.faces.data(),sizeof(Face),m.p.nt,dst)==m.p.nt);
    }
    require(fclose(dst)==0);
    printf("Trim %d to %d in %.2fs\n",total,left,chrono::duration<double>(chrono::steady_clock::now()-begin).count());
}
