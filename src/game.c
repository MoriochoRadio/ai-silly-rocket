// 브라우저가 부르는 입구. 네이티브 도구는 이 파일을 쓰지 않는다.
#include "rocket.c"
#include "random.c"
#include "budget.c"
#include "learn.c"
#define NV 48
void*memset(void*p,int c,unsigned long n){u8*q=p;while(n--)*q++=c;return p;}
void*memcpy(void*a,const void*b,unsigned long n){u8*q=a;const u8*r=b;while(n--)*q++=*r++;return a;}
static Design D; static u8 io[1024]; static float fo[1024]; static float start[NPARAM]; static Learner L;
static Flight V[NV]; static Design VD[2]; static float VP[NV][NPARAM]; static u8 vk[NV]; static float man[2]; static float P[NPARAM];
EXPORT u8*io_ptr(void){return io;} EXPORT float*fo_ptr(void){return fo;} EXPORT float*start_ptr(void){return start;}
// 부품 표: 종류마다 폭, 높이, 갈래, 빈 무게, 연료, 힘, 견디는 속도, 테이프
EXPORT int part_table(void){ for(int i=0;i<NT;i++){float*o=fo+i*8;o[0]=T[i].w;o[1]=T[i].h;o[2]=T[i].kind;o[3]=T[i].dry;o[4]=T[i].fuel;o[5]=T[i].thrust;o[6]=T[i].tol;o[7]=T[i].tape;} return NT; }
// io: n, 그리고 부품마다 type,gx,gy,rot. slot 0 = 지금 로켓, 1 = 다른 로켓(명예의 전당)
static int load(Design*d){ d->n=io[0]; if(d->n>MAXP||d->n<1)return 0; for(int i=0;i<d->n;i++){u8*q=io+1+i*4;if(q[0]>=NT)return 0;d->type[i]=q[0];d->gx[i]=q[1];d->gy[i]=q[2];d->rot[i]=q[3]%24;} return design_build(d); }
// io[600..]: 못 얹으면 깊이(255 = 안 이어짐), 얹으면 막힌 엔진 표시. 아래 단을 버리면 뚫리는 엔진은 막힌 것이 아니다
EXPORT int set_design(int slot){ Design*d=slot?&VD[1]:&D; int r=load(d); if(r&&!slot){VD[0]=D;} if(!r){ for(int i=0;i<d->n&&i<MAXP;i++)io[600+i]=d->core<0?0:d->depth[i]; io[599]=d->core>=0; } else { u8 st[MAXP]; for(int i=0;i<d->n;i++){int k=T[d->type[i]].kind; io[600+i]=0; if(k!=K_ENGINE&&k!=K_SOLID)continue; for(int j=0;j<d->n;j++)st[j]=d->depth[j]>d->depth[i]?3:0; io[600+i]=blockedBy(d,st,i);} } return r; }
EXPORT int random_make(u32 seed,float silly){ static Design d; if(!random_design(&d,seed,silly))return 0; io[0]=d.n; for(int i=0;i<d.n;i++){u8*q=io+1+i*4;q[0]=d.type[i];q[1]=d.gx[i];q[2]=d.gy[i];q[3]=d.rot[i];} return d.n; }
EXPORT int check(void){ Budget b; budget(&D,&b); fo[0]=b.code;fo[1]=b.twr;fo[2]=b.height;fo[3]=b.hit;fo[4]=b.left;fo[5]=b.tilt;fo[6]=b.spin; Flight f; flight_init(&f,&D,1); fo[7]=f.m;fo[8]=f.cx;fo[9]=f.cy; float raw=0;for(int k=0;k<D.nact;k++){int i=D.act[k];if((T[D.type[i]].kind==K_ENGINE||T[D.type[i]].kind==K_SOLID)&&!f.blk[i])raw+=T[D.type[i]].thrust;} fo[10]=raw/(f.m*G_E); return b.code; }
// 배우기
EXPORT void l_begin(int use,u32 seed,float sig,float lr,int half,int kw){ L.d=D; learner_begin(&L,use?start:0,seed,sig,lr,half,kw); }
EXPORT void l_snap(void){learner_snap(&L);} EXPORT void l_eval(int i){learner_eval(&L,i);} EXPORT void l_update(void){learner_update(&L);}
EXPORT float*l_fa(void){return L.FA;} EXPORT float*l_fb(void){return L.FB;} EXPORT int l_gen(void){return L.gen;} EXPORT int l_hasb(void){return L.nsnap>0;}
EXPORT float*l_mean(void){learner_mean(&L,P);return P;}
EXPORT int l_exam(u32 seed,int n){ // 평균 두뇌로 처음부터 끝까지 n번. fo에 단계별 횟수
  static Flight f; learner_mean(&L,P); for(int z=0;z<7;z++)fo[z]=0; float im=0; int c=0; for(int k=0;k<n;k++){flight_init(&f,&L.d,seed+k);while(!f.end)tick_flight(&f,P);int s=stage_of(&f);for(int z=0;z<=s;z++)fo[z]++;if(f.touched){im+=f.impact;c++;}} fo[7]=c?im/c:0; return (int)fo[5]; }
