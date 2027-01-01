// Procedural tileable PBR textures for Decoy: writes TGA. clang++ -O2 -std=c++17 tex.cpp -o tex
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <string>
#include <thread>
#include <vector>
using namespace std;
typedef float f; struct V{f r,g,b;};
static V operator*(V a,f s){return{a.r*s,a.g*s,a.b*s};} static V operator+(V a,V b){return{a.r+b.r,a.g+b.g,a.b+b.b};}
static V mixv(V a,V b,f t){return{a.r+(b.r-a.r)*t,a.g+(b.g-a.g)*t,a.b+(b.b-a.b)*t};}
static f cl(f x,f a=0,f b=1){return x<a?a:x>b?b:x;} static f ss(f a,f b,f x){x=cl((x-a)/(b-a));return x*x*(3-2*x);} static f mx(f a,f b,f t){return a+(b-a)*t;}
static uint32_t h(uint32_t x,uint32_t y,uint32_t s){uint32_t n=x*374761393u+y*668265263u+s*2246822519u;n=(n^(n>>13))*1274126177u;n^=n>>16;n*=2654435761u;return n^(n>>15);}
static f r01(int x,int y,int s){return (h(x,y,s)&0xffffff)/16777215.f;}
static int wr(int a,int p){a%=p;return a<0?a+p:a;}
static f vn(f x,f y,int p,int s){int i=floorf(x),j=floorf(y);f u=x-i,v=y-j;u=u*u*u*(u*(u*6-15)+10);v=v*v*v*(v*(v*6-15)+10);
 return mx(mx(r01(wr(i,p),wr(j,p),s),r01(wr(i+1,p),wr(j,p),s),u),mx(r01(wr(i,p),wr(j+1,p),s),r01(wr(i+1,p),wr(j+1,p),s),u),v);}
static f fbm(f u,f v,int p,int o,int s,f g=.5f){f a=1,t=0,n=0;for(int i=0;i<o;i++){t+=a*vn(u*p,v*p,p,s+i);n+=a;a*=g;p*=2;}return t/n;}
static f ridge(f u,f v,int p,int o,int s){f a=1,t=0,n=0;for(int i=0;i<o;i++){f q=1-fabsf(2*vn(u*p,v*p,p,s+i)-1);t+=a*q*q;n+=a;a*=.5;p*=2;}return t/n;}
struct W{f d1,d2;int id;}; 
static W wor(f x,f y,int p,int s){int i=floorf(x),j=floorf(y);W w{9,9,0};for(int a=-1;a<2;a++)for(int b=-1;b<2;b++){int cx=wr(i+a,p),cy=wr(j+b,p);f dx=i+a+r01(cx,cy,s)-x,dy=j+b+r01(cx,cy,s+1)-y;f d=sqrtf(dx*dx+dy*dy);if(d<w.d1){w.d2=w.d1;w.d1=d;w.id=h(cx,cy,s+2)&0xffff;}else if(d<w.d2)w.d2=d;}return w;}
static void tga(string n,int w,int hh,const vector<uint8_t>&p,int ch){FILE*o=fopen(n.c_str(),"wb");uint8_t H[18]={0};H[2]=2;H[12]=w&255;H[13]=w>>8;H[14]=hh&255;H[15]=hh>>8;H[16]=ch*8;H[17]=0x20|(ch==4?8:0);fwrite(H,1,18,o);fwrite(p.data(),1,p.size(),o);fclose(o);}
static uint8_t b8(f x){return (uint8_t)(cl(x)*255+.5f);} static f srgb(f x){return powf(cl(x),1/2.2f);}
struct P{V c;f ht,ro,me,ao;};
string out;
// writes _C (sRGB colour, height in alpha), _N, _M (ao, rough, metal)
static void mat(string n,int R,f bump,function<P(f,f)> fn){vector<P> px(R*R);vector<thread> T;for(int t=0;t<4;t++)T.emplace_back([&,t]{for(int y=t;y<R;y+=4)for(int x=0;x<R;x++)px[y*R+x]=fn((x+.5f)/R,(y+.5f)/R);});for(auto&t:T)t.join();
 vector<uint8_t> C(R*R*4),N(R*R*3),M(R*R*3);
 for(int y=0;y<R;y++)for(int x=0;x<R;x++){int i=y*R+x;P&p=px[i];auto H=[&](int a,int b){return px[wr(b,R)*R+wr(a,R)].ht;};
  C[i*4]=b8(srgb(p.c.b));C[i*4+1]=b8(srgb(p.c.g));C[i*4+2]=b8(srgb(p.c.r));C[i*4+3]=b8(p.ht);
  f dx=(H(x+1,y)-H(x-1,y))*bump*R/1024.f,dy=(H(x,y+1)-H(x,y-1))*bump*R/1024.f;f l=1/sqrtf(dx*dx+dy*dy+1);
  N[i*3]=b8(l*.5f+.5f);N[i*3+1]=b8(-dy*l*.5f+.5f);N[i*3+2]=b8(-dx*l*.5f+.5f);
  f av=(H(x+5,y)+H(x-5,y)+H(x,y+5)+H(x,y-5))*.25f;f ao=p.ao*cl(1-(av-p.ht)*2.5f,.35f,1);
  M[i*3]=b8(p.me);M[i*3+1]=b8(p.ro);M[i*3+2]=b8(ao);}
 tga(out+"/T_"+n+"_C.tga",R,R,C,4);tga(out+"/T_"+n+"_N.tga",R,R,N,3);tga(out+"/T_"+n+"_M.tga",R,R,M,3);printf("%s\n",n.c_str());}
