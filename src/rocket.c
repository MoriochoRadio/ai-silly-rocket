// 엉터리 로켓: 물리, 조종사 신경망, 손으로 짠 자동조종, 물리 한계 계산.
// 훈련(네이티브)과 브라우저(WebAssembly)가 이 파일 한 벌을 같이 쓴다. libc 없음.
// 길이 m, 시간 s, 질량 t(톤), 힘 kN. 2차원.
#ifndef EXPORT
#ifdef __wasm__
#define EXPORT __attribute__((visibility("default")))
#else
#define EXPORT
#endif
#endif
typedef unsigned int u32; typedef unsigned char u8;

static inline float fsqrt(float x){ return __builtin_sqrtf(x); }
static inline float fabs1(float x){ return __builtin_fabsf(x); }
static inline float clampf(float x,float a,float b){ return x<a?a:x>b?b:x; }
static inline float ffloor(float x){ return __builtin_floorf(x); }
static float fsin(float x){ // 오차 1e-4 안쪽
  const float P=3.14159265358979f; x-=2*P*ffloor(x/(2*P)+0.5f);
  if(x>P/2)x=P-x; else if(x<-P/2)x=-P-x;
  float z=x*x; return x*(1+z*(-0.16666654f+z*(0.0083321609f-z*0.00019515296f)));
}
static float fcos(float x){ return fsin(x+1.57079632679f); }
static float fexp(float x){ x=clampf(x,-40,40); float k=ffloor(x*1.44269504f+0.5f); float r=x-k*0.69314718f;
  float e=1+r*(1+r*(0.5f+r*(0.1666667f+r*(0.0416667f+r*0.0083333f)))); union{float f;u32 u;}q; q.u=(u32)((int)k+127)<<23; return e*q.f; }
static float ftanh(float x){ if(x>5)return 1; if(x<-5)return -1; float e=fexp(2*x); return (e-1)/(e+1); }

// ---------- 세상 ----------
#define G_E 9.8f
#define R_E 1500.f      // 지구 반지름(아주 작게 줄임)
#define H_E 3000.f      // 이 높이에서 지구 중력이 0이 됨
#define AIR 2000.f      // 공기 끝 = 우주 시작
#define G_M 1.62f
#define R_M 500.f
#define H_M 1200.f      // 달 중력이 닿는 높이
#define GAP 5200.f      // 땅에서 달 땅까지
#define MOON_Y (R_E+GAP+R_M) // 지구 중심이 원점
#define SWITCH 1700.f   // 이만큼 가까워지면 착륙 담당에게 조종간을 넘김
#define VE 340.f        // 분사 속도
#define DT 0.02f
#define CTRL 5          // 물리 5걸음마다 조종 한 번(초당 10번)
#define TMAX 170.f

// ---------- 부품 ----------
enum {K_CORE,K_TANK,K_ENGINE,K_SOLID,K_RCS,K_WHEEL,K_SEP,K_LEG,K_FIN,K_NOSE,K_BALLOON,K_FAN,K_JUNK};
typedef struct { u8 w,h,kind; float dry,fuel,thrust,gim,tol,tape,drag; } PT;
#define NT 24
static const PT T[NT]={
 //w h kind      dry  fuel thrust gim  tol tape drag
 {1,1,K_CORE,   .50f,0,   0,    0,    9, 999,1},    // 0 조종석(달걀 타이머)
 {1,1,K_TANK,   .10f,1.0f,0,    0,    7, 999,1},    // 1 작은 통
 {1,2,K_TANK,   .18f,2.1f,0,    0,    7, 999,1},    // 2 긴 통
 {2,2,K_TANK,   .34f,4.4f,0,    0,    7, 999,1},    // 3 뚱보 통
 {1,1,K_ENGINE, .28f,0,   46,   .14f, 8, 999,1},    // 4 작은 엔진
 {2,1,K_ENGINE, .75f,0,   125,  .10f, 8, 999,1},    // 5 큰 엔진
 {1,2,K_SOLID,  .20f,1.5f,85,   0,    6, 999,1},    // 6 폭죽(끄지 못함)
 {1,1,K_RCS,    .12f,0,   7,    0,    7, 999,1},    // 7 옆구리 분사기
 {1,1,K_WHEEL,  .35f,0,   14,   0,    8, 999,1},    // 8 팽이(돌림힘)
 {1,1,K_SEP,    .08f,0,   0,    0,    7, 999,1},    // 9 분리대
 {1,1,K_LEG,    .12f,0,   0,    0,    15,999,.4f},  // 10 다리
 {1,1,K_FIN,    .06f,0,   0,    0,    6, 999,1.6f}, // 11 날개
 {1,1,K_NOSE,   .05f,0,   0,    0,    5, 999,.35f}, // 12 고깔
 {1,1,K_BALLOON,.02f,0,   10,   0,    3, 60, 1},    // 13 풍선
 {1,1,K_FAN,    .15f,0,   9,    0,    5, 60, 1},    // 14 선풍기(공기에서만)
 {1,1,K_JUNK,   .10f,0,   0,    0,    12,9,  1},    // 15 고무 오리
 {1,2,K_JUNK,  2.40f,0,   0,    0,    10,110,1},    // 16 돌하르방
 {1,2,K_JUNK,  1.30f,0,   0,    0,    6, 45, 1},    // 17 냉장고
 {2,1,K_JUNK,  1.80f,0,   0,    0,    5, 55, 1},    // 18 피아노
 {1,1,K_JUNK,   .60f,0,   0,    0,    2, 17, 1},    // 19 수박
 {1,1,K_JUNK,   .08f,0,   0,    0,    4, 14, 5},    // 20 우산
 {1,1,K_JUNK,   .70f,0,   0,    0,    5, 26, 1},    // 21 변기
 {1,1,K_JUNK,   .35f,0,   0,    0,    3, 13, 1},    // 22 화분
 {2,1,K_JUNK,   .45f,0,   0,    0,    8, 24, 1},    // 23 이불
};
#define MAXP 48
#define GW 9
#define GH 13

