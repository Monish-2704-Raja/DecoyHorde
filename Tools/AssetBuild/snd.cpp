// Synthesised sounds for Decoy. 48 kHz 16-bit WAV. clang++ -O2 -std=c++17 snd.cpp -o snd
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <random>
#include <string>
#include <vector>
using namespace std; typedef vector<double> B; const double SR=48000,PI=3.14159265358979;
mt19937 G(7); double U(double a=0,double b=1){return uniform_real_distribution<double>(a,b)(G);} double Nz(){return U(-1,1);}
string out; B Z(double s){return B((size_t)(s*SR),0.0);} double cl(double x,double a=0,double b=1){return x<a?a:x>b?b:x;}
struct Bq{double b0,b1,b2,a1,a2,x1=0,x2=0,y1=0,y2=0;double op(double x){double y=b0*x+b1*x1+b2*x2-a1*y1-a2*y2;x2=x1;x1=x;y2=y1;y1=y;return y;}
 void set(int t,double f,double q){f=cl(f,15,SR*.45);double w=2*PI*f/SR,c=cos(w),al=sin(w)/(2*q),a0=1+al;if(t==0){b0=b2=(1-c)/2/a0;b1=(1-c)/a0;}else if(t==1){b0=b2=(1+c)/2/a0;b1=-(1+c)/a0;}else{b0=al/a0;b1=0;b2=-al/a0;}a1=-2*c/a0;a2=(1-al)/a0;}};
B flt(B x,int t,double f,double q=.707){Bq k;k.set(t,f,q);for(auto&v:x)v=k.op(v);return x;}
B noise(double s){B b=Z(s);for(auto&v:b)v=Nz();return b;} B env(B b,function<double(double)>e){for(size_t i=0;i<b.size();i++)b[i]*=e(i/SR);return b;}
void add(B&a,const B&b,double g=1,double at=0){size_t o=at*SR;if(a.size()<o+b.size())a.resize(o+b.size());for(size_t i=0;i<b.size();i++)a[o+i]+=b[i]*g;}
B sat(B b,double d){for(auto&v:b)v=tanh(v*d);return b;}
B verb(const B&x,double len,double wet,double lpf,double pre=.02){ // convolution-free: many random taps, decaying, plus 4 combs
 B o=x;o.resize(x.size()+(size_t)((len+pre)*SR));B w(o.size(),0.0);for(int c=0;c<8;c++){int d=(int)((.031+.0071*c+.0013*c*c)*SR);double g=pow(.001,(d/SR)/len);B buf(d,0.0);double lp=0;int p=0;size_t po=pre*SR;for(size_t i=0;i<o.size();i++){double in=i>=po&&i-po<x.size()?x[i-po]:0;double y=buf[p];lp+=.55*(y-lp);buf[p]=in+lp*g;p=(p+1)%d;w[i]+=y*(c&1?1:-1);}}
 for(int a=0;a<3;a++){int d=(int)((.0051+.0037*a)*SR);B buf(d,0.0);int p=0;for(auto&v:w){double y=buf[p]-.6*v;buf[p]=v+.6*y;v=y;p=(p+1)%d;}}
 w=flt(w,0,lpf);for(size_t i=0;i<o.size();i++)o[i]+=w[i]*wet*.25;return o;}
B echo(B x,initializer_list<pair<double,double>> t,double lpf){B o=x;double f=lpf;for(auto&e:t){B d=flt(x,0,f);add(o,d,e.second,e.first);f*=.75;}return o;}
void save(string n,B l,double peak=.9,B r={},bool loop=false){double m=1e-9;for(double v:l)m=max(m,fabs(v));for(double v:r)m=max(m,fabs(v));bool st=!r.empty();if(st)r.resize(l.size());size_t N=l.size();if(!loop)for(size_t i=0;i<min<size_t>(N,960);i++){l[N-1-i]*=i/960.;if(st)r[N-1-i]*=i/960.;}
 FILE*o=fopen((out+"/"+n+".wav").c_str(),"wb");uint16_t ch=st?2:1;uint32_t ds=N*2*ch,x;auto w4=[&](uint32_t v){fwrite(&v,4,1,o);};auto w2=[&](uint16_t v){fwrite(&v,2,1,o);};fwrite("RIFF",1,4,o);w4(36+ds);fwrite("WAVEfmt ",1,8,o);w4(16);w2(1);w2(ch);w4(48000);w4(48000*2*ch);w2(2*ch);w2(16);fwrite("data",1,4,o);w4(ds);
 for(size_t i=0;i<N;i++){int16_t s=(int16_t)(cl(l[i]/m*peak,-1,1)*32767);fwrite(&s,2,1,o);if(st){s=(int16_t)(cl(r[i]/m*peak,-1,1)*32767);fwrite(&s,2,1,o);}}fclose(o);printf("%s %.1fs\n",n.c_str(),N/SR);}
