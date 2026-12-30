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
#define HALFMAX 32
#define NSNAP 6
typedef struct { Design d; ES a,b; int gen,half,kw,hasB,nsnap,scratch; u32 seed; Flight snap[NSNAP]; float FA[2*HALFMAX],FB[2*HALFMAX]; int stage[2*HALFMAX]; } Learner;
static void learner_begin(Learner*L,const float*start,u32 seed,float sig,float lr,int half,int kw){ // start가 0이면 갓난 조종사
  L->gen=0;L->half=half;L->kw=kw;L->nsnap=0;L->hasB=start!=0;L->seed=seed;L->scratch=start==0; ES*e[2]={&L->a,&L->b}; u32 r=mixs(seed+99);
  for(int q=0;q<2;q++){ for(int i=0;i<NP;i++){e[q]->mu[i]=start?start[q*NP+i]:(i<(NG+1)*NH?0.3f:0.05f)*gauss12(&r);e[q]->m1[i]=e[q]->m2[i]=0;} e[q]->n=0;e[q]->sig=sig;e[q]->lr=lr;e[q]->wd=0.0005f; } }
static void learner_mean(const Learner*L,float*P){ for(int i=0;i<NP;i++){P[i]=L->a.mu[i];P[NP+i]=L->hasB?L->b.mu[i]:L->a.mu[i];} }
static u32 pad_seed(const Learner*L,int k){ return L->seed*131+L->gen*17+k+1; }
static void learner_snap(Learner*L){ // 평균 두뇌로 달 앞까지 가 본다. 도착하면 그 순간을 저장
  Flight f; for(int k=0;k<2;k++){ flight_init(&f,&L->d,pad_seed(L,k+7)); run_launch(&f,L->a.mu); if(f.phase&&!f.end){ to_landing(&f); L->snap[(L->gen*2+k)%NSNAP]=f; if(L->nsnap<NSNAP){L->snap[L->nsnap]=f;L->nsnap++;} if(!L->hasB){L->hasB=1;for(int i=0;i<NP;i++){L->b.mu[i]=L->a.mu[i];L->b.m1[i]=L->b.m2[i]=0;}L->b.n=0;} } } }
static void learner_eval(Learner*L,int i){ // i번 쌍둥이를 날려 본다
  float p[NPARAM]; Flight f; u32 s=L->seed*7919+L->gen*2017+i/2; perturb(L->a.mu,p,s,(i&1)?-L->a.sig:L->a.sig); float t=0; for(int k=0;k<L->kw;k++){flight_init(&f,&L->d,pad_seed(L,k));t+=run_launch(&f,p);} L->FA[i]=t;
  L->FB[i]=0; if(L->nsnap){ perturb(L->b.mu,p+NP,s+5000000,(i&1)?-L->b.sig:L->b.sig); t=0; for(int k=0;k<L->kw;k++){f=L->snap[(L->gen+k*3)%L->nsnap];f.d=&L->d;t+=run_land(&f,p);} L->FB[i]=t; } }
static void learner_update(Learner*L){ int P=2*L->half; float U[2*HALFMAX]; u32 s=L->seed*7919+L->gen*2017;
  for(int q=0;q<2;q++){ if(q&&!L->nsnap)break; ES*e=q?&L->b:&L->a; for(int i=0;i<P;i++)U[i]=0; rank_util(q?L->FB:L->FA,U,P,1); es_begin(e); for(int h=0;h<L->half;h++)es_add(e,s+h+(q?5000000:0),U[2*h]-U[2*h+1]); es_step(e,P); }
  L->gen++; }