typedef struct {
  int n; u8 type[MAXP]; signed char gx[MAXP],gy[MAXP]; u8 rot[MAXP]; // rot: 15도 단위 0..23
  float px[MAXP],py[MAXP];          // 몸 좌표에서 부품 중심
  u8 nadj[MAXP]; u8 adj[MAXP][12];
  u8 depth[MAXP];                   // 조종석까지 지나는 분리대 수
  u8 seg[MAXP];                     // 연료를 나눠 쓰는 묶음
  int nseg, core;
  float face[MAXP][4];              // 바람 맞는 면적: 오른쪽, 위, 왼쪽, 아래
  int nact; u8 act[MAXP];
  float topR;
} Design;

typedef struct { float fx,fy,tq, dfx,dtq, dfy; } ActF; // 최대일 때 힘/돌림힘, 신호 채널의 변화
#define NG 16
#define NH 12
#define NO 8
#define NPHASE ((NG+1)*NH+(NH+NG+1)*NO)
#define NPARAM (2*NPHASE)

typedef struct {
  Design *d;
  float x,y,a,vx,vy,w; float cx,cy; // 무게중심(세계), 몸 좌표에서 무게중심
  float m,I,t;
  u8 st[MAXP];       // 0 붙어 있음 1 떨어져 나감 2 부서짐 3 분리됨
  u8 blk[MAXP],lit[MAXP];
  float fuel[MAXP],thr[MAXP],sig[MAXP],gim[MAXP],cthr[MAXP];
  float segfuel[MAXP]; float fuel0;
  int step,phase,end,maxdepth; // end: 0 비행중 1 착륙 2 폭발/파손 3 지구에 주저앉음 4 우주 미아 5 시간 끝
  float restt,hmax,dmin,impact,upsum,wind,windph; int upn; float moont; int touched, nlost; float fuelAtSwitch, vAtSwitch;
  float ax,ay,al;    // 직전 비중력 가속도
  u32 rng; int dirty; int left; float hdead; int stagecd,swnow; float calm; int calmn; float fmid;
} Flight;

static float frand(u32*s){ u32 x=*s; x^=x<<13; x^=x>>17; x^=x<<5; *s=x; return (x>>8)*(1.f/16777216.f); }

static int blockedBy(const Design*d,const u8*st,int i){ // 분사구 바로 앞이 막혔나
  const PT*t=&T[d->type[i]]; float an=d->rot[i]*0.2617993878f; float ex=fsin(an),ey=-fcos(an); // 분사 방향
  for(int k=0;k<d->n;k++) if(k!=i&&st[k]==0){ const PT*q=&T[d->type[k]];
    for(float s=0.7f;s<3.2f;s+=0.25f){ float X=d->px[i]+ex*(s+ (t->h>1?0.5f:0)),Y=d->py[i]+ey*(s+(t->h>1?0.5f:0));
      if(fabs1(X-d->px[k])<q->w*0.5f-0.1f&&fabs1(Y-d->py[k])<q->h*0.5f-0.1f) return 1; } }
  return 0;
}

