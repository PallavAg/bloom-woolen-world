// Bake soft skylight, bounce colour and finite sunlight through a miniature set.
// Units are metres in the DCC frame. The film dyes, fuzz and lens stay live.
#include "geometry.h"
struct Light{float sky,sun,warm,fill;};
Light operator+(Light a,Light b){return {a.sky+b.sky,a.sun+b.sun,a.warm+b.warm,a.fill+b.fill};}
Light operator*(Light a,float t){return {a.sky*t,a.sun*t,a.warm*t,a.fill*t};}
Light get(const Sample& s){return {s.sky,s.sun,s.warm,s.fill};}
void apply(Sample &s,Light l){s.sky=l.sky;s.sun=l.sun;s.warm=l.warm;s.fill=l.fill;}
float random01(unsigned u){u^=u>>16;u*=0x7feb352du;u^=u>>15;u*=0x846ca68bu;u^=u>>16;return u*(1.f/4294967296.f);}
bool puppet=false,night=false;
struct Fire{V centre;float power,reach;};
vector<Fire> sources;
void lightList(){
    FILE* f=fopen("Work/Lantern/Lights.txt","r");assert(f);
    float x,y,z,w,r;
    while(fscanf(f,"%f %f %f %f %f",&x,&y,&z,&w,&r)==5)
        sources.push_back({vec(x,y,z),w,r*2.18f});
    fclose(f);
}
int quality=32;
Tree tree, cotton;
Light bake(Sample const &sample,int seed,bool fringe){
    // Suspended cotton is translucent. It self-shadows softly without
    // masking the key on the ground below the miniature.
    bool cloud=sample.k==5;
    const Tree& obstacle=cloud?cotton:tree;
    V N=sample.normal(),P=sample.pos();
    int count=max(5,quality/(fringe?4:1));
    int sunN=max(4,count/2);
    float radius=puppet?.15f:cloud?1.40f:1.13f;
    float bias=puppet?.00065f:(sample.k==1||sample.k==2?.0037f:.0015f);
    V O=P+N*bias;
    V T=axis(N);V B=simd_cross(N,T);
    float sky=0,sun=0;
    V bounce=v(0);
    float angle=6.2831853f*random01(seed);
    float rnd=random01(seed+1708);
    for(int j=0;j<count;j++){
        float u=(j+rnd)/count,c=cosf(angle),s=sinf(angle);
        angle+=2.39996323f;
        V D=(T*c+B*s)*sqrtf(u)+N*sqrtf(1-u);
        float d=radius*4.f;
        int hit=obstacle.shoot(Ray(O,D),d,false);
        if(hit>=0){
            float occ=1.f/(1.f+3.4f*d/radius);
            sky+=1.f-occ;
            bounce+=obstacle.tris[hit].tint*occ;
        } else sky+=1.f;
        if(j<sunN){
            float disk=sqrtf((j+rnd)/sunN)*(puppet?.153f:cloud?.413f:.094f);
            V SD=L+disk*(X*c+Y*s);
            float dmax=16.f;
            // Thin wool still glows near the terminator.
            if(simd_dot(N,SD)<-.10f){sun+=.54f;continue;}
            int blk=obstacle.shoot(Ray(O+L*bias,SD),dmax,true);
            if(blk<0)sun+=1.f;
            else if(puppet)sun+=.055f;
        }
    }
    sky/=count;sun/=sunN;bounce/=float(count);
    if(night){
        float warm=0.f,spill=0.f;
        for(const auto &lamp:sources){
            V delta=lamp.centre-O;
            float rr=lamp.reach*lamp.reach;
            float dd=simd_dot(delta,delta);
            if(dd>=rr)continue;
            float dist=sqrtf(max(.000001f,dd));
            V sunDir=delta/dist;
            float nd=simd_dot(sunDir,N);
            float w=1.f-dd/rr;
            float energy=lamp.power*w*w/(.029f+dd);
            float visibility=.0f;
            int rays=fringe?2:clamp(quality/7,3,17);
            if(nd>-.37f) {
                V tx=axis(sunDir),ty=simd_cross(sunDir,tx);
                float spread=.132f*sqrtf(lamp.power);
                for(int i=0;i<rays;i++){
                    float radius=sqrtf((i+rnd)/rays)*spread;
                    V dir=norm(delta+radius*(tx*cosf(angle)+ty*sinf(angle)));
                    angle+=2.39996323f;
                    float dmax=dist-.071f;
                    if(dmax<.01f || tree.shoot(Ray(O+dir*bias,dir),dmax,true)<0) visibility+=1.f;
                }
                visibility/=rays;
            }
            warm+=energy*saturate(nd*.816f+.199f)*(.057f+.943f*visibility);
            spill+=energy*(.115f+.885f*sky)*(.17f+.68f*visibility+.15f*max(nd,0.f));
        }
        return {sky*(.31f+.69f*sky),sun,warm,spill};
    }
    if(cloud)return {.40f+.6f*sky,.31f+.69f*sun,.051f,.03f};
    if(puppet)sun=.15f+.85f*sun;
    float amount=.48f+.52f*sky;
    return {sky*amount,sun,bounce.x*.60f*amount,bounce.y*.54f*amount};
}
void filter(Mesh& mesh){
    auto& vs=mesh.vertices;
    vector<Light> sum(vs.size());
    vector<float> acc(vs.size());
    for(auto f:mesh.faces){
        for(auto [a,b]:{pair(f.a,f.b),pair(f.b,f.c),pair(f.c,f.a)}){
            float w=saturate(simd_dot(vs[a].normal(),vs[b].normal()));
            sum[a]=sum[a]+get(vs[b])*w;sum[b]=sum[b]+get(vs[a])*w;acc[a]+=w;acc[b]+=w;
        }
    }
    for(int i=0;i<vs.size();i++)if(acc[i]>0.f){
        Light l=get(vs[i]);
        Light m=sum[i]*(1.f/acc[i]);
        Light mixed=l*.55f+m*.45f;
        mixed.sun=l.sun*.78f+m.sun*.22f;
        apply(vs[i],mixed);
    }
}
int main(int argc, char** argv){
    if(argc<2)return 1;
    auto begin=chrono::steady_clock::now();
    string name=argv[1];
    const bool embroidery=(name=="Prelude");
    puppet=(name=="Pip")||embroidery;
    // The embroidery uses all four lighting fields as strand coordinates.
    // Temporarily save them while baking, then pack occlusion into alpha.
    vector<vector<Light>> axisData;
    night=(name=="Grove");if(night)lightList();
    if(argc>2)quality=atoi(argv[2]);
    FILE* in=fopen(("Work/"+name+".raw").c_str(),"rb");
    assert(in);
    uint32_t header[2];fread(header,sizeof(header),1,in);
    assert(header[0]==0x314d4f4c && header[1]<6000);
    vector<Mesh> meshes(header[1]);
    if(embroidery)axisData.resize(meshes.size());
    struct Job{int m,start,end;};
    vector<Job> jobs;
    for(int i=0;i<meshes.size();i++){
        Mesh& m=meshes[i];
        fread(&m.p,sizeof(Piece),1,in);
        m.vertices.resize(m.p.nv);m.faces.resize(m.p.nt);
        size_t nv=fread(m.vertices.data(),sizeof(Sample),m.p.nv,in);
        size_t nf=fread(m.faces.data(),sizeof(Face),m.p.nt,in);
        assert(nv==m.p.nv && nf==m.p.nt);
        if(embroidery){
            auto& source=axisData[i];source.reserve(nv);
            for(const auto& sample:m.vertices)source.push_back(get(sample));
        }
        tree.add(m);
        if(m.p.layer==0 && !m.vertices.empty() && m.vertices.front().k==5)cotton.add(m,true);
        if(m.p.layer==1){
            int start=0,last=-1;
            for(Face f:m.faces){
                if(f.a>last && last!=-1){m.spans.push_back({start,last+1});start=f.a;}
                last=max(last,max(f.a,max(f.b,f.c)));
            }
            m.spans.push_back({start,int(nv)});
        }
        int n=m.p.layer==1?int(m.spans.size()):int(nv);
        if(m.p.layer==0||m.p.layer==1)for(int j=0;j<n;j+=256) jobs.push_back({i,j,min(j+256,n)});
    }
    fclose(in);
    tree.finish();
    if(!cotton.tris.empty())cotton.finish();
    printf("Soaking %s, %zu triangles, %zu patches, %d hemispherical samples\n",name.c_str(),tree.tris.size(),jobs.size(),quality);fflush(stdout);
    atomic<int> cursor{0};vector<thread> pool;
    auto work=[&](){
        for(;;){
            int id=cursor.fetch_add(1);if(id>=jobs.size())return;
            auto [mi,a,b]=jobs[id];
            Mesh& m=meshes[mi];bool fringe=m.p.layer==1;
            for(int j=a;j<b;j++){
                int l=fringe?m.spans[j].first:j,r=fringe?m.spans[j].second:j+1;
                Light data=bake(m.vertices[(l+r)/2],j*27485+mi*3,fringe);
                for(int p=l;p<r;p++){
                    auto& sample=m.vertices[p];
                    if(embroidery){apply(sample,data);continue;}
                    sample.sky*=data.sky;sample.sun*=data.sun;sample.warm=data.warm;sample.fill=data.fill;
                }
            }
        }
    };
    for(unsigned i=0;i<min(12u,max(2u,thread::hardware_concurrency()));i++)pool.emplace_back(work);
    for(auto& t:pool)t.join();
    FILE* out=fopen(("Work/"+name+".part").c_str(),"wb");
    fwrite(header,sizeof(header),1,out);
    for(auto& m:meshes){
        if(m.p.layer==0)filter(m);
        if(embroidery){
            auto& source=axisData[&m-meshes.data()];
            for(size_t i=0;i<m.vertices.size();++i){
                auto& sample=m.vertices[i];
                sample.f=saturate(.051f+.657f*sample.sky+.316f*sample.sun);
                apply(sample,source[i]);
            }
        }
        fwrite(&m.p,sizeof(Piece),1,out);
        fwrite(m.vertices.data(),sizeof(Sample),m.vertices.size(),out);
        fwrite(m.faces.data(),sizeof(Face),m.faces.size(),out);
    }
    fclose(out);
    filesystem::rename("Work/"+name+".part","Content/Loom/"+name+".loom");
    printf("Soak %s in %.3fs\n",name.c_str(),chrono::duration<double>(chrono::steady_clock::now()-begin).count());
}
