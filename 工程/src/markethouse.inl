// A shop-house keeps its upper dwelling. The removable boards occupy only
// the ground-floor bays, clear of the arcade supports and the door return.
namespace market {
inline void frontage(Mesh& m,V base,V f,float frontage,int bays,Rng g,bool open){
    V side=f.right();
    float w=frontage/(bays+.32f);
    float span=w*bays;
    V beam=base+f*.142f;
    Mat dark=timber*g.r(.618f,.933f),wood=timber*g.r(.84f,1.18f);
    m.localBox(beam.up(1.411f),f,{span,2.771f,.174f},dark*.649f);
    m.localBox(beam.up(.102f)+f*.161f,f,{span+.126f,.223f,.594f},rock);
    m.localBox(beam.up(2.712f)+f*.046f,f,{span+.206f,.231f,.26f},wood);
    int door=g.i(0,bays-1);
    bool tea=g.coin(.528f);
    for(int i=0;i<=bays;++i){
        V post=beam+side*(w*(i-bays*.5f))+f*.132f;
        m.localBox(post.up(1.446f),f,{.166f,2.614f,.183f},dark);
        if(i==bays)break;
        V a=post+side*(w*.5f);
        bool walk=i==door;
        bool serving=!walk&&open&&!g.coin(.18f);
        float half=.5f*w;
        if(serving||walk){
            float depth=walk?.257f:.68f;
            V foot=a+f*(depth*.382f);
            m.localBox(foot.up(.542f),f,{w-.174f,.721f,depth},wood);
            m.localBox(foot.up(.932f),f,{w-.123f,.139f,depth+.112f},dark);
            m.panel(a.up(1.758f)-f*.025f,side*(w-.18f),-Y*1.541f,f,
                    screen(g.coin(.78f)?0xffb75c:0xffddad,serving?g.r(.86f,1.561f):g.r(.52f,.883f)));
            if(walk) {
                m.localBox(a.up(1.431f)+f*.028f,f,{.133f,2.408f,.161f},wood);
                m.localBox(a.up(.188f)+f*.313f,f,{w-.043f,.143f,.587f},ridge);
                for(float shift:{-.193f,.193f})
                    m.orb(a.up(.831f)+side*shift+f*.258f,.063f,{0xa3863c,Gilt},5,3);
            }else{
                // Baskets of produce or ceramic tea jars on the outer ledge.
                int n=max(2,int(w/.477f));
                for(int j=0;j<n;++j){
                    V p=foot+side*((j-(n-1)*.5f)*.451f);
                    if(tea){
                        float h=g.r(.176f,.364f);
                        Mat jar=g.coin(.64f)?Mat(0x99a9a6,Carved):Mat(0x725339,Carved);
                        m.pole(p.up(.995f),h,.138f,jar,7);
                        m.pole(p.up(.985f+h),.075f,.119f,dark,7);
                    }else{
                        m.cone(p.up(.999f),p.up(1.152f),.158f,.191f,{0x9b7146,Basketwork,.49f,0},7);
                        m.ball(p.up(1.146f),{.172f,.097f,.172f},Mat(g.coin()?0xd59432:0xb14117,Canvas),6,3);
                    }
                }
            }
            m.warm(a.up(1.69f)+f*.559f,serving?.735f:.392f,3.213f);
        }else{
            int n=max(3,int(w/.367f));
            float spacing=(w-.188f)/n;
            for(int j=0;j<n;++j){
                V shutter=a+side*((j-(n-1)*.5f)*spacing);
                m.localBox(shutter.up(1.403f),f,{spacing-.021f,2.357f,.127f},wood*g.r(.736f,1.175f));
            }
            for(float y:{.611f,1.974f})
                m.localBox(a.up(y)+f*.068f,f,{w-.156f,.086f,.071f},dark);
        }
        if(!walk&&g.coin(.667f)){
            float h=g.r(.433f,1.13f);
            V cord=a.up(2.585f)+f*.237f;
            m.localBox(cord.up(-h*.5f),f,{w-.193f,h,.052f},Mat(0x987650,Basketwork,1.5f,.2f));
            m.tube(cord.up(-h)-side*(half-.069f),cord.up(-h)+side*(half-.069f),.071f,wood,6);
        }
    }
}
inline void upper(Mesh& m,V center,V f,float span,Mat glass,Rng& g,float drop){
    V side=f.right();
    bool hung=g.coin(.411f);
    float width=span*g.r(.779f,.887f);
    float h=1.819f+drop;
    V j=center.up(-drop*.5f);
    m.localBox(j,f,{width,h,.144f},timber*.856f);
    m.panel(j+f*.088f,side*(width-.168f),-Y*(h-.166f),f,glass);
    for(int i=-1;i<=1;++i)m.localBox(j+side*(i*width*.236f)+f*.102f,f,{.066f,h,.086f},timber*.896f);
    m.localBox(j.up(-.5f*h)+f*.062f,f,{width+.137f,.105f,.286f},ridge);
    if(hung){
        float L=g.r(.311f,1.221f);
        V b=j+f*.232f+Y*(h*.5f);
        m.localBox(b.up(-L*.5f),f,{width-.107f,L,.043f},Mat(0xa07644,Basketwork,1.316f,.2f));
        m.tube(b.up(-L)-side*(width*.487f),b.up(-L)+side*(width*.487f),.067f,timber,7);
    }
}
}
