// Tangential coordinate along the lakeside tea parcels. Pitch and roll are
// computed from the same triangulated ground as the underlying woodland.
namespace tea {
inline const V backward=dir(-116),across=backward.right();
inline V site(float u,float d){return backward*d+across*u;}
struct Plot{
    float u,d,w,b,skew,period,offset;
    u32 hue;
    float inside(float x,float z)const{
        float s=(x-u)/w,t=(z-d)/b;
        float y=t-s*skew;
        s+=.118f*sinf(z*.075f+offset)+.064f*sinf(x*.133f+z*.116f);
        y+=.151f*sinf(x*.049f+offset)+.043f*sinf(x*.151f);
        return 1.f-sq(s)-sq(y);
    }
    float track(float z)const{return u+w*.26f+skew*(z-d)*.18f+9.14f*sinf(z*.064f+offset)+2.692f*sinf(z*.126f+offset*.736f);}
};
constexpr Plot plots[]={
    {-12,736,74,43,.157f,5.21f,.51f,0x7f9a41},
    {129,724,45,63,.14f,5.53f,2.4f,0x7d9036},
    {-123,635,68,43,-.24f,6.17f,3.61f,0x668638},
    {-58,890,107,43,-.29f,6.71f,4.36f,0x758849},
    {-200,961,85,47,-.3f,6.83f,1.9f,0x829746}
};
inline bool tended(const World& w,V p,float pad=0){
    if(p.y<2.6f||w.norm(p).y<.819f)return false;
    if(p.x> -385||p.x< -988||p.z< -790||p.z> -54)return false;
    float u=p.dot(across),d=p.dot(backward);
    for(auto q:plots)if(fabsf(q.d-d)<107&&fabsf(q.u-u)<124&&q.inside(u,d)>-pad)return true;
    return false;
}
inline float undergrowth(V p){
    if(p.x> -302||p.z>76)return 0;
    float u=p.dot(across),d=p.dot(backward);
    return smooth(424,592,d)*smooth(1400,1086,d)*smooth(442,237,fabsf(u+26));
}
inline void cultivate(Mesh& m,const World& w){
    Rng g(619291);
    u32 start=u32(m.verts.size());
    vector<Tree> buds;
    int rows=0;
    for(auto plot:plots){
        m.batch(NoCast);
        float base=w.height(site(plot.u,plot.d));
        // Solve for one contour at a time. Fold local height into the
        // distance field so adjoining crop banks never cross each other.
        auto field=[&](float u,float d){
            float y=w.height(site(u,d));
            return d-plot.d+.674f*(y-base)-plot.skew*(u-plot.u)*.61f+
                3.68f*sinf(.064f*u+plot.offset)+2.26f*sinf(.043f*u+.019f*d);
        };
        for(int k=-21;k<=21;k++){
            bool next=false;
            auto endBank=[&](bool startCap=false){
                if(!next&&!startCap)return;
                // Roll the hedge's open cross-section back down into the soil.
                u32 start=u32(m.verts.size())-6;
                for(int l=1;l<5;l++){
                    auto& v=m.verts[start+l];
                    v.pos=w.on(v.pos,.12f+max(0.f,v.pos.y-w.height(v.pos))*.364f);
                }
                for(int l=1;l<5;l++)m.id3(start,start+l,start+l+1);
                next=false;
            };
            V hue=rgb(plot.hue)*g.r(.872f,1.178f);
            float trend=g.r(-.17f,.17f),goal=k*plot.period;
            float end=plot.u+1.32f*plot.w;
            for(float u=plot.u-1.32f*plot.w;u<end;u+=1.621f){
                float lo=plot.d-151,hi=plot.d+151;
                for(int j=0;j<14;j++){
                    float d=(lo+hi)*.5f;
                    if(field(u,d)<goal)lo=d;else hi=d;
                }
                float d=(lo+hi)*.5f;
                V root=w.on(site(u,d));
                if(root.y<2.02f||plot.inside(u,d)<.017f+trend*.17f||
                    fabsf(u-plot.track(d))<1.36f||w.norm(root).y<.767f){
                    endBank();continue;
                }
                float wavy=fb(.081f*u,d*.111f,3);
                V c=hue*(.93f+.38f*wavy+g.r(-.103f,.118f));
                float h=1.42f+trend+wavy*.61f+g.r(-.117f,.118f);
                float b=g.r(1.34f,1.62f)+wavy*.21f;
                u32 row=u32(m.verts.size());
                int l=0;
                for(float a:{-1.f,-.8f,-.38f,.32f,.8f,1.f}){
                    float top=a*a;
                    V p=w.on(site(u,d+a*b),(.993f-top)*h-.14f*top);
                    V n=(backward*(a*1.44f)+Y*(1.21f-top)).unit();
                    V col=c*(1.21f-.556f*top);
                    m.vert(p,n,Mat(col,Turf,1),V2{u*.257f,a*.737f+d*.089f},1-.371f*top);
                    if(next&&l){
                        u32 i=row+l; m.id4(i-7,i-1,i,i-6);
                    }
                    ++l;
                }
                if(next&&g.coin(.428f)){
                    V p=w.on(site(u,d+g.r(-.88f,.72f)),.236f);
                    buds.push_back({p,g.r(1.57f,2.02f)+wavy*.57f,c*1.157f,u32(g.i(7,10))});
                }
                if(!next){++rows;endBank(true);}
                next=true;
            }
            endBank();
        }
        // The picking route follows the crown of each bank. The same curve
        // opens gaps in the crop, so paths bend continuously at every row.
        Rng steps(hash(u32(3877*plot.d)));
        float begin=plot.d-plot.b*1.21f;
        float previous=0;
        for(float z=begin;z<=plot.d+plot.b*1.21f;z+=.562f){
            float u=plot.track(z);
            V p=w.on(site(u,z));
            if(plot.inside(u,z)<-.015f||p.y<2.25f||w.norm(p).y<.736f)continue;
            V front=(site(plot.track(z+.1f),z+.1f)-site(plot.track(z-.1f),z-.1f)).unit();
            float dy=std::clamp(fabsf(previous-p.y),.05f,.53f);
            previous=p.y;
            float pale=steps.r(.79f,1.112f);
            V stone=mix(rgb(0x8c663d),rgb(0xc3ae79),smooth(.031f,.28f,dy));
            m.localBox(p.up(.122f-dy*.578f),front,{steps.r(1.28f,1.67f),dy*1.156f+.118f,.714f},Mat(stone*pale,Paving,1.61f));
            if(steps.coin(.124f)){
                V q=p+front.right()*(steps.coin()?1.17f:-1.17f);
                buds.push_back({w.on(q,-.048f),steps.r(.76f,1.66f),rgb(0x657b31),u32(steps.i(7,10))});
            }
        }
    }
    m.batch(Leaves);
    for(auto b:buds)wood::grow(m,int(b.id),b.p,b.h,b.c,g.r(.88f,1.37f),
                                  atan2f(-b.p.x,-b.p.z)/Rad+g.r(-12,12),0,g.r(-.16f,.16f));
    m.batch();
    printf("Tea banks: %d runs, %zu clumps, %zu new vertices\n",rows,buds.size(),m.verts.size()-start);
}
}

