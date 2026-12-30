// 시험: 훈련에 쓰지 않은 로켓으로 단계별 성공률을 잰다. exam 신경망파일|- [대수] [시작번호]
#include "common.h"
#include "../src/budget.c"
int main(int c,char**v){static float P[NPARAM];int net=v[1][0]!='-';if(net){FILE*f=fopen(v[1],"rb");if(fread(P,4,NPARAM,f)!=NPARAM)return 1;}int N=c>2?atoi(v[2]):200;u32 s0=c>3?atoi(v[3]):60000000;
 for(int q=0;q<2;q++){int st[7]={0},n=0,ends[6]={0};float imp=0;int ni=0;for(int i=0;n<N;i++){static Design d;Budget b;if(!random_design(&d,s0+i,q?0.9f:0.1f))continue;budget(&d,&b);if(b.code||b.left<0.04f)continue;n++;static Flight f;flight_init(&f,&d,1);while(!f.end)tick_flight(&f,net?P:0);int s=stage_of(&f);for(int z=0;z<=s;z++)st[z]++;ends[f.end]++;if(f.touched){imp+=f.impact;ni++;}}printf("%s",q?"엉터리":"멀쩡  ");for(int z=1;z<7;z++)printf(" %.3f",st[z]/(float)N);printf("  impact %.0f ends",ni?imp/ni:0);for(int z=1;z<6;z++)printf(" %d",ends[z]);puts("");}}
