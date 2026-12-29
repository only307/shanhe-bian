// The profile is built up on the terraced facade, with the heaviest
// roof over the centre and lower lanterns on the wings. All lengths in metres.
const Mat tileGold(0xeaa646,GildedTile,1.4f), ochre(0xb35922,Limewash,3.21f),
    port(0x872820,OldTimber,2.3f),band(0x571c19,OldTimber,1.72f),lime(0xffebd4,Limewash,3.9f);
inline void jewel(Mesh& m,V p,float s,bool broad=false){
    const Mat dark(0x9d501b,Gilt,1,.31f);
    float w=broad?.47f:.32f;
    m.pole(p,.22f*s,w*s,dark,8);
    m.pole(p.up(.16f*s),.17f*s,w*1.26f*s,gilt,10);
    m.cone(p.up(.32f*s),p.up(.66f*s),w*s,.43f*w*s,gilt,10);
    m.orb(p.up(.87f*s),w*s,gilt,10,6);
    m.pole(p.up(.98f*s),.25f*s,.74f*w*s,dark,8);
    m.pole(p.up(1.17f*s),.21f*s,w*1.1f*s,gilt,10);
    m.cone(p.up(1.33f*s),p.up(1.83f*s),.63f*w*s,.039f*s,gilt,9);
}
inline void frieze(Mesh& m,V p,V f,float width,float h,bool warm){
    V r=f.right();
    m.localBox(p-f*.731f,f,{width,h,1.993f},band);
    for(float v:{-.41f,.41f})
        m.localBox(p.up(h*v)+f*.16f,f,{width+.133f,.117f,.44f},v<0?lime:umber);
    m.localBox(p.up(h*.54f)+f*.107f,f,{width+.308f,.14f,.691f},gilt);
    int n=max(2,int(width*.917f));
    for(int j=0;j<n;j++){
        V here=p+r*(((j+.5f)/n-.5f)*width)+f*.311f;
        if(warm&&j%3!=2)m.panel(here,r*.33f,-Y*(h*.36f),f,lamp(0xffb35b,1.53f));
        else m.localBox(here,f,{.217f,h*.44f,.218f},j%2?gilt:ochre);
    }
}
inline void copperRoof(Mesh& m,V base,V f,float w,float d,float h,float column=1.66f){
    float s=w/10;
    V r=f.right(),e=base.up(column);
    m.localBox(base.up(.5f*column-.887f),f,{w*.777f,column+1.847f,d*.771f},port);
    m.localBox(base.up(-.43f),f,{w*.868f,1.449f,d*.857f},ochre);
    m.localBox(base.up(.092f),f,{w*.91f,.36f,d*.89f},band);
    for(V a:{f,r,-r}){
        bool face=f.dot(a)>.7f;
        float width=(face?w:d)*.782f;
        V q=base+a*(face?d*.388f:w*.393f),v=a.right();
        int n=max(3,int(width/.863f));
        for(int j=0;j<n;++j){
            V t=q+v*(width*((j+.5f)/n-.5f));
            m.panel(t.up(column*.49f)+a*.054f,v*(.944f*width/n),-Y*(column*.67f),a,
                j%4?lamp(j%3?0xffa442:0xffce74,.76f+.297f*(j%3)):umber);
            m.localBox(t+v*(.5f*width/n)+a*.105f+Y*(column*.521f),a,{.136f,column,.183f},j%3?port:gilt);
        }
        frieze(m,q.up(column-.186f)+a*.235f,a,width+.11f,column*.313f,true);
    }
    heritage::roof(m,e,f,w,d,h,tileGold,true,w*.207f);
    m.localBox(e.up(h+.092f),f,{w*.472f,.236f*s,.362f*s},tileGold);
    for(float k:{-1.f,1.f}){
        V a=e.up(h)+r*(k*.218f*w);
        jewel(m,a,.666f*s);
        m.tube(a,a+r*(k*.551f*s)+Y*(.558f*s),.126f*s,gilt,6,false);
        for(float sign:{-1.f,1.f}){
            V b=e+r*(k*.5f*w)+f*(sign*.5f*d)+Y*(h*.277f);
            m.tube(b,b+r*(k*.26f*s)+Y*(.813f*s),.113f*s,gilt,7,false);
            m.orb(b.up(-.499f*s),.118f*s,gilt,7,4);
            m.pole(b.up(-.491f*s),.477f*s,.034f*s,umber,5);
        }
    }
    jewel(m,e.up(h+.123f*s),1.17f*s,true);
}
