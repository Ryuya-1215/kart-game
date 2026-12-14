#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <vector>
#include <string>
using namespace std;
using U=uint32_t;
using Byte=unsigned char;
constexpr double tau=6.283185307179586;
U seed;
double sat(double x){return clamp(x,0.,1.);}
double smooth(double t){t=sat(t);return t*t*(3-2*t);}
double step(double a,double b,double x){return smooth((x-a)/(b-a));}
double mix(double a,double b,double t){return a+(b-a)*t;}
int wrap(int x,int n){return (x%n+n)%n;}
double noiseHash(int x,int y,int k){
 U z=U(x)*0x9e3779b9u+U(y)*0x85ebca6bu+U(k)*0x632be5abu+seed;
 z^=z>>16;z*=0x7feb352du;z^=z>>15;z*=0x846ca68bu;z^=z>>16;
 return (z+.5)/2147483648.-1.;
}
// Periodic value noise. Both coordinates span one repeat.
struct P {
 double x,y;
 double n(int a,int b,int k)const{
  double u=x*a,v=y*b;int i=floor(u),j=floor(v);
  int l=wrap(i,a),r=(l+1)%a,t=wrap(j,b),d=(t+1)%b;
  double s=smooth(u-i);
  return mix(mix(noiseHash(l,t,k),noiseHash(r,t,k),s),mix(noiseHash(l,d,k),noiseHash(r,d,k),s),smooth(v-j));
 }
 double f(int a,int b,int k,int oct=5,double gain=.55)const{
  double h=0,w=1;
  for(int j=0;j<oct;j++,a*=2,b*=2,w*=gain)h+=w*n(a,b,k+j);
  return h;
 }
};
struct RGB {double r,g,b;
 RGB operator+(RGB q)const{return {r+q.r,g+q.g,b+q.b};}
 RGB operator*(double k)const{return {r*k,g*k,b*k};}
 RGB gray(double v)const{return {r+v,g+v,b+v};}
};
struct Surface {RGB c; double mm,rough;};
struct Params {int kind,N,count; double meters,relief,rough,detail,weather; RGB color;} cfg;
Surface sample(P p){
 auto [kind,N,count,m,relief,rough,D,W,C]=cfg;
 double x=p.x,y=p.y;
 double macro=p.f(3,3,1,6), medium=p.f(22,22,10,5),fine=p.f(160,160,20,3);
 double grit=p.n(1853,1853,30), grain=D*(.6*fine+grit);
 double h=0,r=rough;
 if(kind==0){
  double chips=p.f(count,count,35,3,.43);
  double polish=step(.24,.88,p.f(11,2,40,4)+.11*medium)*W;
  double oil=step(.72,1.3,p.f(7,9,45,5)+.1*fine)*W;
  double patch=step(.75,.82,p.f(4,5,50,5,.44)+.05*fine)*W;
  double crack=step(.017,.002,abs(p.f(3,4,60,8,.39)+.012*fine))*step(.08,.6,p.f(4,4,70))*W;
  C=C.gray(5*macro+2.6*medium+4*grain+6*D*chips-4*polish-5*oil-5*patch-19*crack);
  h=.36*medium+.15*grain+.39*chips*D-.62*crack+.51*patch;
  r+=.035*grain-.12*polish-.14*oil+.04*patch+.045*chips;
 }else if(kind==1){
  P q{x+.003*medium,y};
  double rain=step(.08,1.15,q.f(count,4,41,4))*(.55+.45*macro)*W;
  double pore=step(.67,.96,p.n(346,346,48)+.09*grit)+.6*step(.79,.99,p.n(135,135,49));
  C=C.gray(9*macro+5*medium+4*grain-14*rain-32*pore)+RGB{2,0,-3}*p.f(6,7,50);
  h=.65*medium+.29*fine+.095*grain-1.1*pore;
  r+=.04*medium+.04*grain+.085*pore-.055*rain;
 }else if(kind==2){
  // Cyclic staggered courses. Shared edge functions keep adjacent slabs coincident.
  double u=x+.0022*medium+.00085*fine,v=y+.0023*medium+.0009*grain;
  auto edge=[&](int row){return (row+.16*noiseHash(0,wrap(row,count),40))/count;};
  int j=floor(v*count); if(v<edge(j))--j;else if(v>=edge(j+1))++j;
  int row=wrap(j,count),cols=5+int((1+noiseHash(row,0,42))*1.49);
  double a=u*cols+.5*noiseHash(row,1,44);
  auto joint=[&](int col){return col+.21*noiseHash(wrap(col,cols),row,45);};
  int i=floor(a);if(a<joint(i))--i;else if(a>=joint(i+1))++i;
  double dx=min(a-joint(i),joint(i+1)-a)/cols,dy=min(v-edge(j),edge(j+1)-v);
  double d=(min(dx,dy)-.002*exp(-abs(dx-dy)*280))*m*1000;
  i=wrap(i,cols);
  double slab=step(3,7,d),bevel=step(3,16,d),tone=noiseHash(i,row,50),warm=noiseHash(i,row,51);
  double moss=step(.12,.75,p.f(13,17,60)+.35*grain)*W;
  double mica=step(.53,1.1,p.f(490,490,70,2));
  RGB rock=C.gray(13*tone+6*macro+6*medium+9*grain-25*mica)+RGB{7,2,-5}*warm;
  RGB fill=(RGB{114,106,88}+RGB{-46,-24,-48}*moss).gray(14*grain+6*medium);
  C=fill*(1-slab)+rock*slab;
  h=bevel*(6+1.6*noiseHash(i,row,55))+.68*medium+.32*fine+.13*grain;
  r+=.04*tone+.04*grain+.13*(1-slab);
 }else if(kind==3){
  double z=y+.042*p.f(2,2,40,5,.42)+.003*medium+.0006*fine;
  P q{x,z};
  double layers=q.f(3,count,50,5,.62),old=step(.43,1.15,layers);
  double ice=step(.12,1.1,q.f(6,12,60));
  double blade=p.f(106,4,70,4,.6);
  double dirt=W*step(.68,.92,y)*step(1.,.935,y)*step(-.5,1.1,p.f(6,7,80)+.28*medium)*.6;
  C=C.gray(3*macro+2*grain-5*layers+2.3*blade)+RGB{-17,-19,-22}*old+RGB{-16,-6,-2}*ice+RGB{-29,-34,-40}*dirt;
  h=5*macro+1.3*medium+.75*layers+.48*blade+.23*grain;
  r+=.04*grain-.13*ice+.03*layers;
 }else{
  // Wind travels along U. Crosswind crests break up where the two wave trains meet.
  double w=x+.019*p.f(3,4,40,4,.45)+.002*medium;
  double phase=tau*count*w,phase2=tau*((count+7)*x+.48*p.f(3,5,50,4,.42));
  double blend=step(-.65,.85,p.f(4,4,60));
  auto wave=[](double t){return sin(t)-.22*sin(2*t);};
  double ripple=mix(wave(phase),wave(phase2),blend)*(.42+.64*step(-.55,.65,macro+.18*medium));
  double wide=sin(tau*(5*x+.23*p.f(2,3,70,3)));
  C=C.gray(6*macro+3*medium+5*grain+3*ripple+2.5*wide)+RGB{1,1,4}*medium;
  h=W*(5.4*ripple+15*wide)+.4*medium+.16*grain;
  r+=.026*grain+.015*ripple;
 }
 return {C,h*relief,clamp(r,.15,1.)};
}
Byte byteVal(double x){return Byte(clamp(x+.5,0.,255.));}
void rgb(Byte* dst,RGB c){dst[0]=byteVal(c.r);dst[1]=byteVal(c.g);dst[2]=byteVal(c.b);}
void generate(){
 int n=cfg.N,L=n*n;
 vector<Byte> data(L*7);
 vector<float> heights(L);
 #pragma omp parallel for
 for(int i=0;i<L;i++){
  auto s=sample({(i%n+.5)/n,(i/n+.5)/n});
  rgb(&data[3*i],s.c);data[L*6+i]=byteVal(255*s.rough);heights[i]=s.mm;
 }
 double k=n/(2000*cfg.meters);
 #pragma omp parallel for
 for(int i=0;i<L;i++){
  int x=i%n,y=i/n;
  auto H=[&](int a,int b){return heights[wrap(b,n)*n+wrap(a,n)];};
  // JPEG rows increase downwards. Texture V increases upwards (OpenGL).
  double u=k*(H(x-1,y)-H(x+1,y)),v=k*(H(x,y+1)-H(x,y-1));
  rgb(&data[3*(L+i)],(RGB{u,v,1}*(127.5/sqrt(1+u*u+v*v))).gray(127.5));
 }
 cout.write((char*)data.data(),data.size());
}
// Orthographic oblique plane, linear light with GGX specular and sky fill.
// Read decoded JPEG planes so compression artifacts appear in proof images.
void proof(int n,int width){
 int L=n*n;
 vector<Byte> in(7*L),out(width*width*9);
 if(!cin.read((char*)in.data(),in.size()))throw runtime_error("short input");
 double lin[256];for(int i=0;i<256;i++)lin[i]=pow(i/255.,2.2);
 int ss=max(2,3*n/width);
 #pragma omp parallel for
 for(int i=0;i<width*width*3;i++){
  int mode=i/(width*width),x=i%width,y=i/width%width;
  bool dusk=mode==2;
  double lx=dusk?-.78:-.49,lz=dusk?.24:.79,ly=sqrt(1-lx*lx-lz*lz);
  double hx=lx,hy=ly-.8,hz=lz+.6,hl=sqrt(hx*hx+hy*hy+hz*hz);
  RGB total{};
  for(int b=0;b<ss;b++)for(int a=0;a<ss;a++){
   double u=(x+(a+.5)/ss)/width,v=(y+(b+.5)/ss)/width;
   if(!mode){u*=3;v*=3;}
   else {u=.5+(u-.5)*.88;v=.5+(v-.5)*.88/.6;}
   int j=wrap(floor(v*n),n)*n+wrap(floor(u*n),n);
   Byte* c=&in[3*j],*s=&in[3*(L+j)];
   RGB color{lin[c[0]],lin[c[1]],lin[c[2]]};
   if(mode){
    double X=s[0]/127.5-1,Y=s[1]/127.5-1,Z=s[2]/127.5-1;
    double len=sqrt(X*X+Y*Y+Z*Z);X/=len;Y/=len;Z/=len;
    double nl=sat(X*lx+Y*ly+Z*lz),nv=max(.01,Z*.6-Y*.8);
    double nh=sat((X*hx+Y*hy+Z*hz)/hl),r=max(.12,in[6*L+j]/255.);
    double a2=r*r*r*r,t=1+(a2-1)*nh*nh,k=(r+1)*(r+1)/8;
    double spec=.04*a2/(4*t*t*mix(k,1,nl)*mix(k,1,nv));
    auto light=[&](double base,double sky,double direct){return base*sky+direct*nl*(base+spec);};
    color=dusk?RGB{light(color.r,.41,1.95),light(color.g,.34,1.05),light(color.b,.36,.48)}:
               RGB{light(color.r,.31,.89),light(color.g,.35,.82),light(color.b,.41,.74)};
   }
   total=total+color;
  }
  auto encode=[&](double t){return 255*pow(t/(ss*ss),1/2.2);};
  rgb(&out[3*i],{encode(total.r),encode(total.g),encode(total.b)});
 }
 cout.write((char*)out.data(),out.size());
}
int main(int argc,char** argv){
 ios::sync_with_stdio(false);
 if(argc==4 && string(argv[1])=="proof"){proof(stoi(argv[2]),stoi(argv[3]));return 0;}
 if(argc!=13)return 2;
 seed=stoul(argv[1]);
 cfg={stoi(argv[2]),stoi(argv[3]),stoi(argv[4]),stod(argv[5]),stod(argv[6]),stod(argv[7]),stod(argv[8]),stod(argv[9]),{stod(argv[10]),stod(argv[11]),stod(argv[12])}};
 generate();
}