static int design_build(Design*d){ // type,gx,gy,rot 이 들어 있을 때 나머지를 채움. 조종석이 없으면 0
  signed char g[GH][GW]; for(int y=0;y<GH;y++)for(int x=0;x<GW;x++)g[y][x]=-1;
  d->core=-1; d->nact=0; d->topR=0;
  for(int i=0;i<d->n;i++){ const PT*t=&T[d->type[i]]; d->px[i]=d->gx[i]+t->w*0.5f; d->py[i]=d->gy[i]+t->h*0.5f;
    if(t->kind==K_CORE)d->core=i; d->nadj[i]=0;
    for(int b=0;b<t->h;b++)for(int a=0;a<t->w;a++){int X=d->gx[i]+a,Y=d->gy[i]+b; if(X<0||Y<0||X>=GW||Y>=GH||g[Y][X]>=0)return 0; g[Y][X]=i;}
    if(t->kind==K_ENGINE||t->kind==K_SOLID||t->kind==K_RCS||t->kind==K_WHEEL||t->kind==K_FAN)d->act[d->nact++]=i; }
  if(d->core<0)return 0;
  for(int i=0;i<d->n;i++){ const PT*t=&T[d->type[i]]; for(int k=0;k<4;k++)d->face[i][k]=0;
    for(int b=0;b<t->h;b++)for(int a=0;a<t->w;a++){ int X=d->gx[i]+a,Y=d->gy[i]+b; static const int dx[4]={1,0,-1,0},dy[4]={0,1,0,-1};
      for(int k=0;k<4;k++){int U=X+dx[k],V=Y+dy[k]; int o=(U<0||V<0||U>=GW||V>=GH)?-1:g[V][U]; if(o==i)continue;
        if(o<0||T[d->type[o]].kind==K_LEG){ d->face[i][k]+=t->drag*0.8f; }
        if(o>=0){int has=0;for(int q=0;q<d->nadj[i];q++)if(d->adj[i][q]==o)has=1; if(!has&&d->nadj[i]<12)d->adj[i][d->nadj[i]++]=o;} } } }
  // 깊이: 분리대를 몇 번 지나야 조종석에 닿나 (0-1 BFS 대신 반복 완화)
  for(int i=0;i<d->n;i++)d->depth[i]=255; d->depth[d->core]=0;
  for(int ch=1;ch;){ ch=0; for(int i=0;i<d->n;i++)if(d->depth[i]<255)for(int q=0;q<d->nadj[i];q++){int o=d->adj[i][q]; int c=d->depth[i]+(T[d->type[o]].kind==K_SEP);if(c<d->depth[o]){d->depth[o]=c;ch=1;}} }
  for(int i=0;i<d->n;i++)if(d->depth[i]==255)return 0; // 이어지지 않은 부품
  for(int i=0;i<d->n;i++)d->seg[i]=255; d->nseg=0;
  for(int i=0;i<d->n;i++)if(d->seg[i]==255&&T[d->type[i]].kind!=K_SEP){ int s=d->nseg++; d->seg[i]=s;
    for(int ch=1;ch;){ch=0;for(int k=0;k<d->n;k++)if(d->seg[k]==s)for(int q=0;q<d->nadj[k];q++){int o=d->adj[k][q];if(d->seg[o]==255&&T[d->type[o]].kind!=K_SEP){d->seg[o]=s;ch=1;}}} }
  for(int i=0;i<d->n;i++)if(d->seg[i]==255)d->seg[i]=d->nseg;
  return 1;
}

static void massprops(Flight*f){ // 무게중심이 옮겨 가도 몸은 그 자리에 있게 한다
  Design*d=f->d; float m=0,sx=0,sy=0; for(int s=0;s<=d->nseg;s++)f->segfuel[s]=0;
  f->maxdepth=0; f->left=0;
  for(int i=0;i<d->n;i++)if(!f->st[i]){ float q=T[d->type[i]].dry+f->fuel[i]; m+=q; sx+=q*d->px[i]; sy+=q*d->py[i];
    if(T[d->type[i]].kind==K_TANK)f->segfuel[d->seg[i]]+=f->fuel[i]; if(d->depth[i]>f->maxdepth)f->maxdepth=d->depth[i]; f->left++; }
  float nx=sx/m,ny=sy/m,I=0;
  for(int i=0;i<d->n;i++)if(!f->st[i]){ const PT*t=&T[d->type[i]]; float q=t->dry+f->fuel[i],X=d->px[i]-nx,Y=d->py[i]-ny; I+=q*(X*X+Y*Y+(t->w*t->w+t->h*t->h)/12.f); }
  float c=fcos(f->a),s=fsin(f->a),dx=nx-f->cx,dy=ny-f->cy, wx=c*dx-s*dy,wy=s*dx+c*dy;
  f->x+=wx; f->y+=wy; f->vx-=f->w*wy; f->vy+=f->w*wx;
  f->cx=nx;f->cy=ny;f->m=m;f->I=I;
}
static void refresh_block(Flight*f){ Design*d=f->d; for(int k=0;k<d->nact;k++){int i=d->act[k]; int kd=T[d->type[i]].kind; f->blk[i]=(!f->st[i]&&(kd==K_ENGINE||kd==K_SOLID))?blockedBy(d,f->st,i):0;} f->dirty=0; }

static void detach_loose(Flight*f,int how){ // 조종석에서 끊어진 것들
  Design*d=f->d; u8 r[MAXP]; for(int i=0;i<d->n;i++)r[i]=0; if(f->st[d->core])return; r[d->core]=1; u8 q[MAXP]; int a=0,b=0; q[b++]=d->core;
  while(a<b){int i=q[a++];for(int k=0;k<d->nadj[i];k++){int o=d->adj[i][k];if(!f->st[o]&&!r[o]){r[o]=1;q[b++]=o;}}}
  for(int i=0;i<d->n;i++)if(!f->st[i]&&!r[i]){f->st[i]=how; if(how!=3)f->nlost++;}
  f->dirty=1;
}
static void destroy(Flight*f,int i){ // 부서짐. 연료가 있으면 옆 부품까지 같이 터진다
  Design*d=f->d; if(f->st[i])return; f->st[i]=2; f->nlost++; f->dirty=1; int kd=T[d->type[i]].kind; float fu=(kd==K_TANK||kd==K_SOLID)?f->fuel[i]:0;
  if(fu>0.05f){ float r=0.9f+0.75f*fsqrt(fu); for(int k=0;k<d->n;k++)if(!f->st[k]){float X=d->px[k]-d->px[i],Y=d->py[k]-d->py[i];if(X*X+Y*Y<r*r)destroy(f,k);} }
}
static void do_stage(Flight*f){ Design*d=f->d; if(f->maxdepth<1||f->stagecd>0)return; int any=0;
  for(int i=0;i<d->n;i++)if(!f->st[i]&&d->depth[i]==f->maxdepth&&T[d->type[i]].kind==K_SEP){f->st[i]=3;any=1;}
  if(any){detach_loose(f,3);f->stagecd=8;massprops(f);refresh_block(f);} }