EXPORT int auto_exam(u32 seed,int n){ static Flight f; for(int z=0;z<7;z++)fo[z]=0; for(int k=0;k<n;k++){flight_init(&f,&D,seed+k);while(!f.end)tick_flight(&f,0);int s=stage_of(&f);for(int z=0;z<=s;z++)fo[z]++;} return (int)fo[5]; }
// 보여 주기. kind 0: 지금 세대의 i번 쌍둥이, 1: 평균 두뇌, 2: 손으로 짠 자동조종, 3: 사람, 4: VP에 미리 적어 둔 두뇌
EXPORT float*v_param(int v){return VP[v];}
EXPORT void v_start(int v,int kind,int i,u32 seed,int slot){ vk[v]=kind; if(kind==0){ u32 s=L.seed*7919+L.gen*2017+i/2; perturb(L.a.mu,VP[v],s,(i&1)?-L.a.sig:L.a.sig); perturb(L.hasB?L.b.mu:L.a.mu,VP[v]+NP,s+5000000,(i&1)?-L.b.sig:L.b.sig);} else if(kind==1)learner_mean(&L,VP[v]); flight_init(&V[v],&VD[slot],seed); }
EXPORT void v_keep(void){ VD[0]=D; }
EXPORT void manual(float thr,float turn){man[0]=thr;man[1]=turn;}
EXPORT void v_stage(int v){do_stage(&V[v]);}
static void pilot_man(Flight*f){ float g[NG],am; ActF A[MAXP]; observe(f,g,A,&am); float thr=man[0]; float alpha=clampf(3*(man[1]*0.9f-f->w),-3,3); if(man[1]==0&&fabs1(f->w)<0.03f)alpha=0; mix(f,A,thr,alpha); }
EXPORT int v_steps(int v,int n){ Flight*f=&V[v]; for(int k=0;k<n&&!f->end;k++){ if(f->step%CTRL==0){massprops(f); if(vk[v]==2)pilot_auto(f); else if(vk[v]==3)pilot_man(f); else pilot_net(f,VP[v]); } step_flight(f);} return f->end; }
EXPORT float*v_state(int v){ Flight*f=&V[v]; float*o=fo; o[0]=f->x;o[1]=f->y;o[2]=f->a;o[3]=f->cx;o[4]=f->cy;o[5]=f->vx;o[6]=f->vy;o[7]=f->w;o[8]=f->t;o[9]=f->phase;o[10]=f->end;o[11]=stage_of(f);o[12]=hE(f);o[13]=hM(f);o[14]=f->impact;o[15]=f->touched;o[16]=fuel_total(f)/f->fuel0;o[17]=f->hmax;o[18]=f->maxdepth;o[19]=f->d->n;o[20]=f->wind;o[21]=f->dmin;o[22]=f->left;o[23]=f->nlost;
  for(int i=0;i<f->d->n;i++){o[32+i]=f->st[i];o[96+i]=f->thr[i];o[160+i]=f->gim[i];o[224+i]=f->fuel[i];o[288+i]=f->sig[i];o[352+i]=f->blk[i];} return o; }
