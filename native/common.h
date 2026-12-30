// 네이티브 도구가 함께 쓰는 것: 로켓 만들기, 난수, 여러 코어
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <pthread.h>
#include <time.h>
#include <unistd.h>
#include "../src/rocket.c"
#include "../src/random.c"
static double now(){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static float gauss(u32*s){float u=frand(s)+1e-7f,v=frand(s);return sqrtf(-2*logf(u))*cosf(6.2831853f*v);}
static void add(Design*d,int t,int x,int y,int r){int i=d->n++;d->type[i]=t;d->gx[i]=x;d->gy[i]=y;d->rot[i]=r;}
static void show(const Design*d){char g[GH][GW*1+1];memset(g,'.',sizeof g);const char*s="CtTFeEfRWSLANBfDhrpwuTPq";for(int i=0;i<d->n;i++)for(int b=0;b<T[d->type[i]].h;b++)for(int a=0;a<T[d->type[i]].w;a++)g[d->gy[i]+b][d->gx[i]+a]=s[d->type[i]];for(int y=GH-1;y>=0;y--){g[y][GW]=0;int e=1;for(int x=0;x<GW;x++)if(g[y][x]!='.')e=0;if(!e)puts(g[y]);}}
