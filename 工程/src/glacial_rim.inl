// In the cold basin the upper banks have dense fir islands. Leave the
// shingle terraces open, with only small shrubs and drifted boulders.
inline float glacialRim(V p){
    return smooth(74,137,p.x)*smooth(436,339,p.x)*smooth(299,383,p.z)
        *smooth(727,583,p.z)*smooth(126,66,p.y);
}
inline void treeline(Mesh& m,const World& w){
    Rng g(428882);
    int thickets=0,stones=0;
    m.batch();
    for(int i=0;i<6421;i++){
        V p=w.on({g.r(89,391),0,g.r(334,592)});
        if(p.y<-.432f||p.y>2.85f)continue;
        float patch=noise(p.x*.0271f,p.z*.039f);
        if(!g.coin((.197f+.48f*smooth(.41f,.73f,patch))*glacialRim(p)))continue;
        float r=g.r(.97f,2.673f)*(g.coin(.113f)?1.87f:.736f);
        if(p.y<-.135f*r)continue;
        outcrop(m,g,w,p,r*.61f,Mat(mix(rgb(0x53605e),rgb(0x907967),g.r()),Scree,4),3,6);
        stones++;
    }
    m.batch(Leaves);
    // Taper each copse towards the lowlands. Only a few deciduous groups
    // are ochre, their placement correlated at the scale of a small ravine.
    for(int j=0;j<128;j++)for(int i=0;i<116;i++){
        V p=w.on({(i+g.r())*2.952f+87,0,(j+g.r())*2.78f+330});
        if(p.y<.24f||p.y>108)continue;
        float rim=glacialRim(p);
        if(rim<.02f)continue;
        float stand=fb(.021f*p.x,.029f*p.z,4)+.536f*fb(.084f*p.x,.055f*p.z,3);
        float reach=smooth(.19f,3.46f,p.y);
        float density=(.8f-.291f*smooth(21,65,p.y))*(.143f+.851f*smooth(-.17f,.39f,stand));
        if(!g.coin(density*rim*smooth(.147f,.872f,w.norm(p).y)))continue;
        float yaw=atan2f(-p.x,-p.z)/Rad+g.r(-13,13);
        bool bank=g.coin(1-.866f*reach);
        float autumn=fb(p.z*.024f+1.22f,p.x*.018f+8.6f,3);
        bool amber=g.coin(smooth(.177f,.45f,autumn)*.626f);
        float height=g.r(5.93f,16.762f)*(.8f+.61f*reach*sat(stand));
        V leaf=mix(rgb(0x335540),rgb(0x6b804b),g.r());
        V gold=mix(rgb(0xc67134),rgb(0xb59d49),g.r());
        if(bank){
            wood::grow(m,g.i(7,11),p.up(-.21f),g.r(1.23f,3.886f),amber?gold:leaf,g.r(.831f,1.316f),yaw,0,g.r(-.17f,.17f));
        }else if(amber){
            wood::grow(m,g.i(3,5),p.up(-.343f),height*.813f,gold,g.r(.796f,1.131f),yaw,0,g.r(-.132f,.127f));
        }else{
            V fir=mix(rgb(0x103532),rgb(0x52724f),g.r());
            int variety=g.coin(.77f)?0:1;
            wood::grow(m,variety,p.up(-.32f),height,fir*1.14f,g.r(.811f,1.441f),yaw,0,g.r(-.096f,.082f));
            if(g.coin(.421f))wood::grow(m,0,p.up(-.24f),height*g.r(.67f,.88f),fir,g.r(.897f,1.63f),yaw+16,1,g.r(-.142f,.091f));
        }
        thickets++;
    }
    m.batch();
    printf("Ice lake: %d thickets, %d stones\n",thickets,stones);
}
