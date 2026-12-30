// 배우기: 이륙 담당과 착륙 담당을 따로 기르는 진화 전략(ES).
// 한 세대: 평균 두뇌를 조금씩 비튼 쌍둥이들을 날려 보고, 잘 난 쪽으로 평균을 옮긴다.
// 착륙 담당은 실제 비행이 달 앞에 도착한 순간(스냅숏)에서 이어서 연습한다.
#define NP NPHASE
typedef struct { float mu[NP],m1[NP],m2[NP],g[NP]; int n; float sig,lr,wd; } ES;
static u32 mixs(u32 a){ a^=a>>16;a*=0x7feb352d;a^=a>>15;a*=0x846ca68b;a^=a>>16;return a?a:1; }
static float gauss12(u32*s){ // 중심극한정리로 만든 정규 비슷한 난수(표준편차 1)
  float x=0; for(int k=0;k<4;k++){u32 v=*s;v^=v<<13;v^=v>>17;v^=v<<5;*s=v; x+=(v&0xffff)*(1.f/65536)+(v>>16)*(1.f/65536);} return (x-4)*1.2247449f; }
static void perturb(const float*mu,float*out,u32 seed,float s){ u32 r=mixs(seed); for(int i=0;i<NP;i++)out[i]=mu[i]+s*gauss12(&r); }
static float run_launch(Flight*f,const float*P){ while(!f->end&&!f->phase)tick_flight(f,P); return score_launch(f); }
static float run_land(Flight*f,const float*P){ while(!f->end)tick_flight(f,P); return score_land(f); }
static void to_landing(Flight*f){ f->upsum=0;f->upn=0;f->swnow=0; }
static void es_begin(ES*e){ for(int i=0;i<NP;i++)e->g[i]=0; }
static void es_add(ES*e,u32 seed,float w){ u32 r=mixs(seed); for(int i=0;i<NP;i++)e->g[i]+=w*gauss12(&r); }
static float fpowi(float b,int n){ float r=1; while(n){if(n&1)r*=b;b*=b;n>>=1;} return r; }
static void es_step(ES*e,int P){ e->n++; float c1=1-fpowi(.9f,e->n),c2=1-fpowi(.99f,e->n); for(int i=0;i<NP;i++){ float q=e->g[i]/(P*e->sig)-e->wd*e->mu[i]; e->m1[i]=.9f*e->m1[i]+.1f*q; e->m2[i]=.99f*e->m2[i]+.01f*q*q; e->mu[i]+=e->lr*(e->m1[i]/c1)/(fsqrt(e->m2[i]/c2)+1e-7f); } }
static void rank_util(const float*F,float*U,int P,int stride){ // 순위 점수를 U에 더한다 (같은 점수는 같은 순위)
  for(int i=0;i<P;i++){ int lo=0,eq=0; for(int j=0;j<P;j++){ if(F[j*stride]<F[i*stride])lo++; else if(F[j*stride]==F[i*stride])eq++; } U[i]+=(lo+(eq-1)*0.5f)/(P-1)-0.5f; } }

// ---------- 로켓 한 대를 놓고 그 자리에서 배우기 ----------
#define HALFMAX 64
#define NSNAP 6
typedef struct { Design d; ES a,b; int gen,half,kw,hasB,nsnap,scratch; float sigB,lrB,lam; int stuck; u32 seed; Flight snap[NSNAP]; float FA[2*HALFMAX],FB[2*HALFMAX]; int stage[2*HALFMAX]; } Learner;
static void learner_begin(Learner*L,const float*start,u32 seed,float sig,float lr,int half,int kw){ // start가 0이면 갓난 조종사
  L->gen=0;L->half=half;L->kw=kw;L->nsnap=0;L->hasB=start!=0;L->seed=seed;L->scratch=start==0;L->stuck=0; L->sigB=sig; L->lrB=lr; L->lam=1; ES*e[2]={&L->a,&L->b}; u32 r=mixs(seed+99);
  for(int q=0;q<2;q++){ for(int i=0;i<NP;i++){e[q]->mu[i]=start?start[q*NP+i]:(i<(NG+1)*NH?0.3f:0.05f)*gauss12(&r);e[q]->m1[i]=e[q]->m2[i]=0;} e[q]->n=0;e[q]->sig=sig;e[q]->lr=lr;e[q]->wd=0.0005f; } }