EXPORT int param_count(void){return NPARAM;}
static void flight_init(Flight*f,Design*d,u32 seed){
  u8*p=(u8*)f; for(unsigned i=0;i<sizeof(Flight);i++)p[i]=0; f->d=d; f->rng=seed*2654435761u+12345u; if(!f->rng)f->rng=1; for(int i=0;i<4;i++)frand(&f->rng);
  float fu=0; for(int i=0;i<d->n;i++){f->fuel[i]=T[d->type[i]].fuel;fu+=f->fuel[i];} f->fuel0=fu>0?fu:1;
  f->cx=0;f->cy=0; massprops(f); f->vx=f->vy=f->w=0;
  float lo=99; for(int i=0;i<d->n;i++){float b=d->gy[i]-(T[d->type[i]].kind==K_LEG?0.5f:0); if(b<lo)lo=b;}
  f->x=0; f->y=R_E+f->cy-lo+0.02f; f->a=(frand(&f->rng)-0.5f)*0.03f; f->wind=(frand(&f->rng)-0.5f)*16.f; f->windph=frand(&f->rng)*6.28f; f->dmin=GAP; f->impact=0;
  refresh_block(f);
}
static inline float hE(const Flight*f){return fsqrt(f->x*f->x+f->y*f->y)-R_E;}
static inline float hM(const Flight*f){float Y=f->y-MOON_Y;return fsqrt(f->x*f->x+Y*Y)-R_M;}

static void act_features(Flight*f,int i,ActF*o){ Design*d=f->d; const PT*t=&T[d->type[i]]; float X=d->px[i]-f->cx,Y=d->py[i]-f->cy;
  float an=d->rot[i]*0.2617993878f, ux=-fsin(an),uy=fcos(an); o->fx=o->fy=o->tq=o->dfx=o->dfy=o->dtq=0; if(f->st[i])return;
  switch(t->kind){
   case K_ENGINE: if(f->blk[i]||f->segfuel[d->seg[i]]<=0)return; o->fx=ux*t->thrust;o->fy=uy*t->thrust; o->tq=X*o->fy-Y*o->fx; o->dfx=-uy*t->thrust*t->gim;o->dfy=ux*t->thrust*t->gim; o->dtq=X*o->dfy-Y*o->dfx; return;
   case K_SOLID: if(f->blk[i]||f->fuel[i]<=0)return; o->fx=ux*t->thrust;o->fy=uy*t->thrust;o->tq=X*o->fy-Y*o->fx;return;
   case K_FAN: {float r=hE(f); r=r<AIR?fexp(-r/500.f):0; o->fx=ux*t->thrust*r;o->fy=uy*t->thrust*r;o->tq=X*o->fy-Y*o->fx;return;}
   case K_RCS: if(f->segfuel[d->seg[i]]<=0)return; o->dfx=t->thrust; o->dtq=-Y*t->thrust; return;
   case K_WHEEL: o->dtq=t->thrust; return; }
}

