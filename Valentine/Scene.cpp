// SPDX-License-Identifier: Apache-2.0
#include "Scene.h"
#include <algorithm>
#include <cmath>
#include <new>

namespace demo {
namespace {
constexpr float tau=6.283185307f;
int sat(int n) { return std::max(0,std::min(255,n)); }
uint16_t rgb(int r,int g,int b) {
    return uint16_t((sat(r)>>3)<<11 | (sat(g)>>2)<<5 | (sat(b)>>3));
}
uint16_t blend(uint16_t a,uint16_t b,int t) {
    t=sat(t);
    int s=256-t;
    return uint16_t((((a&0xf800)*s+(b&0xf800)*t)>>8 & 0xf800) |
                    (((a&31)*s+(b&31)*t)>>8 & 31) |
                    (((a&0x07e0)*s+(b&0x07e0)*t)>>8 & 0x07e0));
}
const uint16_t ink=rgb(12,7,26),gold=rgb(255,188,55);
const uint16_t red=rgb(227,35,69),wine=rgb(147,19,58),ice=rgb(166,213,248),white=0xffff;
}
bool Scene::begin(int w,int h) {
    if (w<160 || w>480 || h<90 || h>270) return false;
    pixels_.reset(new(std::nothrow) uint16_t[W*H]);
    if (!pixels_) return false;
    w_=w; h_=h; carry_=tick_=0; gx_=gy_=0; paused_=false; theme_=burst_=0;
    draw();
    return true;
}
void Scene::tilt(float x,float y) {
    if (paused_) return;
    gx_=std::max(-1.f,std::min(1.f,x*config::TiltGain));
    gy_=std::max(-1.f,std::min(1.f,y*config::TiltGain));
}
void Scene::action() { if (!paused_) burst_=112; }
void Scene::update(uint32_t dt) {
    if (!paused_) {
        // A full cycle clears any manual burst.
        if (dt>=8000) burst_=0;
        carry_+=dt%8000;
        while (carry_>=25) {
            carry_-=25;
            tick_=(tick_+1)%320;
            if (burst_) --burst_;
        }
    }
    if (pixels_) draw();
}
void Scene::composeRows(int y,int count,uint16_t* out,bool swap) const {
    if (!out || !pixels_ || y<0 || y>=h_ || count<1 || count>h_-y) return;
    for (int j=y;j<y+count;j++) {
        const auto* row=pixels_.get()+(j*H/h_)*W;
        for (int i=0;i<w_;i++) {
            uint16_t c=row[i*W/w_];
            *out++=swap?uint16_t((c<<8)|(c>>8)):c;
        }
    }
}
void Scene::dot(int x,int y,uint16_t c) {
    if (unsigned(x)<W && unsigned(y)<H) pixels_[y*W+x]=c;
}
void Scene::box(int x,int y,int w,int h,uint16_t c) {
    int a=std::max(0,x),b=std::min(W+0,x+w);
    if (a>=b) return;
    for (int j=std::max(0,y);j<std::min(H+0,y+h);j++)
        std::fill(pixels_.get()+j*W+a,pixels_.get()+j*W+b,c);
}
void Scene::line(int x,int y,int u,int v,uint16_t c,int width) {
    int n=std::max(1,std::max(std::abs(x-u),std::abs(y-v)));
    for (int i=0;i<=n;i++) box(x+(u-x)*i/n-width/2,y+(v-y)*i/n-width/2,width,width,c);
}
void Scene::oval(int x,int y,int rx,int ry,uint16_t c) {
    for (int j=-ry;j<=ry;j++) {
        int r=int(rx*std::sqrt(1.f-float(j*j)/(ry*ry))+.4f);
        box(x-r,y+j,2*r+1,1,c);
    }
}

// Two round lobes and a tapered lower section share the same centre.
void Scene::heart(int x,int y,int size,uint16_t color) {
    int r=std::max(1,size/2);
    oval(x-r,y-r/2,r,r,color);
    oval(x+r,y-r/2,r,r,color);
    box(x-1,y-r/2,3,r/2+1,color);
    for (int j=0;j<size;j++) {
        int w=(size-j)*9/10;
        box(x-w,y+j,2*w+1,1,color);
    }
    if (size>5) oval(x-r-1,y-r,r/3,1,white);
}

void Scene::kitten(int x,int y,int side,float p,float close) {
    const uint16_t cocoa=rgb(81,43,65),blush=rgb(255,132,147);
    const uint16_t fur=side<0?rgb(255,209,135):rgb(204,214,249);
    const uint16_t stripe=side<0?rgb(230,128,63):rgb(124,130,194);
    const uint16_t cream=rgb(255,245,225);
    oval(x,114,30,5,rgb(198,107,139));
    int tip=int(6*std::sin(p*3+side));
    // Follow a quadratic curve from the haunch to the tail tip.
    for (int i=0;i<=26;i++) {
        float t=i/26.f;
        int u=x+side*int(14+47*t-24*t*t);
        int v=y+33+int(10*t-(38-tip)*t*t);
        oval(u,v,5,5,i>22?cream:i/5%2?stripe:fur);
    }
    oval(x,y+21,21,21,stripe);
    oval(x,y+20,20,20,fur);
    oval(x,y+24,13,16,cream);
    for (int d:{-1,1}) {
        oval(x+d*13,y+37,8,5,stripe);
        oval(x+d*13,y+36,8,5,cream);
        line(x+d*13,y+38,x+d*13,y+40,blush);
    }
    uint16_t scarf=side<0?red:rgb(88,97,186);
    oval(x,y+16,20,6,scarf);
    heart(x,y+20,4,gold);
    for (int d:{-1,1}) {
        int center=x+d*19;
        for (int j=0;j<21;j++) {
            int w=1+j*2/3;
            int u=center+d*(4-j/3);
            box(u-w,y-28+j,w*2+1,1,fur);
            if (j>=5) box(u-w/2,y-28+j,w+1,1,blush);
        }
    }
    oval(x,y,27,21,fur);
    oval(x,y+6,25,15,fur);
    for (int j=-1;j<=1;j++) {
        int len=j?4:6;
        oval(x+7*j,y-20+len/2,2,len/2+1,stripe);
    }
    // Both faces look towards the other kitten.
    int face=x-side*3;
    for (int d:{-1,1}) {
        int eye=face+d*10;
        if (close>.94f || (tick_+side*9)%143==0) {
            for (int j=-4;j<=4;j++) box(eye+j,y-3+j*j/5,1,2,cocoa);
        } else {
            oval(eye,y-1,4,5,cocoa);
            oval(eye-1,y-3,1,1,white); dot(eye+1,y+1,white);
        }
        oval(face+d*16,y+6,5,2,blush);
        for (int k:{-1,1}) line(x+d*21,y+5+k*2,x+d*(d==-side && close>.9f?25:30),y+5+k*4,cocoa);
        oval(face+d*4,y+6,5,4,cream);
        for (int j=0;j<=6;j++) dot(face+d*j,y+7-(j-3)*(j-3)/4,cocoa);
    }
    heart(face,y+4,2,cocoa);
    for (int d:{-1,1}) {
        int u=x+d*14;
        int v=y+24;
        if (d==-side) { u+=d*int(9*close); v-=int(6*close); }
        oval(u,v,6,6,stripe); oval(u,v-1,6,5,cream);
    }
    if (side>0) {
        for (int d:{-1,1}) oval(x+16+5*d,y-16,5,4,red);
        oval(x+16,y-16,3,3,gold);
    }
}

void Scene::draw() {
    float t=tick_/320.f,p=t*tau;
    const uint16_t skies[]={rgb(166,71,135),rgb(90,74,164),rgb(69,163,177)};
    const uint16_t hues[]={rgb(255,186,184),rgb(252,166,210),rgb(255,221,177)};
    uint16_t sky=skies[theme_],hue=hues[theme_];
    for (int y=0;y<H;y++) box(0,y,W,1,blend(sky,hue,y*3));
    for (int i=0;i<5;i++) {
        int x=(i*67+int(t*320))%320-40,y=18+i*19%46;
        for (int j=-1;j<=1;j++) oval(x+13*j,y,15,j?5:10,blend(hue,white,90));
    }
    for (int i=1;i<=29;i++) {
        int x=13*i%240,y=31*i%78;
        int r=std::sin(p*3+i)>.46f?2:0;
        line(x-r,y,x+r,y,white); line(x,y-r,x,y+r,white);
    }
    for (int i=0;i<12;i++) {
        float a=std::fmod(t*(1+i%2)+.379f*i,1.f);
        int x=int(12+216*((i*73)%113)/113+6*std::sin(p+i)+gx_*18*a);
        heart(x,98-int(108*a),3+i%3,blend(hue,white,40+i*15));
    }
    oval(4,120,125,43,blend(sky,hue,129));
    oval(221,116,132,41,blend(sky,hue,152));
    oval(120,137,172,46,rgb(255,207,189));
    // Ease into a nose-to-nose pose, hold, and drift apart.
    float close=std::max(0.f,std::min(1.f,(.78f-std::cos(p))*.93f));
    close=close*close*(3-2*close);
    for (int side:{-1,1}) {
        int x=120+side*int(59-32*close);
        int y=74+int((2+2*(1-close))*std::sin(p*4+side*.4f));
        kitten(x,y,side,p,close);
    }
    int size=10+int(10*close+2*std::sin(p*8));
    int cx=120+int(gx_*6),cy=25+int(gy_*3+2*std::sin(p*2));
    heart(cx,cy+3,size+1,wine);
    heart(cx,cy,size,red);
    heart(cx-2,cy-2,size*3/4,rgb(255,77,111));
    int gift=int(10*std::max(0.f,(close-.6f)*2.5f));
    if (gift>2) {
        heart(120,99,gift,wine);
        heart(120,98,gift-1,red);
    }
    if (burst_) {
        float a=1-burst_/112.f;
        for (int i=0;i<14;i++) {
            float angle=tau*i/14;
            int x=cx+int(113*a*std::cos(angle)),y=cy+int(84*a*std::sin(angle));
            heart(x,y,2+int(4*(1-a)),i%2?white:red);
        }
    }
    for (int i=0;i<19;i++) {
        int x=1+i*13,y=124+i*7%10;
        oval(x-4,y,5,2,rgb(76,157,133)); oval(x+4,y,5,2,rgb(89,180,136));
        uint16_t petal=i%2?white:rgb(249,125,156);
        for (int d:{-1,1}) {
            oval(x+d*3,y-3,3,2,petal); oval(x,y-3+d*3,2,3,petal);
        }
        oval(x,y-3,2,2,gold);
    }
}
}