B loopx(B b,double x){size_t n=x*SR,N=b.size()-n;B o(b.begin(),b.begin()+N);for(size_t i=0;i<n;i++){double t=i/(double)n;o[i]=b[i]*sqrt(t)+b[N+i]*sqrt(1-t);}return o;}
// voice: glottal pulse + noise through moving formants
struct Vo{double dur;function<double(double)>f0,amp;double rough,breath;vector<array<double,3>> fm;double open;};
B voice(const Vo&v,double size){B o=Z(v.dur);vector<Bq> F(v.fm.size());double ph=0,jit=0,sub=0,gr=1;Bq tone;tone.set(0,3800,.7);double n1=0;double wob=U(0,9);
 for(size_t i=0;i<o.size();i++){double t=i/SR,T=t/v.dur;jit+=.0015*(Nz()-jit*.02);double f=v.f0(T)*(1+jit*1.6*v.rough+.02*sin(t*23+wob));ph+=f/SR;if(ph>=1){ph-=1;sub=1-sub;gr=1-v.rough*.75*U()*(sub>.5?1:.55);}
  double p=ph<.6?sin(PI*ph/.6)*sin(PI*ph/.6):-.35*exp(-(ph-.6)*18);double src=p*gr;n1=.82*n1+.18*Nz();src+=n1*3.2*v.breath*(.35+.65*(ph<.55));src=tanh(src*2.0);
  if(i%64==0)for(size_t k=0;k<F.size();k++){double m=1+.13*v.open*sin(t*3.1+k*1.7+wob)+.08*sin(t*7.3+k+wob);F[k].set(2,v.fm[k][0]*m/size,v.fm[k][1]);}
  double y=src*.09;for(size_t k=0;k<F.size();k++)y+=F[k].op(src)*v.fm[k][2];o[i]=tone.op(tanh(y*1.9))*v.amp(T);}return flt(o,1,55);}
