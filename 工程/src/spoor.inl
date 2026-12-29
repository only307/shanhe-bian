// Sun-facing rims on two-toed impressions in the wet sand. The footprint
// field stays in the same rotated frame as the dunes. It is never sampled
// relative to the viewer or animation time.
namespace caravan {
inline float route(float u){return 150+9.24f*sinf(u*.065f)+u*.245f+1.24f*sinf(u*.184f);}
struct Foot {V p,n;float size;};
inline vector<Foot> feet;
inline void tracks(const std::filesystem::path& file){
    constexpr int nx=960,ny=2880;
    vector<float> height(nx*ny),occluded(nx*ny);
    Rng g(348569);
    auto tread=[&](V c,V forward,float w,float depth,float planted){
        int i0=int((c.dot(f)-128)*20),j0=int((c.dot(r)+64)*20);
        V side=forward.right();
        float turn=g.r(-.137f,.137f);
        for(int j=max(0,j0-14);j<=min(ny-1,j0+14);j++)
            for(int i=max(0,i0-14);i<=min(nx-1,i0+14);i++){
                V q=p(128+(i+.5f)*.05f,-64+(j+.5f)*.05f)-c;
                float z=q.dot(forward)/w;
                float x=q.dot(side)/w+turn*z;
                float edge=fabsf(x)-.439f-.084f*z;
                float dist=sqrtf(2.07f*edge*edge+.616f*z*z);
                dist+=.061f*sinf(19.17f*z+x*4)+.054f*sinf(x*13.21f-z*5.45f);
                float fall=smooth(1,.51f,dist);
                float rim=smooth(.327f,.036f,fabsf(dist-1.027f));
                size_t a=j*nx+i;
                float h=depth*(.247f*rim-fall);
                height[a]=h<0?min(height[a],h):height[a]<0?height[a]:max(height[a],h);
                occluded[a]=max(occluded[a],fall*depth*.29f+planted*expf(-.347f*(x*x+z*z)));
            }
    };
    // Later travellers follow the earlier tracks, a little off the centre
    // line. Successive animals cover the same path behind the leader.
    for(int j=0;j<11;j++){
        float sign=g.coin()?1.f:-1.f;
        float bias=g.r(-.79f,.81f),stride=g.r(1.04f,1.57f);
        for(float u=-47+j*7.47f+1.08f;u<77;){
            float s=(route(u+.2f)-route(u-.2f))*2.5f;
            V n=-(f*s+r).unit();
            float carrier=bias*.75f+.252f*sinf(j*2.33f+u*.337f)+sign*g.r(.34f,.477f);
            V step=p(route(u),u)+n.right()*carrier;
            float energy=g.r(.194f,.68f)*smooth(76,44,u)*smooth(-49,-42,u);
            tread(step,n,g.r(.128f,.202f),energy,0);
            if(g.coin(.617f))tread(step-n*g.r(.02f,.247f)+n.right()*g.r(-.092f,.089f),n,.149f,energy*.67f,0);
            sign=-sign;
            u+=stride*g.r(.786f,1.128f)/sqrtf(1+s*s);
        }
    }
    for(auto& a:feet)tread(a.p,a.n,.127f*a.size,.82f,.895f);
    vector<unsigned char> packed(nx*ny*2);
    V sun=sunDir();
    for(int y=1;y<ny-1;y++)for(int x=1;x<nx-1;x++){
        int i=y*nx+x;
        float d=(height[i+1]-height[i-1])*sun.dot(f)+(height[i+nx]-height[i-nx])*sun.dot(r);
        packed[i*2]=byte(.5f-d*.493f);
        packed[i*2+1]=byte(occluded[i]);
    }
    for(int i=0;i<nx*ny;i++)if(i<nx||i>=nx*(ny-1)||i%nx==0||i%nx==nx-1)packed[i*2]=128;
    std::ofstream out(file,std::ios::binary);out.write((char*)packed.data(),packed.size());
    if(!out||feet.size()!=44)throw std::runtime_error("Caravan track field");
}
}