// ---------- 계기판: 조종사가 보는 숫자 ----------
static void observe(Flight*f,float*g,ActF*A,float*amaxo){
  Design*d=f->d; float ux,uy,h; float bx=-fsin(f->a),by=fcos(f->a);
  float SX=0,SY=0,ST=0,AU=0; for(int k=0;k<d->nact;k++){act_features(f,d->act[k],&A[k]); SX+=A[k].fx;SY+=A[k].fy;ST+=A[k].tq;AU+=fabs1(A[k].dtq);}
  float amax=fsqrt(SX*SX+SY*SY)/f->m; *amaxo=amax;
  float X=-f->x,Y=MOON_Y-f->y,D=fsqrt(X*X+Y*Y); if(!f->phase){ux=X/D;uy=Y/D;h=hE(f);}else{ux=-X/D;uy=-Y/D;h=D-R_M;}
  float vu=f->vx*ux+f->vy*uy, vl=f->vx*uy-f->vy*ux; // vl: 위를 볼 때 오른쪽으로
  g[0]=ux*by-uy*bx; g[1]=ux*bx+uy*by; g[2]=clampf(f->w*0.7f,-3,3); g[3]=vu*0.01f; g[4]=clampf(vl/15.f,-3,3); // g0: 몸이 왼쪽으로 기울면 +
  g[5]=f->phase?h/1500.f:h/3000.f; g[6]=f->phase?fexp(-h/50.f):(h<AIR?fexp(-h/500.f):0);
  int bs=-1; float lf=0,tot=0; for(int i=0;i<d->n;i++)if(!f->st[i]){tot+=f->fuel[i]; if(d->depth[i]==f->maxdepth)lf+=f->fuel[i];} (void)bs;
  g[7]=tot/f->fuel0*2-1; g[8]=(f->maxdepth>0&&lf<=0.02f)?1:0;
  if(f->phase){ float vd=-vu; float need=vd>0?vd*vd/(2*(h>1?h:1)):0; g[9]=clampf((need+G_M)/(amax>0.5f?amax:0.5f)*2-1,-1,3);} else g[9]=clampf(vl/(fabs1(vu)+10.f)*4,-2,2);
  g[10]=clampf(amax/15.f-1,-1,2); g[11]=clampf(ST/f->I/4.f,-3,3); g[12]=clampf(AU/f->I/2.f,0,2)-0.5f; g[13]=clampf(vu*0.1f,-1.5f,1.5f);
  float n=fsqrt(SX*SX+SY*SY)+1e-3f; g[14]=-SX/n; g[15]=f->maxdepth>0?1:0; // g14: 엔진 힘이 몸에서 비뚤어진 정도
}
// 신경망 하나가 계기판을 보고 "부품에게 줄 말" 8개를 만들고, 부품마다 자기 자리와 힘에 맞춰 알아듣는다.
static void apply_out(Flight*f,const ActF*A,const float*o){ Design*d=f->d;
  for(int k=0;k<d->nact;k++){ int i=d->act[k]; if(f->st[i])continue; const ActF*a=&A[k]; float im=1/(f->m*15.f), ii=1/(f->I*2.f);
    float u=o[0]*2+o[1]*a->fx*im*2+o[2]*a->fy*im*2+o[3]*clampf(a->tq*ii,-3,3)*2+ (T[d->type[i]].kind==K_SOLID?o[4]*2:0);
    float s=(o[5]*2*clampf(a->dtq*ii*3,-3,3)+o[6]*a->dfx*im*6)*3;
    f->cthr[i]=1/(1+fexp(-3*u)); f->sig[i]=clampf(s,-1,1); }
  if(o[7]>0.5f)do_stage(f);
}
static void pilot_net(Flight*f,const float*P){ float g[NG],am; ActF A[MAXP]; observe(f,g,A,&am); const float*w=P+(f->phase?NPHASE:0); float h[NH],o[NO];
  for(int j=0;j<NH;j++){float s=w[NG];for(int k=0;k<NG;k++)s+=w[k]*g[k];h[j]=ftanh(s);w+=NG+1;}
  for(int j=0;j<NO;j++){float s=w[NH+NG];for(int k=0;k<NH;k++)s+=w[k]*h[k];for(int k=0;k<NG;k++)s+=w[NH+k]*g[k];o[j]=s;w+=NH+NG+1;}
  apply_out(f,A,o);
}
// 원하는 세기와 돌림을 부품에 나눠 준다 (자동조종과 사람이 몰 때)
static void mix(Flight*f,const ActF*A,float thr,float alpha){ Design*d=f->d; float ST=0,AU=0,FREE=0; for(int k=0;k<d->nact;k++){ST+=A[k].tq; float q=fabs1(A[k].dtq); if(A[k].fx==0&&A[k].fy==0)FREE+=q; else AU+=q;}
  float need=alpha*f->I-ST*thr, cap=FREE+AU*thr, sg=cap>1e-3f?clampf(need/cap,-1,1):0, rest=need-sg*cap, opp=0;
  for(int k=0;k<d->nact;k++)if(A[k].tq*rest<0)opp+=fabs1(A[k].tq)*thr; float cut=opp>1e-3f?clampf(fabs1(rest)/opp,0,1):0;
  for(int k=0;k<d->nact;k++){int i=d->act[k]; f->cthr[i]=A[k].tq*rest<0?thr*(1-cut):thr; f->sig[i]=A[k].dtq>0?sg:-sg; }
}
// ---------- 비교용: 손으로 짠 자동조종 ----------
static void pilot_auto(Flight*f){ Design*d=f->d; float g[NG],am; ActF A[MAXP]; observe(f,g,A,&am);
  if(g[8]>0.5f){do_stage(f);observe(f,g,A,&am);}
  float SX=0,SY=0,FREE=0; for(int k=0;k<d->nact;k++){SX+=A[k].fx;SY+=A[k].fy; if(A[k].fx==0&&A[k].fy==0)FREE+=fabs1(A[k].dtq);}
  float X=-f->x,Y=MOON_Y-f->y,D=fsqrt(X*X+Y*Y),ux=X/D,uy=Y/D,h=hE(f); if(f->phase){ux=-ux;uy=-uy;h=D-R_M;}
  float bx=-fsin(f->a),by=fcos(f->a), vu=f->vx*ux+f->vy*uy, vl=f->vx*uy-f->vy*ux;
  // 1. 얼마나 세게: 이륙은 정한 속도까지 최대로, 착륙은 "지금 멈추기 시작해야 멈출 수 있는 속도"를 따라간다
  float thr; if(!f->phase){ float x=1-clampf(h/H_E,0,1),need=fsqrt(70.f*70+2*G_E*H_E/3*x*x*x); thr=vu<need?1:0; }
  else { float ac=am*0.8f-G_M,vs=fsqrt(2*(ac>0.3f?ac:0.3f)*0.6f*(h>3?h-3:0))+2.f; thr=clampf((-vu-vs)*0.6f+G_M/(am+0.1f),0,1); if(vu>-1&&h>3)thr=fabs1(vl)>10?0.5f:0; if(ux*bx+uy*by<0.5f&&h>150)thr=0; if(h<4+f->cy&&fabs1(vu)<2.5f)thr=0; }
  // 2. 어느 쪽으로: 옆으로 흐르면 반대로 조금 눕고, 엔진 힘이 비뚤면 그만큼 몸을 기울인다
  float n=fsqrt(SX*SX+SY*SY)+1e-3f, want=(f->phase&&h>40?clampf(vl/(vu<-4?-vu:4),-0.85f,0.85f):clampf(vl*0.04f,-0.3f,0.3f)*(thr>0.02f||f->phase))+SX/n, si=ux*by-uy*bx; if(ux*bx+uy*by<0)si=si>0?1.6f:-1.6f;
  float e=want-si, wd=clampf(1.3f*e,-0.9f,0.9f), alpha=clampf(2.5f*(wd-f->w),-3,3);
  if(thr<0.05f){ if(fabs1(e)<0.12f&&fabs1(f->w)<0.05f)alpha=0; if(fabs1(alpha)>0.3f&&FREE<0.1f*f->I)thr=0.2f; }
  mix(f,A,thr,alpha);
}