static void rgba(string n,int R,function<void(f,f,f*)> fn){vector<uint8_t> C(R*R*4);vector<thread>T;for(int t=0;t<4;t++)T.emplace_back([&,t]{for(int y=t;y<R;y+=4)for(int x=0;x<R;x++){f q[4]={0,0,0,1};fn((x+.5f)/R,(y+.5f)/R,q);uint8_t*c=&C[(y*R+x)*4];c[2]=b8(q[0]);c[1]=b8(q[1]);c[0]=b8(q[2]);c[3]=b8(q[3]);}});for(auto&t:T)t.join();tga(out+"/T_"+n+".tga",R,R,C,4);printf("%s\n",n.c_str());}
static f crack(f u,f v,int p,int s,f w){f a=u+(fbm(u,v,8,4,s+50)-.5f)*.12f,b=v+(fbm(u,v,8,4,s+60)-.5f)*.12f;W q=wor(a*p,b*p,p,s);return 1-ss(0,w,q.d2-q.d1);}
int main(int c,char**a){out=a[1];
 const int R=1024;
 mat("Brick",R,9,[](f u,f v){int ny=16,nx=6;f y=v*ny;int r=floorf(y);f x=u*nx+(r&1?.5f:0);int cx=floorf(x);f fx=x-cx,fy=y-r;int id=wr(cx,nx);
  f n=fbm(u,v,16,5,3),n2=fbm(u,v,64,3,9);f wob=(n-.5f)*.05f;f ex=min(fx,1-fx)*2.667f+wob,ey=min(fy,1-fy)+wob;f e=ss(.035f,.095f,min(ex,ey));
  f rr=r01(id,r,5),r2=r01(id,r,6);f chip=ss(.62f,.72f,fbm(u+rr,v,24,3,21))*ss(.3f,.0f,min(ex,ey));e*=1-chip*.8f;
  V br=mixv({.16f,.052f,.034f},{.30f,.12f,.075f},rr);if(r2>.86f)br=mixv(br,{.055f,.035f,.032f},.75f);br=br*(.62f+.7f*n);br=br*(.85f+.3f*n2);
  V mo=V{.17f,.155f,.14f}*(.5f+.8f*n2);f soot=ss(.42f,.75f,fbm(u,v,4,5,33));V col=mixv(mo,br,e)*(1-.55f*soot);
  f salt=ss(.66f,.8f,fbm(u,v,6,5,71))*.35f;col=mixv(col,{.32f,.30f,.27f},salt*(.5f+.5f*n2));
  return P{col,.25f+e*.5f+n2*.12f+rr*.06f*e,.72f+.2f*n2-.12f*soot,0,mx(.6f,1,e)};});
 mat("Plaster",R,7,[](f u,f v){f n=fbm(u,v,4,7,2),n2=fbm(u,v,48,4,8),g=fbm(u,v,3,5,40);f peel=ss(.56f,.585f,fbm(u,v,5,7,14));f cr=crack(u,v,5,17,.035f)*.8f;
  V p=mixv({.25f,.235f,.20f},{.34f,.325f,.285f},n)*(.8f+.35f*n2);p=mixv(p,{.10f,.088f,.068f},ss(.45f,.8f,g)*.75f);V base=V{.16f,.15f,.14f}*(.6f+.7f*n2);V col=mixv(p,base,peel)*(1-.7f*cr);
  return P{col,.6f-peel*.22f-cr*.25f+n2*.10f+n*.06f,.78f+.14f*n2,0,1-.4f*cr};});
 mat("Concrete",R,5,[](f u,f v){f n=fbm(u,v,4,7,5),n2=fbm(u,v,96,3,8);W w=wor(u*60,v*60,60,4);f pit=ss(.16f,.06f,w.d1)*(r01(w.id,3,1)>.6f);f cr=crack(u,v,4,27,.022f);f st=ss(.5f,.78f,fbm(u,v,5,5,90));
  V col=mixv({.17f,.168f,.16f},{.28f,.275f,.26f},n)*(.82f+.34f*n2);col=mixv(col,{.07f,.066f,.058f},st*.7f);col=col*(1-.75f*cr)*(1-.5f*pit);
  return P{col,.6f+n2*.10f+n*.10f-cr*.35f-pit*.3f,.75f+.15f*n2-.1f*st,0,1-.5f*cr};});
 mat("Asphalt",R,8,[](f u,f v){W w=wor(u*110,v*110,110,4),q=wor(u*52,v*52,52,44);f st=ss(.52f,.18f,w.d1),s2=ss(.34f,.16f,q.d1);f n=fbm(u,v,4,6,7),n2=fbm(u,v,128,2,8);f cr=crack(u,v,4,12,.03f)*ss(.4f,.6f,fbm(u,v,3,3,80));
  f tone=r01(w.id,1,2);V col=mixv({.018f,.018f,.019f},{.075f+.05f*tone,.074f+.048f*tone,.072f+.045f*tone},st*.8f);col=mixv(col,{.12f,.115f,.105f},s2*.45f*r01(q.id,2,2));col=col*(.6f+.8f*n)*(.9f+.2f*n2);f oil=ss(.62f,.75f,fbm(u,v,3,5,55));col=col*(1-.55f*oil)*(1-.8f*cr);
  f low=ss(.35f,.65f,fbm(u,v,2,4,31));return P{col,.35f+st*.22f+s2*.12f+low*.25f-cr*.4f,.82f-.15f*oil,0,1-.5f*cr};});
 mat("Paving",R,10,[](f u,f v){int nx=4,ny=4;f y=v*ny;int r=floorf(y);f x=u*nx+(r&1?.5f:0);int cx=floorf(x);int id=wr(cx,nx);f fx=x-cx,fy=y-r;f n=fbm(u,v,24,4,3),n2=fbm(u,v,110,2,9);f e=ss(.008f,.030f,min(min(fx,1-fx),min(fy,1-fy))+(n-.5f)*.014f);f t=r01(id,r,4);
  f tilt=((fx-.5f)*(r01(id,r,8)-.5f)+(fy-.5f)*(r01(id,r,9)-.5f))*.18f;f cr=(r01(id,r,14)>.6f)?crack(u,v,8,61,.03f):0;f st=ss(.45f,.75f,fbm(u,v,4,5,22));W g=wor(u*9,v*9,9,77);f gum=ss(.13f,.10f,g.d1)*(r01(g.id,1,1)>.72f);
  V col=mixv({.13f,.128f,.12f},{.215f,.21f,.195f},t)*(.65f+.6f*n)*(.85f+.3f*n2);col=mixv(col,{.05f,.046f,.038f},st*.6f);col=mixv(V{.025f,.026f,.018f},col,e);col=col*(1-.7f*cr);col=mixv(col,{.02f,.02f,.02f},gum*.8f);
  return P{col,.2f+e*(.45f+tilt)+n2*.06f-cr*.2f,.78f+.1f*n2-.1f*st,0,mx(.5f,1,e)};});
 mat("Metal",R,4,[](f u,f v){f n=fbm(u,v,4,7,5),n2=fbm(u,v,64,4,8);f ru=ss(.52f,.66f,fbm(u,v,5,8,16)*.8f+.2f*n2);f sc=ss(.82f,.95f,ridge(u*.5f+.02f*v,v,7,5,33))*.5f;V pt=V{.5f,.5f,.5f}*(.75f+.4f*n);V rs=mixv({.07f,.022f,.009f},{.30f,.095f,.026f},n2)*(.5f+.9f*n);V col=mixv(pt,rs,ru);col=mixv(col,{.55f,.55f,.55f},sc*(1-ru)*.5f);
  return P{col,.55f-ru*.1f+ru*n2*.25f-sc*.06f+n2*.03f,mx(.38f+.2f*n,.88f,ru),mx(.55f,.1f,ru),1};});
 mat("Rust",R,7,[](f u,f v){f n=fbm(u,v,5,8,5),n2=fbm(u,v,72,4,8),k=ss(.45f,.62f,fbm(u,v,7,6,26));V col=mixv({.05f,.018f,.009f},{.34f,.115f,.032f},n*n2*1.8f);col=mixv(col,{.10f,.095f,.09f},(1-k)*.5f);return P{col,.4f+n2*.3f+k*.12f,.72f+.2f*n2,mx(.5f,.05f,k),1};});
 mat("Wood",R,7,[](f u,f v){int np=5;f x=u*np;int pl=floorf(x);f fx=x-pl;f o=r01(pl,1,3);f g=fbm(u*1.f,v+o,2,3,7);f ring=fbm(u,cl(v*.0f)+fmodf(v*.125f+o,1),40,4,9+pl);f gr=vn(u*220+g*9,v*6+o*9,220*64,5)*.5f+ring*.5f;f e=ss(.0f,.035f,min(fx,1-fx));V col=mixv({.085f,.052f,.030f},{.23f,.155f,.095f},gr)*(.65f+.5f*o);f st=ss(.45f,.75f,fbm(u,v,4,5,62));col=mixv(col,{.03f,.026f,.021f},st*.7f);col=col*mx(.15f,1,e);return P{col,.25f+e*.45f+gr*.18f,.7f+.2f*gr,0,mx(.5f,1,e)};});
 mat("Roof",R,6,[](f u,f v){int n=16;f x=u*n;f w=.5f+.5f*cosf(x*6.28318f);f nn=fbm(u,v,5,7,5),n2=fbm(u,v,72,4,8);f ru=ss(.5f,.68f,nn*.75f+.25f*n2);V col=mixv(V{.15f,.155f,.16f}*(.7f+.5f*nn),mixv({.06f,.02f,.01f},{.26f,.085f,.025f},n2),ru);return P{col,w*.8f+n2*.06f,mx(.45f,.85f,ru),mx(.7f,.1f,ru),mx(.5f,1,w)};});
 mat("Cloth",R,6,[](f u,f v){f a=sinf(u*6.28318f*128),b=sinf(v*6.28318f*128);int k=((int)(u*128)+(int)(v*128))&1;f w=(k?fabsf(a):fabsf(b));f n=fbm(u,v,5,6,4),n2=fbm(u,v,48,3,8);f fold=ridge(u,v,3,3,70);f di=ss(.42f,.75f,fbm(u,v,4,6,30));V col=V{.62f,.61f,.59f}*(.6f+.5f*n)*(.78f+.3f*w)*(.9f+.2f*n2);col=mixv(col,{.10f,.075f,.05f},di*.65f);return P{col,.35f+fold*.4f+w*.07f+n2*.05f,.85f+.1f*n2,0,.75f+.25f*fold};});
 mat("Flesh",R,7,[](f u,f v){f n=fbm(u,v,6,7,4),n2=fbm(u,v,64,4,8),vv=ss(.86f,.97f,ridge(u+.03f*n,v+.03f*n2,5,5,20));f bl=ss(.5f,.72f,fbm(u,v,4,6,36)),le=ss(.63f,.70f,fbm(u,v,9,6,52));W w=wor(u*150,v*150,150,3);f por=ss(.0f,.5f,w.d1);
  V col=mixv({.30f,.285f,.205f},{.44f,.40f,.31f},n);col=mixv(col,{.17f,.115f,.135f},bl*.75f);col=mixv(col,{.10f,.10f,.13f},vv*.6f);col=mixv(col,{.14f,.02f,.014f},le*.85f);col=col*(.85f+.25f*n2);return P{col,.55f+n*.12f+por*.08f+vv*.1f-le*.22f+n2*.08f,mx(.62f,.28f,le)-.08f*bl,0,1-.3f*le};});
 // noise pack: r soft fbm, g detail fbm, b ridges, a cells
 rgba("Noise",R,[](f u,f v,f*q){q[0]=cl((fbm(u,v,4,7,3)-.5f)*1.7f+.5f);q[1]=cl((fbm(u,v,24,6,13)-.5f)*1.6f+.5f);q[2]=ridge(u,v,6,6,23);q[3]=cl(wor(u*24,v*24,24,5).d1);});
 // streaks for rain: r bright streaks, g second layer
 rgba("RainStreaks",512,[](f u,f v,f*q){q[0]=q[1]=0;q[2]=0;for(int L=0;L<2;L++){int nx=L?90:54;f s=0;for(int k=0;k<2;k++){f x=u*nx;int i=floorf(x);f fx=x-i-.5f;f ph=r01(i,k,3+L),len=.05f+.11f*r01(i,k,5+L),on=r01(i,k,7+L)>.35f;f d=fmodf(v+ph+1,1);f t=d<len?d/len:0;s=max(s,on*t*(1-ss(.85f,1,t))*ss(.17f,.02f,fabsf(fx+(r01(i,k,9)-.5f)*.5f))*(.35f+.65f*r01(i,k,11)));}q[L]=s;}q[3]=max(q[0],q[1]);});
 // soft puff, blood splat, flash, bullet hole, window interior
 rgba("Puff",512,[](f u,f v,f*q){f x=u*2-1,y=v*2-1,d=sqrtf(x*x+y*y);f n=fbm(u,v,5,6,8);f a=ss(1,.15f,d+ (n-.5f)*.9f);q[0]=q[1]=q[2]=.55f+.5f*(n-.3f);q[3]=a*cl(n*1.5f);});
 rgba("Splat",512,[](f u,f v,f*q){f x=u*2-1,y=v*2-1,d=sqrtf(x*x+y*y),an=atan2f(y,x);f n=fbm(u,v,7,6,8);f k=floorf((an+3.1416f)/6.2832f*26);f rl=.35f+.5f*powf(r01(k,1,4),2.2f);f sp=ss(.10f,.0f,fabsf((an+3.1416f)/6.2832f*26-k-.5f)*(.35f+d)-.05f)*ss(rl+.03f,rl-.03f,d);f core=ss(.40f,.34f,d+(n-.5f)*.5f);f dr=0;for(int i=0;i<46;i++){f a2=r01(i,2,7)*6.2832f,r2=.25f+.7f*sqrtf(r01(i,3,7)),s=.008f+.035f*powf(r01(i,4,7),3);f dx=x-cosf(a2)*r2,dy=y-sinf(a2)*r2;dr=max(dr,ss(s,s*.6f,sqrtf(dx*dx+dy*dy)));}f aa=max(max(core,sp),dr);q[0]=.5f+.5f*n;q[1]=q[2]=n;q[3]=aa;});
 rgba("Flash",512,[](f u,f v,f*q){f x=u*2-1,y=v*2-1,d=sqrtf(x*x+y*y)+1e-4f,an=atan2f(y,x);f n=vn((an+3.1416f)*4,d*3,64,5);f st=powf(fabsf(cosf(an*2.5f+.4f)),9)*.65f+powf(fabsf(cosf(an*3.5f+1.1f)),14)*.35f;f i=cl(ss(.5f,.0f,d)*1.3f+ss(1,.05f,d/(.25f+.75f*st*(.5f+n)))*.9f);q[0]=i;q[1]=i*i*.75f;q[2]=i*i*i*.45f;q[3]=i*ss(1,.8f,d);});
 rgba("Hole",256,[](f u,f v,f*q){f x=u*2-1,y=v*2-1,d=sqrtf(x*x+y*y);f n=fbm(u,v,7,5,8);f core=ss(.24f,.16f,d+(n-.5f)*.12f),ring=ss(.75f,.3f,d+(n-.5f)*.7f);q[0]=q[1]=q[2]=mx(.30f,.01f,core);q[3]=max(core,ring*.75f);});
 rgba("Grime",R,[](f u,f v,f*q){f s=fbm(u,v*.0f+fmodf(v,1)*.06f,48,4,8);f n=fbm(u,v,5,6,18);f top=ss(.9f,.0f,v);f a=ss(.42f,.72f,s*.65f+n*.35f)*top;q[0]=.10f;q[1]=.085f;q[2]=.06f;q[3]=a;});
 rgba("Litter",R,[](f u,f v,f*q){f n=fbm(u,v,8,5,3);q[0]=.24f*n;q[1]=.2f*n;q[2]=.14f*n;q[3]=0;for(int i=0;i<90;i++){f cx=.08f+.84f*r01(i,1,1),cy=.08f+.84f*r01(i,2,1),an=r01(i,3,1)*6.28f,L=.012f+.04f*r01(i,4,1),Wd=L*(.3f+.7f*r01(i,5,1));f dx=u-cx,dy=v-cy;f x=dx*cosf(an)+dy*sinf(an),y=-dx*sinf(an)+dy*cosf(an);f e=(n-.5f)*.02f;if(fabsf(x)+e<L&&fabsf(y)+e<Wd){f t=r01(i,6,1);V c=t>.6f?V{.52f,.50f,.45f}:t>.35f?V{.32f,.22f,.12f}:t>.15f?V{.08f,.09f,.05f}:V{.35f,.05f,.04f};f k=.55f+.6f*n;q[0]=c.r*k;q[1]=c.g*k;q[2]=c.b*k;q[3]=1;}}});
}