auto AR=[](double a,double r){return[=](double T){return cl(T/a)*cl((1-T)/r)*(.0+1);};};
B gun(double body,double len,double crack,double bass){B x=Z(len);B a=env(noise(.05),[&](double t){return exp(-t*190);});add(x,flt(a,1,1800),crack);B b=env(flt(noise(len),0,2400*body),[&](double t){return exp(-t*24/body)*(1-exp(-t*3500));});add(x,b,2.2);B lo=Z(.35);double p=0;for(size_t i=0;i<lo.size();i++){double t=i/SR;p+=(48+150*exp(-t*32))/SR;lo[i]=sin(2*PI*p)*exp(-t*15/body);}add(x,lo,bass);B m=env(flt(noise(.25),2,900,1.1),[&](double t){return exp(-t*30);});add(x,m,1.4);return sat(x,2.6);}
B click(double f,double d,double q=9){B n=env(noise(.12),[&](double t){return exp(-t*d);});B o=flt(n,2,f,q);add(o,flt(n,2,f*2.37,q*1.3),.6);add(o,flt(n,2,f*.47,3),.5);return o;}
int main(int c,char**a){out=a[1];
 // guns, with the echo of the street built in
 {B x=gun(.85,.5,1.5,1.1);save("S_PistolShot",verb(echo(x,{{.19,.20},{.37,.13},{.61,.07}},2600),1.9,.55,2600),.95);}
 {B x=gun(1.45,.8,1.2,1.9);save("S_ShotgunShot",verb(echo(x,{{.21,.26},{.41,.17},{.68,.10},{.98,.05}},1900),2.5,.6,1900),.98);}
 {B x=Z(1.3);add(x,click(1700,55),.7,.08);add(x,env(flt(noise(.16),2,2400,2),[](double t){return sin(PI*t/.16);}),.16,.14);add(x,click(900,60,5),1,.62);add(x,click(2300,80),.8,.64);add(x,click(1500,70),.9,1.02);add(x,click(2900,90),.7,1.10);save("S_PistolReload",x,.6);}
 {B x=Z(1.2);add(x,env(flt(noise(.14),2,1300,1.6),[](double t){return sin(PI*t/.14);}),.3,.10);add(x,click(620,45,5),1.2,.22);add(x,click(1500,60),.8,.235);add(x,env(flt(noise(.12),2,1500,1.6),[](double t){return sin(PI*t/.12);}),.3,.42);add(x,click(760,42,5),1.3,.54);add(x,click(1900,60),.9,.55);save("S_ShotgunReload",verb(x,.4,.2,3000),.75);}
 save("S_DryFire",click(2600,110),.5); save("S_Click",click(1300,90,4),.35);
 save("S_Tick",click(1900,140,12),.35);
 for(int i=1;i<3;i++){B x=Z(.7);double t=0,g=1,f=U(4200,5200);for(int k=0;k<6;k++){B r=Z(.25);for(size_t j=0;j<r.size();j++){double s=j/SR;r[j]=(sin(2*PI*f*s)+.5*sin(2*PI*f*1.51*s))*exp(-s*38);}add(x,r,g,t);t+=.13*pow(.68,k);g*=.6;}save("S_Shell_"+to_string(i),x,.5);}
 for(int i=1;i<4;i++){B x=env(flt(noise(.3),2,U(900,1900),1.2),[](double t){return exp(-t*42);});add(x,click(U(2200,3400),60),.5);add(x,env(noise(.25),[](double t){return .08*exp(-t*14);}),1);save("S_Impact_"+to_string(i),x,.7);}
 for(int i=1;i<4;i++){B x=env(flt(noise(.35),0,U(420,700),1.2),[](double t){return exp(-t*26);});for(int k=0;k<7;k++)add(x,env(flt(noise(.06),2,U(500,1600),3),[](double t){return sin(PI*t/.06);}),U(.2,.7),U(.01,.2));double p=0;B lo=Z(.2);for(size_t j=0;j<lo.size();j++){double t=j/SR;p+=(60+70*exp(-t*40))/SR;lo[j]=sin(2*PI*p)*exp(-t*26);}add(x,lo,.9);save("S_Flesh_"+to_string(i),sat(x,1.6),.85);}
 for(int i=1;i<5;i++){B x=env(flt(noise(.22),0,U(480,760),.9),[](double t){return exp(-t*38)*(1-exp(-t*900));});add(x,env(flt(noise(.16),2,U(1900,3000),1.1),[](double t){return exp(-t*30);}),.35,.012);for(int k=0;k<5;k++)add(x,env(flt(noise(.03),2,U(1500,4500),5),[](double t){return sin(PI*t/.03);}),U(.1,.35),U(.02,.14));save("S_Step_"+to_string(i),x,.6);}
 // ambience
 auto rain=[&](int s){double L=13;B o=flt(flt(noise(L),1,700),0,7800);for(auto&v:o)v*=.30;B lo=flt(noise(L),2,260,.5);add(o,lo,.28);for(int k=0;k<(int)(L*260);k++){double f=U(1100,5200),g=pow(U(),3)*.65;B d=Z(.018);for(size_t j=0;j<d.size();j++){double t=j/SR;d[j]=sin(2*PI*(f+t*9000)*t)*exp(-t*330);}add(o,d,g,U(0,L-.02));}for(int k=0;k<(int)(L*5);k++){double f=U(420,900);B d=Z(.07);for(size_t j=0;j<d.size();j++){double t=j/SR;d[j]=sin(2*PI*(f+t*3600)*t)*exp(-t*75);}add(o,d,U(.1,.4),U(0,L-.08));}o.resize((size_t)(L*SR));return loopx(o,1);};
 save("S_RainLoop",rain(1),.5,rain(2),true);
 {double L=26;auto mk=[&](double ph){B o=Z(L);double d[5]={38.9,41.2,58.3,77.8,116.5};for(size_t i=0;i<o.size();i++){double t=i/SR;double s=0;for(int k=0;k<5;k++)s+=sin(2*PI*d[k]*t+ph*k+.9*sin(t*.31+k))*(.5+.5*sin(t*(.17+.05*k)+k*2+ph))/(1+k*.55);o[i]=s*.30;}B w=noise(L);Bq q;for(size_t i=0;i<w.size();i++){double t=i/SR;if(i%256==0)q.set(2,300+190*sin(t*.38+ph)+90*sin(t*1.07),4.5);w[i]=q.op(w[i])*(.5+.5*sin(t*.47+ph*2));}add(o,w,.75);
   // far groans and a far siren-like metal moan
   for(int k=0;k<5;k++){double dd=U(1.6,2.6),f=U(62,98);Vo v{dd,[=](double T){return f*(1+.18*sin(PI*T));},AR(.3,.5),.7,.35,{{480,6,1},{900,7,.6},{2300,8,.2}},1};B g=verb(flt(voice(v,1),0,900),2.4,1.5,1000);add(o,g,.34,U(0,L-6));}
   B me=Z(5);for(size_t i=0;i<me.size();i++){double t=i/SR;me[i]=(sin(2*PI*213*t+2*sin(t*2))+.6*sin(2*PI*337*t+sin(t*3)))*pow(sin(PI*t/5),2);}add(o,verb(me,2.5,1,900),.035,9+ph);o.resize((size_t)(L*SR));return loopx(o,2);};
  save("S_AmbienceLoop",mk(.3),.6,mk(1.7),true);}
 {B x=Z(.96);auto th=[&](double at,double g){B l=Z(.3);double p=0;for(size_t j=0;j<l.size();j++){double t=j/SR;p+=(44+38*exp(-t*28))/SR;l[j]=sin(2*PI*p)*exp(-t*17)*(1-exp(-t*500));}add(x,l,g,at);};th(.02,1);th(.27,.7);x.resize((size_t)(.96*SR));save("S_HeartbeatLoop",sat(x,1.4),.9,{},true);}
 {B x=Z(3);for(size_t i=0;i<x.size();i++){double t=i/SR;double s=0;for(int k=1;k<14;k++)s+=sin(2*PI*100*k*t)/k*(k&1?1:.4);x[i]=s*(.8+.2*sin(t*2*PI*3));}x=flt(x,1,300);save("S_BuzzLoop",x,.35,{},true);}
 // infected voices
 auto P=[&](string n,int i,Vo v,double size,double rv){B x=voice(v,size);save(n+"_"+to_string(i),verb(x,rv,.28,2600),.9);};
 for(int i=1;i<5;i++){double f=U(58,84),d=U(1.7,2.9),up=U(-.15,.3);P("S_ZombieGroan",i,{d,[=](double T){return f*(1+up*sin(PI*T)+.08*sin(T*19));},AR(.25,.45),.85,.30,{{430+30.*i,7,1},{980+70.*i,8,.55},{2350,9,.22},{3300,9,.10}},1.2},1.05,1.0);}
 for(int i=1;i<4;i++){double f=U(95,130),d=U(.9,1.3);P("S_ZombieAlert",i,{d,[=](double T){return f*(.8+1.0*pow(sin(PI*cl(T*1.15)),1.5));},AR(.08,.5),1,.5,{{640,5,1},{1250+90.*i,6,.8},{2600,7,.45},{3700,7,.2}},1.6},.98,1.2);}
 for(int i=1;i<4;i++){double f=U(88,120),d=U(.7,1.1);P("S_ZombieChase",i,{d,[=](double T){return f*(1+.45*sin(PI*T)+.12*sin(T*31));},AR(.1,.35),1,.55,{{560,5,1},{1150,6,.8},{2500,7,.4},{3500,7,.18}},1.8},1,.9);}
 for(int i=1;i<4;i++){double f=U(125,165),d=U(.5,.7);P("S_ZombieAttack",i,{d,[=](double T){return f*(.75+.9*sin(PI*T));},AR(.06,.4),1,.8,{{760,4,1},{1450,5,.9},{2800,6,.6},{3900,6,.3}},1.4},.96,.9);}
 for(int i=1;i<3;i++){double f=U(130,160);P("S_ZombieHit",i,{.42,[=](double T){return f*(1.3-.6*T);},AR(.04,.6),1,.6,{{700,4,1},{1300,5,.8},{2700,6,.4}},1},1,.7);}
 for(int i=1;i<3;i++){double f=U(105,135);P("S_ZombieDeath",i,{1.5,[=](double T){return f*(1.25-.75*T);},[](double T){return cl(T/.03)*pow(1-T,1.1);},1,.65,{{600,5,1},{1100,6,.7},{2500,7,.35}},1.2},1.02,1.2);}
 for(int i=1;i<3;i++){double f=U(135,160);P("S_PlayerHurt",i,{.36,[=](double T){return f*(1.25-.45*T);},AR(.05,.7),.25,.45,{{620,5,1},{1180,7,.8},{2600,8,.4},{3400,8,.2}},.4},.95,.3);}
 {B x=Z(2.4);for(size_t i=0;i<x.size();i++){double t=i/SR;x[i]=(sin(2*PI*(55+25*exp(-t*9))*t)+.35*sin(2*PI*82.4*t))*exp(-t*2.1)*(1-exp(-t*200));}add(x,env(flt(noise(1),0,300),[](double t){return exp(-t*7);}),1);save("S_Stage",verb(x,2,.5,800),.8);}
 {B x=Z(5);double fs[4]={55,58.27,82.4,87.3};for(size_t i=0;i<x.size();i++){double t=i/SR,s=0;for(double f:fs)s+=sin(2*PI*f*(1-.03*t)*t)+.3*sin(4*PI*f*t);x[i]=s*exp(-t*.9)*(1-exp(-t*60));}add(x,env(flt(noise(.6),0,240),[](double t){return exp(-t*9);}),2.5);save("S_Lose",verb(sat(x,.7),3,.6,1100),.9);}
 {B x=Z(6);double fs[5]={110,164.8,220,277.2,329.6};for(size_t i=0;i<x.size();i++){double t=i/SR,s=0;for(int k=0;k<5;k++){double a=cl((t-.35*k)/1.2)*exp(-max(0.,t-2.6)*.9);s+=(sin(2*PI*fs[k]*t+.4*sin(t*4+k))+.25*sin(4*PI*fs[k]*t))*a/(1+k*.4);}x[i]=s;}save("S_Win",verb(x,3,.7,2600),.7);}

 // ---------- second update: rifle, pickups, alarm, yard
 {B x=gun(.95,.38,1.7,1.35);save("S_RifleShot",verb(echo(x,{{.17,.16},{.34,.10},{.55,.05}},2300),1.3,.4,2400),.95);}
 {B x=Z(2.1);auto slide=[&](double at,double len,double f,double g){add(x,env(flt(noise(len),2,f,1.7),[=](double t){return sin(PI*t/len);}),g,at);};
  add(x,click(1100,55,6),.9,.12);slide(.15,.2,1700,.22);add(x,click(520,40,4),.5,.55);slide(.78,.18,1400,.25);add(x,click(700,38,5),1.25,.98);add(x,click(1800,70),.7,.995);slide(1.42,.11,2300,.35);add(x,click(1250,50,6),1.1,1.55);add(x,click(2500,80),.7,1.66);add(x,click(820,45,5),1.1,1.68);save("S_RifleReload",verb(x,.35,.18,3500),.8);}
 {B x=Z(.6);for(int k=0;k<9;k++)add(x,click(U(2600,5200),U(70,120),14),U(.25,.8),.02+k*.032+U(0,.012));add(x,click(640,45,4),.9,.34);save("S_Ammo",verb(x,.25,.15,5000),.75);}
 {B x=Z(1.0);for(int k=0;k<3;k++)add(x,env(flt(noise(.26),2,U(2200,3800),.9),[](double t){return sin(PI*t/.26)*(.6+.4*sin(t*160));}),.7,.03+k*.27);add(x,click(1500,70,5),.5,.02);save("S_Bandage",x,.6);}
 {double L=1.2;B x=Z(L);for(size_t i=0;i<x.size();i++){double t=i/SR;double f=fmod(t,.6)<.3?440:554;f=fmod(t,.6)<.3?436:545;double ph=2*PI*f*t,q=fmod(t,.3);double e=cl(q/.006)*cl((.275-q)/.012);double s=0;for(int k=1;k<9;k++)s+=sin(ph*k+k)/pow(k,.75);x[i]=tanh(s*1.1)*e;}x=flt(flt(x,2,1500,.5),1,300);save("S_CarAlarmLoop",x,.8,{},true);}
 {B x=Z(3.2);add(x,env(noise(.05),[](double t){return exp(-t*120);}),2.2);B b=env(flt(noise(3),0,900),[](double t){return exp(-t*4.2)*(1-exp(-t*900));});add(x,b,5);B c=env(flt(noise(3),0,190),[](double t){return exp(-t*2.1);});add(x,c,9);double ph=0;for(size_t i=0;i<x.size();i++){double t=i/SR;ph+=(30+95*exp(-t*9))/SR;x[i]+=3.2*sin(2*PI*ph)*exp(-t*3.2);}for(int k=0;k<26;k++)add(x,click(U(900,4200),U(30,80),8),U(.1,.55),.25+pow(U(),1.6)*2.1);save("S_Explosion",verb(echo(sat(x,1.5),{{.23,.25},{.47,.16},{.83,.08}},900),3,.6,1400),.98);}
 {B x=Z(3.4);double ph=0;for(int k=0;k<3;k++){for(int j=0;j<7;j++)add(x,env(flt(noise(.07),2,260,1.5),[](double t){return sin(PI*t/.07);}),1.1,.1+k*.62+j*.066);}for(size_t i=0;i<x.size();i++){double t=i/SR;if(t>1.9){double r=cl((t-1.9)/1.1);ph+=(14+34*r)/SR;double c=fmod(ph,1);x[i]+=r*1.3*(exp(-c*9)*sin(c*40)+.3*Nz()*exp(-c*6));}}add(x,click(500,35,4),1.3,.03);save("S_GeneratorStart",verb(x,.5,.25,2500),.9);}
 {double L=3;B x=Z(L);for(size_t i=0;i<x.size();i++){double t=i/SR,c=fmod(t*48,1);int n=(int)(t*48)%4;x[i]=exp(-c*7)*sin(c*36)*(n==0?1.25:n==2?.9:1)+.28*Nz()*exp(-c*5)+.25*sin(2*PI*96*t)+.12*sin(2*PI*384*t);}x=flt(x,0,2600);save("S_GeneratorLoop",x,.75,{},true);}
 for(int i=1;i<3;i++){B x=Z(.7);add(x,click(U(260,380),14,5),1.4,.01);add(x,click(U(900,1300),24,9),.8,.015);add(x,env(flt(noise(.45),2,U(1500,2400),4),[](double t){return sin(PI*t/.45)*(.5+.5*sin(t*130));}),.4,.05);save("S_GateClank_"+to_string(i),verb(x,1.0,.5,2400),.85);}
 {double L=9;B x=flt(noise(L),0,420);for(auto&v:x)v*=2.2;B hi=flt(noise(L),2,1500,.6);for(size_t i=0;i<x.size();i++){double t=i/SR;x[i]=(x[i]+hi[i]*.35)*(.75+.25*sin(t*2*PI*1.3)*sin(t*2*PI*.37));}for(int k=0;k<80;k++)add(x,click(U(1400,5200),U(120,420),5),pow(U(),2)*1.6,U(0,L-.2));x.resize((size_t)(L*SR));save("S_FireLoop",loopx(x,1),.5,{},true);}
 for(int i=1;i<3;i++){double L=7;B x=Z(L);B a=flt(noise(L),0,i==1?150:110),b=flt(noise(L),0,600);double roll=0;for(size_t k=0;k<x.size();k++){double t=k/SR;if(k%4800==0)roll=U(.35,1);double e=(1-exp(-t*(i==1?9:3)))*exp(-t*(i==1?.75:.6));static double r=0;r+=(roll-r)*.0004;x[k]=(a[k]*9+b[k]*1.3*exp(-t*2.5))*e*r;}save("S_Thunder_"+to_string(i),verb(x,3.5,.5,500),.95);}
 // ---------- third update: machine gun
 {B x=gun(1.1,.44,1.45,1.75);save("S_StormShot",verb(echo(x,{{.15,.18},{.36,.11},{.6,.06}},1900),1.5,.42,2100),.97);}
 {B x=Z(2.9);auto slide=[&](double at,double len,double f,double g){add(x,env(flt(noise(len),2,f,1.7),[=](double t){return sin(PI*t/len);}),g,at);};
  add(x,click(900,45,6),1,.15);slide(.2,.3,1300,.3);add(x,click(380,26,4),.9,.62);slide(1.0,.25,1100,.3);add(x,click(460,28,5),1.3,1.3);add(x,click(1500,60),.8,1.33);slide(1.85,.16,1900,.42);add(x,click(1000,45,6),1.2,2.05);add(x,click(2200,75),.7,2.2);add(x,click(640,36,5),1.3,2.24);save("S_StormReload",verb(x,.4,.2,3200),.85);}
}
