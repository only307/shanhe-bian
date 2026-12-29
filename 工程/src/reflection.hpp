#pragma once
// A rotating eye can reuse an immediately preceding reflection, but a
// translation changes parallax. Allow only one frame, with exact rotation,
// a wider frustum and a test of the complete wave footprint on the old image.
struct LookingGlass {
    static constexpr float extent=1.10f;
    Camera cam{};
    V4 phase{};
    u32 number=~0u;
    float time=-1;
    sight::Window captured;
    V4 matrix[3]{};
    static sight::Window extended(sight::Window a){
        sight::Window b;b.clear();
        constexpr int count=sight::Window::Columns;
        constexpr float edge=.5f*(extent-1)/extent;
        for(int j=0;j<count;j++)if(a.lo[j]<=a.hi[j]){
            float x=j/(count*extent)+edge;
            sight::Rect r{x,a.lo[j]/extent+edge,x+1/(count*extent),a.hi[j]/extent+edge};
            b.include(r,.046f,.046f);
        }
        return b;
    }
    void map(const Camera& c,V4 jitter,float aspect){
        float h=tanf(cam.fov*Rad*.5f);
        float w=tanf(c.fov*Rad*.5f);
        auto warp=[&](float x,float y){
            V ray=c.front()+c.right()*((2*x-1-jitter.x)*w*aspect)+c.up()*((1-2*y-jitter.y)*w);
            float z=ray.dot(cam.front());
            return V{.5f*(ray.dot(cam.right())/(h*aspect)+z*(1+phase.x)),
                     .5f*(-ray.dot(cam.up())/h+z*(1-phase.y)),z};
        };
        V p=warp(0,0),u=warp(1,0)-p,v=warp(0,1)-p;
        matrix[0]={u.x,v.x,p.x,0};matrix[1]={u.y,v.y,p.y,0};matrix[2]={u.z,v.z,p.z,1};
    }
    bool contains(const sight::Window& w)const{
        constexpr int n=sight::Window::Columns;
        auto eval=[](V4 a,float x,float y){return x*a.x+y*a.y+a.z;};
        for(int j=0;j<n;j++)if(w.lo[j]<=w.hi[j]){
            sight::Rect r;
            for(float x:{float(j)/n,float(j+1)/n})for(float y:{w.lo[j],w.hi[j]}){
                float z=eval(matrix[2],x,y);if(z<.5f)return false;
                r.include(eval(matrix[0],x,y)/z,eval(matrix[1],x,y)/z);
            }
            // Projective images of convex rectangles stay convex when all
            // four vertices have positive z. Test a guarded bounding box.
            if(r.left<.004f||r.top<.005f||r.right>.996f||r.bottom>.995f)return false;
            for(int i=int((r.left-.002f)*n);i<=int((r.right+.002f)*n);i++)
                if(captured.lo[i]>.0001f+r.top||captured.hi[i]+.0001f<r.bottom)return false;
        }
        return true;
    }
};