// ---------- 물리 한 걸음 ----------
static float fuel_total(const Flight*f){ float t=0;for(int i=0;i<f->d->n;i++)if(!f->st[i])t+=f->fuel[i]; return t; }
static void step_flight(Flight*f){ Design*d=f->d; float c=fcos(f->a),s=fsin(f->a); float FX=0,FY=0,TQ=0; float he=hE(f),hm=hM(f);
  int clamp=f->t<1.0f;
  // 조종 신호 -> 힘 (몸 좌표)
  float air=he<AIR?fexp(-he/500.f):0;
  for(int k=0;k<d->nact;k++){ int i=d->act[k]; if(f->st[i]){f->thr[i]=0;continue;} const PT*t=&T[d->type[i]]; float X=d->px[i]-f->cx,Y=d->py[i]-f->cy; float an=d->rot[i]*0.2617993878f;
    if(t->kind==K_WHEEL){TQ+=f->sig[i]*t->thrust;continue;}
    if(t->kind==K_RCS){ int sg=d->seg[i]; if(f->segfuel[sg]>0){float F=f->sig[i]*t->thrust;FX+=F;TQ+=-Y*F; float use=fabs1(F)/VE*DT; float r=1-use/f->segfuel[sg]; if(r<0)r=0; f->segfuel[sg]*=r; for(int q=0;q<d->n;q++)if(!f->st[q]&&d->seg[q]==sg&&T[d->type[q]].kind==K_TANK)f->fuel[q]*=r; f->thr[i]=f->sig[i];} else f->thr[i]=0; continue;}
    float F=0;
    if(t->kind==K_SOLID){ if(!f->lit[i]&&f->cthr[i]>0.6f&&!f->blk[i])f->lit[i]=1; if(f->lit[i]&&f->fuel[i]>0){F=t->thrust;f->fuel[i]-=F/VE*DT*1.15f;if(f->fuel[i]<0)f->fuel[i]=0;f->thr[i]=1;}else f->thr[i]=0; }
    else { float w=f->cthr[i]; if(w<0.06f)w=0; float dv=clampf(w-f->thr[i],-DT*3,DT*3); f->thr[i]+=dv; float gd=clampf(f->sig[i]*t->gim-f->gim[i],-DT*0.9f,DT*0.9f); f->gim[i]+=gd;
      if(t->kind==K_FAN)F=t->thrust*f->thr[i]*air;
      else { int sg=d->seg[i]; if(f->blk[i]||f->segfuel[sg]<=0){f->thr[i]=0;} else { F=t->thrust*f->thr[i]; float use=F/VE*DT; float r=1-use/f->segfuel[sg]; if(r<=0.0005f)r=0; f->segfuel[sg]*=r; for(int q=0;q<d->n;q++)if(!f->st[q]&&d->seg[q]==sg&&T[d->type[q]].kind==K_TANK)f->fuel[q]*=r; } } }
    if(F>0){ an+=f->gim[i]; float ux=-fsin(an)*F,uy=fcos(an)*F; FX+=ux;FY+=uy;TQ+=X*uy-Y*ux; } }
  // 바람과 공기
  if(air>0){ float wn=f->wind*(0.6f+0.4f*fsin(f->t*0.8f+f->windph))*clampf(he/60.f,0,1); float rvx=f->vx-wn,rvy=f->vy; float bvx=c*rvx+s*rvy,bvy=-s*rvx+c*rvy; float q=0.5f*0.0012f*air;
    for(int i=0;i<d->n;i++)if(!f->st[i]){ float X=d->px[i]-f->cx,Y=d->py[i]-f->cy; float ux=bvx-f->w*Y,uy=bvy+f->w*X; const float*fa=d->face[i];
      float px=-q*ux*fabs1(ux)*(ux>0?fa[0]:fa[2]), py=-q*uy*fabs1(uy)*(uy>0?fa[1]:fa[3]); int kd=T[d->type[i]].kind;
      if(kd==K_FIN){px*=2.2f;py*=0.15f;}
      if(kd==K_BALLOON){ float B=T[d->type[i]].thrust*air; px+=s*B; py+=c*B; }
      FX+=px;FY+=py;TQ+=X*py-Y*px; } }
  float ax=(c*FX-s*FY)/f->m, ay=(s*FX+c*FY)/f->m, al=TQ/f->I; f->ax=ax;f->ay=ay;f->al=al;
  float D=he+R_E; if(he<H_E){float q=1-(he>0?he:0)/H_E;float gg=G_E*q*q;ax-=gg*f->x/D;ay-=gg*f->y/D;}
  if(hm<H_M){float q=1-(hm>0?hm:0)/H_M;float gg=G_M*q*q;float Dm=hm+R_M;ax-=gg*f->x/Dm;ay-=gg*(f->y-MOON_Y)/Dm;}
  if(clamp){ f->t+=DT; f->step++; return; }
  f->vx+=ax*DT;f->vy+=ay*DT;f->w+=al*DT; if(f->w>25)f->w=25;if(f->w<-25)f->w=-25;
  f->x+=f->vx*DT;f->y+=f->vy*DT;f->a+=f->w*DT;
  // 땅에 닿기
  int ground=0; float H=he<hm?he:hm; if(H<16){ int moon=hm<he; float CX=0,CY=moon?MOON_Y:0,R=moon?R_M:R_E; c=fcos(f->a);s=fsin(f->a); float push=0,nxp=0,nyp=0;
    for(int pass=0;pass<2;pass++) for(int i=0;i<d->n;i++)if(!f->st[i]){ const PT*t=&T[d->type[i]]; float hw=t->w*0.5f,hh=t->h*0.5f; int leg=t->kind==K_LEG;
      for(int q=0;q<4;q++){ float bx=d->px[i]-f->cx+((q&1)?hw:-hw)*(leg?1.15f:1),by=d->py[i]-f->cy+((q&2)?hh:-hh-(leg?0.5f:0)); float rx=c*bx-s*by,ry=s*bx+c*by; float wx=f->x+rx-CX,wy=f->y+ry-CY; float r2=wx*wx+wy*wy; if(r2>=R*R)continue;
        float r=fsqrt(r2),nx=wx/r,ny=wy/r,pen=R-r; float vx=f->vx-f->w*ry,vy=f->vy+f->w*rx; float vn=vx*nx+vy*ny; ground=1;
        if(moon&&!f->touched){f->touched=1;f->impact=-vn;f->moont=f->t;}
        if(-vn>t->tol){ destroy(f,i); f->vx+=nx*(-vn)*0.12f*t->dry/f->m; f->vy+=ny*(-vn)*0.12f*t->dry/f->m; if(f->st[d->core]){f->end=2;return;} break; }
        if(pen>push){push=pen;nxp=nx;nyp=ny;}
        if(vn<0){ float rn=rx*ny-ry*nx; float jn=-vn*(1.f+(leg?0:0.12f))/(1/f->m+rn*rn/f->I); float tx=-ny,ty=nx; float vt=vx*tx+vy*ty,rt=rx*ty-ry*tx; float jt=-vt/(1/f->m+rt*rt/f->I); float mu=0.7f*jn; jt=clampf(jt,-mu,mu);
          float jx=jn*nx+jt*tx,jy=jn*ny+jt*ty; f->vx+=jx/f->m;f->vy+=jy/f->m;f->w+=(rx*jy-ry*jx)/f->I; } } }
    if(push>0){float q=push>0.02f?(push-0.01f)*0.4f:0; if(q>0.5f)q=push;f->x+=nxp*q;f->y+=nyp*q;} }
  // 떨어져 나가기: 부품이 느끼는 힘이 테이프보다 세면 뜯긴다
  if(f->step%CTRL==2){ for(int i=0;i<d->n;i++)if(!f->st[i]&&T[d->type[i]].tape<900){ float X=d->px[i]-f->cx,Y=d->py[i]-f->cy; c=fcos(f->a);s=fsin(f->a); float bx=c*f->ax+s*f->ay-f->al*Y-f->w*f->w*X, by=-s*f->ax+c*f->ay+f->al*X-f->w*f->w*Y;
      float L=T[d->type[i]].dry*fsqrt(bx*bx+by*by); if(air>0){float v2=f->vx*f->vx+f->vy*f->vy; L+=0.0006f*air*v2*T[d->type[i]].drag;} if(L>T[d->type[i]].tape){f->st[i]=1;f->nlost++;f->dirty=1;} }
    if(he>AIR)for(int i=0;i<d->n;i++)if(!f->st[i]&&T[d->type[i]].kind==K_BALLOON){f->st[i]=2;f->nlost++;f->dirty=1;} }
  if(f->dirty){ detach_loose(f,1); massprops(f); refresh_block(f); }
  f->t+=DT; f->step++; if(f->stagecd>0&&f->step%CTRL==0)f->stagecd--;
  // 기록과 끝
  he=hE(f);hm=hM(f); if(he>f->hmax)f->hmax=he; if(hm<f->dmin)f->dmin=hm;
  if(!f->phase&&f->fmid==0&&hm<GAP*0.7f)f->fmid=fuel_total(f)/f->fuel0;
  if(!f->phase&&hm<SWITCH){f->phase=1;f->swnow=1;f->fuelAtSwitch=0;for(int i=0;i<d->n;i++)if(!f->st[i])f->fuelAtSwitch+=f->fuel[i]; f->vAtSwitch=fsqrt(f->vx*f->vx+f->vy*f->vy);}
  float sp=fsqrt(f->vx*f->vx+f->vy*f->vy);
  if(f->touched){ f->calmn++; if(ground&&hm<he)f->calm+=fexp(-sp-1.5f*fabs1(f->w)); } // 닿은 뒤에 얼마나 가만히 있나
  if(ground&&sp<0.35f&&fabs1(f->w)<0.12f)f->restt+=DT; else f->restt=0;
  if(f->restt>1.2f){ if(hm<he){f->end=1;} else if(f->restt>2.5f||f->hmax>25)f->end=3; }
  if(f->t>TMAX)f->end=5;
  if(he>GAP+2*R_M+2500||fabs1(f->x)>4500)f->end=4;
  if(f->step%50==0&&!f->end){ float tot=0;for(int i=0;i<d->n;i++)if(!f->st[i])tot+=f->fuel[i]; if(tot<0.01f&&he>H_E&&hm>H_M){ float X=-f->x,Y=MOON_Y-f->y; if(f->vx*X+f->vy*Y<=0)f->end=4; } }
}
static void tick_flight(Flight*f,const float*P){ // 조종 한 번 + 물리 5걸음. P가 0이면 손으로 짠 자동조종
  if(f->end)return; massprops(f); if(P)pilot_net(f,P); else pilot_auto(f);
  { float X=-f->x,Y=MOON_Y-f->y,D=fsqrt(X*X+Y*Y); float up=(X*-fsin(f->a)+Y*fcos(f->a))/D; if(!f->phase){if(f->t<18&&f->hmax>3){f->upsum+=up;f->upn++;}} else if(!f->touched){f->upsum-=clampf(up,-1,1)+0.05f*clampf(fabs1(f->w),0,20);f->upn++;} }
  for(int k=0;k<CTRL&&!f->end;k++)step_flight(f);
}
// ---------- 점수 ----------
static int stage_of(const Flight*f){ // 0 못 뜸 1 발사대 떠남 2 똑바로 1km 3 우주 4 달 도착 5 살아서 착륙 6 서서 착륙
  int s=0; if(f->hmax>20)s=1; if(f->hmax>1000)s=2; if(f->hmax>AIR)s=3; if(f->dmin<60)s=4; if(f->end==1)s=5;
  if(s==5){ float X=f->x,Y=f->y-MOON_Y,D=fsqrt(X*X+Y*Y); if((X*-fsin(f->a)+Y*fcos(f->a))/D>0.85f)s=6; } return s; }
