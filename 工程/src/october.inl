// Surveyed late October hues. Use the greenness of the same point to
// choose taller evergreen clusters, looser leaves and stunted scrub.
// Sample the obstructed portion of the evening sky around the sun.
// Even where the direct beam is hidden the crest still receives skylight.
inline V skylight(const World& w,V c,V p,float h){
    float block=0,normal=0;
    for(int j=-2;j<=2;j++){
        V ray=dir(SunYaw+j*29);
        float weight=3.f-fabsf((float)j);
        float ridge=-1;
        for(float d:{5.f,11.f,17.f,26.f,38.f,51.f,71.f,97.f,126.f,173.f,218.f,269.f,328.f,394.f})
            ridge=max(ridge,(w.height(p+ray*d)-p.y-h*.764f)/d);
        block+=smooth(.094f,1.181f,ridge)*weight;
        normal+=weight;
    }
    block/=normal;
    float shelter=smooth(.123f,.798f,block);
    float crown=smooth(.291f,.039f,block);
    V tint=mix(V{.914f,.947f,.981f},V{.546f,.677f,.813f},shelter);
    return c*(tint+V{.134f,.059f,.044f}*crown);
}
inline V pigment(V field,float p,Rng& rng){
    float fall=smooth(.391f,.698f,field.z+p*.061f+rng.r(-.076f,.095f));
    float straw=smooth(.734f,.476f,field.z-.184f*p+rng.r(-.088f,.097f));
    V leaves=forestColor(fall,straw,rng);
    return mix(leaves,leaves*V{1.116f,.981f,.894f},fall);
}
template<typename Contact> void hillside(Mesh& m,const World& w,Contact& contact){
    int canopy=0,small=0;
    for(int j=0;j<11;j++)for(int i=0;i<4;i++){
        Rng g(3183661+11663*(i+j*4));
        m.batch(Leaves);
        for(int k=0;k<1110;k++){
            float x=80*(i+g.r())-64,z=-96*(j+g.r())-496;
            V a=w.on({x,0,z});
            float weight=World::shoulder(a)*smooth(12,36,a.y);
            if(weight<.002f||reserved(w,a))continue;
            V feature=w.fall(a);
            float slope=w.norm(a).y;
            float shoots=noise(21+x*.071f,z*.051f+11);
            float moss=smooth(.21f,.617f,slope+.183f*shoots);
            float belt=.204f+.551f*feature.y+.103f*moss+.41f*shoots;
            if(!g.coin(weight*belt))continue;
            bool understory=g.coin(.649f+.157f*(1-moss));
            bool pine=!understory&&g.coin((.411f+.38f*feature.y)*smooth(.566f,.217f,feature.z));
            float gap=smooth(-716,-1283,z);
            float h=(1+.31f*gap)*(.67f+.44f*moss)*g.r(6.9f,12.34f);
            h*=.86f+.27f*feature.y;
            if(understory)h*=g.r(.431f,.764f);
            float yaw=atan2f(-a.x,-a.z)/Rad+g.r(-8.f,8.f);
            float width=g.r(.84f,1.39f)*(understory?1.287f:.993f);
            float tilt=g.r(-.082f,.082f);
            int kind=pine?g.i(0,1):(g.coin(.447f)?5:(g.coin(.372f)?3:(g.coin(.683f)?6:4)));
            V c=pine?mix(rgb(0x324738),rgb(0x657747),g.r()):pigment(feature,shoots,g);
            c=skylight(w,c,a,h);
            if(understory){
                wood::scrub(m,kind,a.up(-.134f*h),h,c*g.r(.846f,1.156f),width,yaw,g.i(0,1),tilt);
                small++;
            }else{
                wood::grow(m,kind,a.up(-.061f*h),h,c*g.r(1.06f,1.286f),width,yaw,g.i(0,1),tilt);
                canopy++;
            }
            contact(a,h*(pine?.47f:.62f)+.52f,.38f);
        }
    }
    m.batch();
    printf("October canopy %d, thickets %d\n",canopy,small);
}
