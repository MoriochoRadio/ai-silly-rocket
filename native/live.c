// 브라우저에서 할 "그 자리에서 배우기"를 미리 재 본다. START=로켓 시작번호 live 신경망|- [sigma] [lr] [half] [kw] [세대] [대수]
#include "common.h"
#include "../src/budget.c"
#include "../src/learn.c"
static float P0[NPARAM];static int net,HALF=16,KW=2,GENS=300,N=16;static float SIG=.08f,LR=.03f;static int nx;static struct{int seed,q;int f1,fspace,fmoon,f50;float r0,r1,rbest,au;}J[256];static pthread_mutex_t mx=PTHREAD_MUTEX_INITIALIZER;
static float rate(Design*d,const float*P,int n){Flight f;int s=0;for(int k=0;k<n;k++){flight_init(&f,d,700000+k);while(!f.end)tick_flight(&f,P);s+=f.end==1;}return s/(float)n;}
static float perturbP[1];
static void one(int j){Learner*L=calloc(1,sizeof*L);static __thread Flight f;Budget b;(void)perturbP;random_design(&L->d,J[j].seed,J[j].q?.9f:.1f);pthread_mutex_lock(&mx);budget(&L->d,&b);pthread_mutex_unlock(&mx);learner_begin(L,net?P0:0,J[j].seed,SIG,LR,HALF,KW);float P[NPARAM];J[j].f1=J[j].f50=J[j].fmoon=J[j].fspace=-1;learner_mean(L,P);J[j].r0=rate(&L->d,P,40);J[j].au=rate(&L->d,0,40);int fl=0;
 for(int g=0;g<GENS;g++){learner_snap(L);for(int i=0;i<2*HALF;i++)learner_eval(L,i);learner_update(L);fl+=2*HALF*KW*(L->nsnap?2:1)+2;if(g%5==4){learner_mean(L,P);int ok=0,st=0;for(int k=0;k<10;k++){flight_init(&f,&L->d,900000+g*10+k);while(!f.end)tick_flight(&f,P);ok+=f.end==1;int s=stage_of(&f);if(s>st)st=s;}if(st>=3&&J[j].fspace<0)J[j].fspace=fl;if(st>=4&&J[j].fmoon<0)J[j].fmoon=fl;if(ok&&J[j].f1<0)J[j].f1=fl;if(ok>=5&&J[j].f50<0)J[j].f50=fl;}}
 learner_mean(L,P);J[j].r1=rate(&L->d,P,40);free(L);}
static void*wk(void*a){for(;;){int i=__sync_fetch_and_add(&nx,1);if(i>=2*N)return 0;one(i);}}
int main(int c,char**v){net=v[1][0]!='-';if(net){FILE*f=fopen(v[1],"rb");if(fread(P0,4,NPARAM,f)!=NPARAM)return 1;}if(c>2)SIG=atof(v[2]);if(c>3)LR=atof(v[3]);if(c>4)HALF=atoi(v[4]);if(c>5)KW=atoi(v[5]);if(c>6)GENS=atoi(v[6]);if(c>7)N=atoi(v[7]);
 int j=0;for(int q=0;q<2;q++)for(int s=getenv("START")?atoi(getenv("START")):61000000,n=0;n<N;s++){static Design d;Budget b;if(!random_design(&d,s,q?.9f:.1f))continue;budget(&d,&b);if(b.code||b.left<.04f)continue;J[j].seed=s;J[j++].q=q;n++;}
 double t=now();pthread_t th[4];for(int i=0;i<4;i++)pthread_create(&th[i],0,wk,0);for(int i=0;i<4;i++)pthread_join(th[i],0);
 for(int q=0;q<2;q++){float a=0,b=0,e=0;int l=0,h=0,m=0;for(int i=q*N;i<(q+1)*N;i++){a+=J[i].r0/N;b+=J[i].r1/N;e+=J[i].au/N;l+=J[i].f1>=0;h+=J[i].r1>=.5f;m+=J[i].fmoon>=0;if(c>8)printf("%d space%d moon%d first%d half%d  %.2f->%.2f auto%.2f\n",J[i].seed,J[i].fspace,J[i].fmoon,J[i].f1,J[i].f50,J[i].r0,J[i].r1,J[i].au);}printf("%s 달도착 %d/%d 한번이라도착륙 %d/%d 절반이상 %d/%d  평균 %.2f->%.2f 자동 %.2f\n",q?"엉터리":"멀쩡  ",m,N,l,N,h,N,a,b,e);}printf("%.0fs\n",now()-t);}