static float bodyup_moon(const Flight*f){ float X=f->x,Y=f->y-MOON_Y,D=fsqrt(X*X+Y*Y); return (X*-fsin(f->a)+Y*fcos(f->a))/D; }
// 이륙 담당의 점수: 달 앞에 연료를 남기고, 똑바로, 너무 빠르지 않게 데려다 놓기
static int rookie; // 갓난 조종사가 배우는 중인가. 이때만 연료 아끼기를 더 쳐 준다
static float score_launch(const Flight*f){ float h=f->hmax; float s=0.7f*clampf(h/25.f,0,1)+0.7f*clampf(h/200.f,0,1)+0.8f*clampf(h/1000.f,0,1)+4*(1-f->dmin/GAP)+1.0f*f->upsum/150.f-0.03f*f->nlost;
  if(rookie)s+=2*f->fmid; // 중간까지 연료를 얼마나 아꼈나
  if(f->phase){ s+=1+(rookie?6:4)*f->fuelAtSwitch/f->fuel0; float X=-f->x,Y=MOON_Y-f->y,D=fsqrt(X*X+Y*Y),v=f->vAtSwitch+1e-3f; float al=(f->vx*X+f->vy*Y)/D; float miss=fabs1(f->vx*Y-f->vy*X)/v; // 이대로 가면 달 중심에서 얼마나 빗나가나
    s+=al>0?1.5f*fexp(-(miss*miss)/(250.f*250)):-1; if(rookie){if(v>55)s-=(v-55)*0.025f;}else if(v>95)s-=(v-95)*0.02f; if(v<45)s-=(45-v)*0.03f; s-=0.25f*clampf(fabs1(f->w)-0.15f,0,4); }
  return s; }
// 착륙 담당의 점수: 세우고, 줄이고, 살살 닿아 멈추기
static float score_land(const Flight*f){ float s=1.5f*(1-f->dmin/SWITCH); if(f->upn>0)s+=1.0f*f->upsum/f->upn;
  if(f->touched){ s+=1+2*fexp(-f->impact/40.f)+4*fexp(-f->impact/9.f); if(!f->st[f->d->core])s+=1+3*f->calm/(f->calmn+1); }
  if(f->end==1){ s+=5+(bodyup_moon(f)>0.85f)+0.5f*fuel_total(f)/f->fuel0-0.08f*f->nlost; }
  return s; }
