// Exercise the game's event handlers and real D3D11 presenter. Do not inject key
// events into the OS or acquire a foreground mouse or keyboard during the test.
int checkControls(int w,int h){
    App a;a.open(w,h,true);
    Renderer r;r.init(a.window,w,h);
    Walker p;
    std::ofstream out(records()/L"build"/L"controls.txt");
    int faults=0;
    auto verify=[&](bool ok,const char* text){out<<(ok?"PASS ":"FAIL ")<<text<<'\n'<<std::flush;faults+=!ok;};
    auto key=[&](int n,bool press=true){a.event(a.window,press?WM_KEYDOWN:WM_KEYUP,n,0);};
    auto advance=[&](int count){for(int i=0;i<count;i++)a.control(p,r.collider,.01f);};
    auto release=[&](int k){key(k,false);advance(70);};
    a.event(a.window,WM_SETFOCUS,0,0);
    verify(a.grab&&a.active,"focus enters control mode");
    key('W');advance(100);release('W');
    float walk=p.p.y-Start;
    verify(walk>2.31f&&walk<2.57f,"W forward");
    key('S');advance(100);release('S');
    verify(fabsf(p.p.y-Start)<.012f,"S reverse");
    key('A');advance(40);release('A');verify(p.p.x<-.783f,"A left");
    key('D');advance(40);release('D');verify(fabsf(p.p.x-.14f)<.012f,"D right");
    key(VK_SHIFT);key('W');advance(100);release('W');release(VK_SHIFT);
    verify(p.p.y-Start>6.2f,"Shift acceleration");
    float before=p.p.y;
    key(VK_CONTROL);key('W');advance(100);release('W');release(VK_CONTROL);
    verify(p.p.y-before>1.06f&&p.p.y-before<1.3f,"Ctrl slow walk");
    RAWMOUSE mouse{};mouse.lLastX=8010;mouse.lLastY=140;
    a.processMouse(mouse);advance(1);
    verify(fabsf(p.yaw-.45f)<.01f&&p.pitch< -3.8f&&a.mx==0&&a.my==0,"raw relative packet, yaw wraps, vertical look");
    mouse.usFlags=MOUSE_MOVE_ABSOLUTE;mouse.lLastX=30001;mouse.lLastY=29860;
    a.processMouse(mouse);advance(1);mouse.lLastX+=2200;mouse.lLastY-=4100;
    a.processMouse(mouse);advance(1);verify(p.yaw>1&&p.pitch>-.43f,"absolute mouse delta");
    float normal=a.degreesPerCount();
    auto rotate=[&](){
        RAWMOUSE probe{};probe.lLastX=100;float old=p.yaw;
        a.processMouse(probe);advance(1);return remainderf(p.yaw-old,360.f);
    };
    key(VK_OEM_MINUS);release(VK_OEM_MINUS);
    verify(rotate()>2.8f&&rotate()<3.37f,"reduced mouse gain");
    key(VK_ADD);release(VK_ADD);
    for(int i=0;i<7;i++){key(VK_OEM_PLUS);release(VK_OEM_PLUS);}
    verify(a.sensitivityStep==4&&fabsf(rotate()-18)<.01f,"increased mouse gain and limit");
    key('0');release('0');verify(a.degreesPerCount()==normal&&fabsf(rotate()-4.5f)<.02f,"reset mouse gain");
    p.yaw=13;
    key(VK_UP);key(VK_LEFT);advance(210);release(VK_UP);release(VK_LEFT);
    verify(p.pitch>85.99f&&fabsf(p.yaw)>50,"arrow keys, upper limit");
    key(VK_DOWN);advance(321);release(VK_DOWN);verify(p.pitch< -85.99f,"lower limit");
    a.event(a.window,WM_RBUTTONDOWN,0,0);advance(75);verify(p.fov<31.1f,"right mouse magnification");
    a.event(a.window,WM_RBUTTONUP,0,0);advance(75);verify(p.fov>61.9f,"right mouse release");
    key('Z');advance(95);verify(p.fov<31.1f,"Z magnification");release('Z');
    p.yaw=0;p.pitch=0;
    key(VK_CONTROL);key(VK_RIGHT);advance(100);
    verify(p.yaw>6.51f&&p.yaw<6.89f,"slow turn gently accelerates");
    float yaw=p.yaw;key(VK_CONTROL,false);advance(5000);
    verify(fabsf(remainderf(p.yaw-yaw,360.f))<.076f,"fifty-second panorama, no boost on Ctrl release");
    key(VK_RIGHT,false);yaw=p.yaw;advance(50);
    verify(fabsf(p.yaw-yaw)<.0001f&&!a.fine,"arrows stop without drift");
    key('Z');advance(75);key(VK_CONTROL);key(VK_LEFT);key(VK_UP);advance(100);
    verify(yaw-p.yaw>3.28f&&yaw-p.yaw<3.79f&&p.pitch>2.4f&&p.pitch<2.86f,"zoom adjusts angular pace");
    key(VK_UP,false);key(VK_LEFT,false);key(VK_CONTROL,false);release('Z');
    key('W');key(VK_TAB);V2 prev=p.p;advance(10);verify(!a.grab&&(p.p-prev).len()==0,"Tab pauses input");
    a.event(a.window,WM_LBUTTONDOWN,0,0);verify(a.grab&&!a.held['W'],"left-click return, held key cleared");
    key('M');verify(a.muted,"M toggles sound");a.event(a.window,WM_KEYDOWN,'M',1LL<<30);
    verify(a.muted,"no repeat on held M");release('M');key('M');release('M');
    key('S');a.event(a.window,WM_KILLFOCUS,0,0);advance(100);
    verify(!a.grab&&!a.active&&!a.held['S']&&(p.p-prev).len()<.001f,"loss of focus releases input");
    a.event(a.window,WM_SETFOCUS,0,0);
    verify(a.active&&a.grab&&!a.held['S'],"focus recovery");
    p=Walker{};
    key(VK_SHIFT);key('W');advance(90);
    prev=p.p;
    a.event(a.window,WM_KILLFOCUS,0,0);advance(30);
    a.event(a.window,WM_SETFOCUS,0,0);advance(30);
    verify((p.p-prev).len()<.0001f&&p.velocity.len()==0&&p.weight==0,"no drift on returning to a paused run");
    key('D');advance(12);key(VK_TAB);prev=p.p;advance(20);
    a.event(a.window,WM_LBUTTONDOWN,0,0);advance(30);
    verify((p.p-prev).len()<.0001f&&!a.held['D'],"no drift on returning from Tab while strafing");
    verify(!ImmGetContext(a.window),"game client has no IME composition context");
    p=Walker{};
    key(VK_SHIFT);key('W');advance(4500);release('W');release(VK_SHIFT);
    verify(p.p.y>2.32f&&p.p.len()<Collider::circle+.001f&&footY(p.p.x,p.p.y)>57,"run to far rim through movement handler");
    key('S');advance(12);release('S');verify(p.p.y<2.23f,"back off rim");
    key('A');advance(6);release('A');
    RAWMOUSE turn{};turn.lLastX=4000;a.processMouse(turn);advance(1);
    verify(fabsf(p.yaw)>179.96f&&p.fov<55.3f,"same 180 degree mouse turn at the summit");
    key(VK_SHIFT);key('W');advance(4180);release('W');release(VK_SHIFT);
    verify(p.p.y< -229&&p.p.y>=StreetEnd-.001f,"turn back and descend via same handlers");
    // Test the optional one-turn camera both across the yaw wrap and
    // during interruptions. Only the player can initiate this operation.
    p=Walker{};p.p={};p.yaw=174.88f;p.pitch=2.26f;p.fov=55.2f;
    key(VK_SPACE);key(VK_SPACE,false);
    advance(50);
    float angle=p.yaw;
    verify(a.revolve&&angle>174.88f&&angle<176.1f,"Space starts gently");
    advance(2450);
    verify(fabsf(p.yaw+5.12f)<.009f&&p.p.len()==0&&p.pitch==2.26f,"Space at midpoint, same pitch, stationary");
    advance(2502);
    verify(!a.revolve&&fabsf(p.yaw-174.88f)<.0002f,"one exact 360 degree turn and stop");
    key(VK_SPACE);advance(140);a.event(a.window,WM_KEYDOWN,VK_SPACE,1LL<<30);advance(40);
    verify(a.revolve,"holding Space does not toggle repeatedly");
    key(VK_SPACE,false);key(VK_SPACE);yaw=p.yaw;release(VK_SPACE);
    verify(!a.revolve&&p.yaw==yaw,"second Space stops immediately");
    key(VK_SPACE);release(VK_SPACE);
    verify(fabsf(rotate()-4.5f)<.008f&&!a.revolve,"mouse takes over a turn on first packet");
    key(VK_SPACE);release(VK_SPACE);key(VK_DOWN);advance(1);release(VK_DOWN);
    verify(!a.revolve&&p.pitch<2.26f,"arrow stops a turn");
    key(VK_SPACE);release(VK_SPACE);key('A');advance(5);release('A');
    verify(!a.revolve&&p.p.len()>.03f,"walking takes over a turn");
    key(VK_SPACE);release(VK_SPACE);key(VK_TAB);release(VK_TAB);key(VK_SPACE);release(VK_SPACE);
    a.event(a.window,WM_LBUTTONDOWN,0,0);
    verify(a.grab&&!a.revolve,"Tab cancels Space and prevents a hidden start");
    key(VK_SPACE);release(VK_SPACE);
    a.event(a.window,WM_KILLFOCUS,0,0);a.event(a.window,WM_SETFOCUS,0,0);
    verify(!a.revolve&&a.grab,"focus changes do not restart a turn");
    p=Walker{};p.p={};p.fov=55.2f;p.yaw=-127.44f;
    key('Z');advance(96);key(VK_SPACE);key(VK_SPACE,false);
    advance(5000);verify(a.revolve&&p.yaw>51&&p.yaw<76,"optional turn slows while magnified");
    key('Z',false);
    double rotation=0,pace=0;
    for(int i=0;i<2000&&a.revolve;i++){
        float old=p.yaw,dt=i%3==0?.041f:i%3==1?.0176f:.0274f;
        a.control(p,r.collider,dt);
        double delta=std::remainder(double(p.yaw-old),360.);
        rotation+=delta;pace=max(pace,delta/dt);
    }
    verify(!a.revolve&&fabsf(p.yaw+127.44f)<.0002f&&rotation>159&&pace<7.42,
           "zoom release and unequal frame intervals preserve turn limit");
    p=Walker{};
    RECT rect,client;GetWindowRect(a.window,&rect);
    r.render(p.camera(),0);r.present();
    for(int j=0;j<2;j++){
        key(VK_F11);release(VK_F11);a.fit(r);
        r.render(p.camera(),.04f);
        GetClientRect(a.window,&client);
        out<<"client "<<client.right<<" x "<<client.bottom<<", buffer "<<r.paddedW<<" x "<<r.paddedH<<", scene "<<w<<" x "<<h<<'\n';
        double ratio=double(client.right)/client.bottom;
        verify(fabs(ratio-double(r.paddedW)/r.paddedH)<.004&&a.fullScreen==(j==0),"client/backbuffer aspect ratio");
        if(j==0){
            Tex bb;DX(r.swap->GetBuffer(0,IID_PPV_ARGS(&bb)));
            D3D11_TEXTURE2D_DESC d{};bb->GetDesc(&d);
            d.Usage=D3D11_USAGE_STAGING;d.BindFlags=0;d.CPUAccessFlags=D3D11_CPU_ACCESS_READ;d.MiscFlags=0;
            Tex read;DX(r.dev->CreateTexture2D(&d,nullptr,&read));r.ctx->CopyResource(read.Get(),bb.Get());
            D3D11_MAPPED_SUBRESOURCE info{};DX(r.ctx->Map(read.Get(),0,D3D11_MAP_READ,0,&info));
            int paddingError=0,light=0;
            for(u32 y=0;y<d.Height;y+=7)for(u32 x=0;x<d.Width;x+=7){
                auto* data=(u8*)info.pData+y*info.RowPitch+x*4;
                int channel=data[0]+data[1]+data[2];
                if(x-(d.Width-w)/2>=unsigned(w)||y-(d.Height-h)/2>=unsigned(h))paddingError+=channel!=0;
                else light+=channel>10;
            }
            r.ctx->Unmap(read.Get(),0);
            verify(!paddingError&&light>w*h/104,"letterboxing, lit scene pixels");
        }
        r.present();
    }
    RECT restored;GetWindowRect(a.window,&restored);
    verify(EqualRect(&rect,&restored)&&a.grab,"F11 restores size, position and input");
    key(VK_ESCAPE);verify(a.quit&&!a.grab,"Escape exit");
    a.quit=false;a.event(a.window,WM_CLOSE,0,0);
    verify(a.quit&&!a.grab,"window close");
    out<<"failures "<<faults<<'\n';
    return faults?1:0;
}
