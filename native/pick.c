// 첫 화면 로켓 후보: 엉터리인데 물리로는 되고, 연습생이 처음엔 못 하다가 곧 배우는 것
#include "common.h"
#include "../src/budget.c"
#include "../src/learn.c"
static float rate(Design*d,const float*P,int n){Flight f;int s=0;for(int k=0;k<n;k++){flight_init(&f,d,700000+k);while(!f.end)tick_flight(&f,P);s+=f.end==1;}return s/(float)n;}
int main(int c,char**v){float P[NPARAM],Q[NPARAM];FILE*fp=fopen(v[1],"rb");if(fread(P,4,NPARAM,fp)!=NPARAM)return 1;double t=now();int n=0;for(u32 s=atoi(v[2]);now()-t<55&&n<5;s++){Learner*L=calloc(1,sizeof*L);Budget b;if(!random_design(&L->d,s,.8f)){free(L);continue;}int pt=0,pi=0;for(int i=0;i<L->d.n;i++){int k=L->d.type[i];pt+=k>=15;pi+=k==18||k==16||k==17||k==21;}if(pt<3||!pi){free(L);continue;}budget(&L->d,&b);if(b.code||b.left<.05f){free(L);continue;}float r0=rate(&L->d,P,20);if(r0>.2f){free(L);continue;}
 learner_begin(L,P,1,.07f,.02f,16,2);int g=0,ok=0;for(;g<150;g++){learner_snap(L);for(int i=0;i<32;i++)learner_eval(L,i);learner_update(L);if(g%15==14){learner_mean(L,Q);float r=rate(&L->d,Q,10);if(r>=.8f){ok=1;break;}}}if(ok){n++;printf("seed %u before %.2f gens %d left %.2f\n",s,r0,g+1,b.left);show(&L->d);for(int i=0;i<L->d.n;i++)printf("[%d,%d,%d,%d],",L->d.type[i],L->d.gx[i],L->d.gy[i],L->d.rot[i]);puts("");fflush(stdout);}free(L);}}