static void learner_mean(const Learner*L,float*P){ for(int i=0;i<NP;i++){P[i]=L->a.mu[i];P[NP+i]=L->hasB?L->b.mu[i]:L->a.mu[i];} }
static u32 pad_seed(const Learner*L,int k){ return L->seed*131+L->gen*17+k+1; }
// 쉬운 연습: lam이 작을수록 달 바로 위에서 천천히, 똑바로 시작한다. 1이면 실제로 도착한 그대로.
static void ease(Flight*f,float lam,u32*r){ if(lam>=0.999f)return; float X=f->x,Y=f->y-MOON_Y,D=fsqrt(X*X+Y*Y),ux=X/D,uy=Y/D; float h=14+(SWITCH-14)*lam*lam; float sp=fsqrt(f->vx*f->vx+f->vy*f->vy), v=fsqrt(2*1.6f*h)*(0.3f+0.5f*lam); if(v>sp)v=sp;
  float vl=(f->vx*uy-f->vy*ux)*lam, vu=-v; f->x=ux*(R_M+h);f->y=MOON_Y+uy*(R_M+h); f->vx=ux*vu+uy*vl;f->vy=uy*vu-ux*vl; float bx=-fsin(f->a),by=fcos(f->a),s=ux*by-uy*bx,c=ux*bx+uy*by; // 몸이 위쪽에서 기운 각도를 lam배로
  float off=c>0?s*(1.2f):(s>0?3.14159f-s:-3.14159f-s); f->a+=-off+off*lam+(frand(r)-0.5f)*0.3f; f->w*=lam; f->dmin=h;
  float want=0.25f*(1-lam); if(rookie){ for(int i=0;i<f->d->n;i++)if(!f->st[i]&&T[f->d->type[i]].kind==K_TANK){float q=T[f->d->type[i]].fuel*want; if(f->fuel[i]<q)f->fuel[i]=q;} massprops(f); f->dirty=1; } } // 갓난 조종사의 쉬운 연습에서는 연료도 조금 채워 준다
static void learner_level(Learner*L);
static void learner_snap(Learner*L){ // 평균 두뇌로 달 앞까지 가 본다. 도착하면 그 순간을 저장
  Flight f; rookie=L->scratch; for(int k=0;k<2;k++){ flight_init(&f,&L->d,pad_seed(L,k+7)); run_launch(&f,L->a.mu); if(f.phase&&!f.end){ to_landing(&f); L->snap[(L->gen*2+k)%NSNAP]=f; if(L->nsnap<NSNAP){L->snap[L->nsnap]=f;L->nsnap++;} if(!L->hasB){L->hasB=1;for(int i=0;i<NP;i++){L->b.mu[i]=L->a.mu[i];L->b.m1[i]=L->b.m2[i]=0;}L->b.n=0;L->b.sig=L->sigB;L->b.lr=L->lrB;L->lam=0.02f;} } }
  learner_level(L);
  if(L->scratch&&L->hasB){ if(L->lam>0.35f)L->stuck=0; else if(++L->stuck>=60){ L->stuck=0; for(int i=0;i<NP;i++){L->b.mu[i]=L->a.mu[i];L->b.m1[i]=L->b.m2[i]=0;} L->b.n=0; L->lam=0.02f; } } } // 갓난 착륙 담당이 60세대 동안 막혀 있으면 이륙 담당을 다시 베껴 새로 시작한다
static void land_start(Learner*L,Flight*f,int k){ *f=L->snap[(L->gen+k*3)%L->nsnap]; f->d=&L->d; u32 r=mixs(L->seed*31+L->gen*977+k*7+5); float u=frand(&r); ease(f,k&1?1:L->lam*(0.7f+0.3f*u),&r); } // 절반은 실제 도착한 그대로
// 평균 두뇌가 지금 단계를 해내면 조금 더 멀리서, 못하면 조금 더 가까이서 연습한다
static void learner_level(Learner*L){ if(!L->nsnap)return; int ok=0; for(int k=0;k<2;k++){ Flight f; land_start(L,&f,k*2); f.rng+=k*77; run_land(&f,L->b.mu-NP); ok+=f.end==1; } L->lam+=ok==2?0.05f:ok==1?0.01f:-0.025f; L->lam=clampf(L->lam,0.02f,1); }
static void learner_eval(Learner*L,int i){ // i번 쌍둥이를 날려 본다
  float p[NPARAM]; Flight f; rookie=L->scratch; u32 s=L->seed*7919+L->gen*2017+i/2; perturb(L->a.mu,p,s,(i&1)?-L->a.sig:L->a.sig); float t=0; for(int k=0;k<L->kw;k++){flight_init(&f,&L->d,pad_seed(L,k));t+=run_launch(&f,p);} L->FA[i]=t;
  L->FB[i]=0; if(L->nsnap){ perturb(L->b.mu,p+NP,s+5000000,(i&1)?-L->b.sig:L->b.sig); t=0; for(int k=0;k<L->kw;k++){land_start(L,&f,k);t+=run_land(&f,p);} L->FB[i]=t; } }
static void learner_update(Learner*L){ int P=2*L->half; float U[2*HALFMAX]; u32 s=L->seed*7919+L->gen*2017;
  for(int q=0;q<2;q++){ if(q&&!L->nsnap)break; ES*e=q?&L->b:&L->a; for(int i=0;i<P;i++)U[i]=0; rank_util(q?L->FB:L->FA,U,P,1); es_begin(e); for(int h=0;h<L->half;h++)es_add(e,s+h+(q?5000000:0),U[2*h]-U[2*h+1]); es_step(e,P); }
  L->gen++; }
