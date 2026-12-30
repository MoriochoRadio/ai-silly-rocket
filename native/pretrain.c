// 경력 조종사 훈련: 물리로 가능한 무작위 로켓을 끝없이 바꿔 가며 신경망 두 개(이륙, 착륙)를 진화 전략으로 기른다.
// 사용: pretrain 분 출력 [시작파일|-] [sigma] [lr] [로켓 시작번호]
#include "common.h"
#include "../src/budget.c"
#include "../src/learn.c"
#define NTH 4
static int HALF=96,KD=12; static ES A,B; static int copied; static Design*Ds; static Flight*Snap,*Pad; static int have[64]; static float*FA,*FB; static int job; static u32 sd; static pthread_barrier_t b0,b1; static int doA=1,doB=1;
static void*wk(void*a){ float p[NPARAM]; Flight f; for(;;){ pthread_barrier_wait(&b0); for(;;){ int j=__sync_fetch_and_add(&job,1); if(j>=4*HALF)break; int part=j>=2*HALF, i=j%(2*HALF); ES*e=part?&B:&A; if(part?!doB:!doA)continue; perturb(e->mu,p+(part?NP:0),sd+i/2+part*100000,(i&1)?-e->sig:e->sig);
   for(int k=0;k<KD;k++){ if(!part){f=Pad[k];FA[i*KD+k]=run_launch(&f,p);} else if(have[k]){f=Snap[k];FB[i*KD+k]=run_land(&f,p);} } } pthread_barrier_wait(&b1);} }
int feasible(Design*d,u32 s,float silly){Budget b;if(!random_design(d,s,silly))return 0;budget(d,&b);return b.code==0&&b.left>0.04f;}
static void evalu(const char*tag,const float*P){ int st[2][7]={{0}};int n[2]={0};int as[2][7]={{0}};for(int q=0;q<2;q++)for(int i=0;n[q]<150;i++){static Design d;if(!feasible(&d,50000000+i,q?0.9f:0.1f))continue;n[q]++;static Flight f;for(int k=0;k<2;k++){flight_init(&f,&d,k+1);while(!f.end)tick_flight(&f,P);int s=stage_of(&f);for(int z=0;z<=s;z++)st[q][z]++;} flight_init(&f,&d,1);while(!f.end)tick_flight(&f,0);int s=stage_of(&f);for(int z=0;z<=s;z++)as[q][z]++;}
 printf("%s",tag);for(int q=0;q<2;q++){printf(" | %s",q?"silly":"plain");for(int z=1;z<7;z++)printf(" %.2f",st[q][z]/300.f);printf(" (auto %.2f %.2f)",as[q][4]/150.f,as[q][5]/150.f);}puts("");fflush(stdout);}
int main(int c,char**v){ double MIN=atof(v[1]);const char*out=v[2];float P[NPARAM];u32 r=5;for(int i=0;i<NPARAM;i++)P[i]=(i%NP<(NG+1)*NH?0.3f:0.05f)*gauss(&r);if(c>3&&v[3][0]!='-'){FILE*f=fopen(v[3],"rb");if(fread(P,4,NPARAM,f)!=NPARAM)return 1;fclose(f);} if(c>7&&v[7][0]=='c')memcpy(P+NP,P,4*NP); memcpy(A.mu,P,4*NP);memcpy(B.mu,P+NP,4*NP); float SIG=c>4?atof(v[4]):.08f,LR=c>5?atof(v[5]):.02f; u32 ds=c>6?atoi(v[6]):1;
 A.sig=B.sig=SIG;A.wd=B.wd=0.0005f; Ds=malloc(sizeof(Design)*KD);Snap=malloc(sizeof(Flight)*KD);Pad=malloc(sizeof(Flight)*KD);FA=malloc(8*HALF*KD);FB=malloc(8*HALF*KD);pthread_barrier_init(&b0,0,NTH+1);pthread_barrier_init(&b1,0,NTH+1);pthread_t t;for(int i=0;i<NTH;i++)pthread_create(&t,0,wk,0);
 double t0=now(),last=t0; float av[2]={0,0}; for(int g=0;;g++){ double el=(now()-t0)/60;if(el>MIN)break; A.lr=B.lr=LR*(1-0.85f*el/MIN); memcpy(P,A.mu,4*NP);memcpy(P+NP,B.mu,4*NP); int hv=0;
  for(int k=0;k<KD;k++){ for(int tr=0;tr<6;tr++){ float sl=(k&1)?0.9f*frand(&r)+0.05f:0.15f;while(!feasible(&Ds[k],ds++,sl)){} flight_init(&Pad[k],&Ds[k],ds); Snap[k]=Pad[k]; run_launch(&Snap[k],P); have[k]=Snap[k].phase&&!Snap[k].end; if(have[k]){to_landing(&Snap[k]);hv++;break;} if(k>=KD/2)break; } }
  sd=g*1000003+17; job=0; pthread_barrier_wait(&b0);pthread_barrier_wait(&b1); int PP=2*HALF; static float U[1024];
  if(doA){memset(U,0,sizeof U);for(int k=0;k<KD;k++){rank_util(FA+k,U,PP,KD);for(int i=0;i<PP;i++)av[0]=av[0]*.9998f+.0002f*FA[i*KD+k];}es_begin(&A);for(int h=0;h<HALF;h++)es_add(&A,sd+h,(U[2*h]-U[2*h+1])/KD);es_step(&A,PP);}
  if(doB&&hv>=3&&!copied&&(c<=3||v[3][0]=='-')){copied=1;memcpy(B.mu,A.mu,4*NP);continue;}
  if(doB&&hv&&(copied||c>3)){memset(U,0,sizeof U);for(int k=0;k<KD;k++)if(have[k]){rank_util(FB+k,U,PP,KD);for(int i=0;i<PP;i++)av[1]=av[1]*.9998f+.0002f*FB[i*KD+k];}es_begin(&B);for(int h=0;h<HALF;h++)es_add(&B,sd+h+100000,(U[2*h]-U[2*h+1])/hv);es_step(&B,PP);}
  if(now()-last>25){last=now();memcpy(P,A.mu,4*NP);memcpy(P+NP,B.mu,4*NP);char s[90];sprintf(s,"%.1fmin g%d A%.2f B%.2f",el,g,av[0],av[1]);evalu(s,P);FILE*f=fopen(out,"wb");fwrite(P,4,NPARAM,f);fclose(f);} }
 memcpy(P,A.mu,4*NP);memcpy(P+NP,B.mu,4*NP);evalu("end",P);FILE*f=fopen(out,"wb");fwrite(P,4,NPARAM,f);fclose(f);_exit(0);}
