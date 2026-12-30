// 물리 한계 계산: 완벽한 조종사가 몰아도 되는 몸인가?
// 매 순간 돌지 않으면서 낼 수 있는 가장 큰 힘(선형계획의 쌍대 문제)을 구하고, 똑바로 올라가 멈추는 비행을 1차원으로 계산한다.
typedef struct { int code; float twr,height,hit,left,dv,tilt; int spin; } Budget; // code 0 가능 1 못 뜸 2 가다가 연료 끝 3 달까지는 가지만 못 멈춤
static int bsolid; // 폭죽을 0 안 붙인다, 1 처음부터 붙인다. 붙은 폭죽은 약하게 할 수 없다
static float best_force(Flight*f,float nx,float ny,float*flow){ // 방향 n으로 낼 수 있는 최대 힘(돌림힘 합 0)
  Design*d=f->d; ActF A[MAXP]; float W=0; int n=0; float cf[MAXP],ct[MAXP],cg[MAXP],cT[MAXP],ZF=0,ZT=0,Zf=0;
  for(int k=0;k<d->nact;k++){int i=d->act[k]; if(f->st[i])continue; act_features(f,i,&A[k]); int kd=T[d->type[i]].kind; if(kd==K_WHEEL||kd==K_RCS){W+=fabs1(A[k].dtq);continue;} if(A[k].fx==0&&A[k].fy==0)continue;
    if(kd==K_SOLID){if(bsolid){ZF+=A[k].fx*nx+A[k].fy*ny;ZT+=A[k].tq;Zf+=T[d->type[i]].thrust*1.15f/VE;}continue;}
    cf[n]=A[k].fx*nx+A[k].fy*ny;ct[n]=A[k].tq;cg[n]=fabs1(A[k].dtq);cT[n]=kd==K_FAN?0:T[d->type[i]].thrust;n++; }
  float a=-4,b=4; for(int it=0;it<40;it++){ float l=a+(b-a)*0.4f,r=b-(b-a)*0.4f,vl=fabs1(l)*W+ZF+l*ZT,vr=fabs1(r)*W+ZF+r*ZT; for(int k=0;k<n;k++){float q=cf[k]+l*ct[k]+fabs1(l)*cg[k];if(q>0)vl+=q;q=cf[k]+r*ct[k]+fabs1(r)*cg[k];if(q>0)vr+=q;} if(vl<vr)b=r;else a=l; }
  float l=(a+b)*0.5f,v=fabs1(l)*W+ZF+l*ZT; *flow=Zf; for(int k=0;k<n;k++){float q=cf[k]+l*ct[k]+fabs1(l)*cg[k]; if(q>0){v+=q;} float w=clampf(q/3+0.5f,0,1); *flow+=w*cT[k]/VE;} return v>0?v:0; }
static float best_any(Flight*f,float*flow,float*ang){ float best=0; *flow=0; *ang=0; for(int k=0;k<24;k++){float th=k*0.2617993878f,fl,v=best_force(f,-fsin(th),fcos(th),&fl); if(v>best+1e-3f){best=v;*flow=fl;*ang=th;}} return best; }
static void burn(Flight*f,float flow,float dt){ Design*d=f->d; // 붙은 폭죽은 제 빠르기로 타고, 나머지는 엔진이 닿는 통에서 고르게 쓴다
  if(bsolid)for(int i=0;i<d->n;i++)if(!f->st[i]&&!f->blk[i]&&T[d->type[i]].kind==K_SOLID&&f->fuel[i]>0){float q=T[d->type[i]].thrust*1.15f/VE; flow-=q; f->fuel[i]=f->fuel[i]>q*dt?f->fuel[i]-q*dt:0;}
  float tot=0,amt=flow*dt; u8 ok[MAXP]; if(amt<=0)return; for(int i=0;i<d->n;i++){ok[i]=0; if(!f->st[i]&&T[d->type[i]].kind==K_TANK)for(int k=0;k<d->nact;k++){int e=d->act[k];if(!f->st[e]&&!f->blk[e]&&d->seg[e]==d->seg[i]&&T[d->type[e]].kind==K_ENGINE)ok[i]=1;} if(ok[i])tot+=f->fuel[i];}
  float r=tot>amt?1-amt/tot:0; for(int i=0;i<d->n;i++)if(ok[i])f->fuel[i]*=r; }
static void budget1(Design*d,Budget*o){ Flight f; flight_init(&f,d,1); float h=0,v=0,dt=0.25f,fl,an; o->code=2;o->left=0;o->hit=0; float A=0;for(int i=0;i<d->n;i++)A+=d->face[i][1]; 
  float F=best_any(&f,&fl,&an); o->twr=F/(f.m*G_E); o->tilt=an; float raw=0;for(int k=0;k<d->nact;k++){int i=d->act[k];if(T[d->type[i]].kind==K_ENGINE||T[d->type[i]].kind==K_SOLID)raw+=T[d->type[i]].thrust;} o->spin=raw/(f.m*G_E)>1.1f&&o->twr<1.05f; float mx=0; int landing=0;
  for(int s=0;s<900;s++){ F=best_any(&f,&fl,&an); 
    if(F<0.02f*f.m&&f.maxdepth>0){do_stage(&f);f.stagecd=0;continue;}
    float x=1-clampf(h/H_E,0,1); float need=fsqrt(40.f*40+2*G_E*H_E/3*x*x*x)*1.03f; float g=G_E*x*x; float hm=GAP-h; if(hm<H_M){float q=1-clampf(hm,0,H_M)/H_M;g-=G_M*q*q;}
    if(!landing&&v>=need)landing=1; // 이제부터는 관성으로
    float acc=0; if(!landing){acc=F/f.m;burn(&f,fl,dt);} 
    float air=h<AIR?fexp(-h/500.f):0; v+=(acc-g-0.0006f*air*A*v*fabs1(v)/f.m)*dt; if(h<=0&&v<0)v=0; h+=v*dt; if(h>mx)mx=h; massprops(&f);
    if(landing&&(h>GAP-H_M||F<=0))break; if(F<=0.01f&&v<=0)break; if(v<-1&&h<mx-50)break; }
  o->height=mx; if(mx<5){o->code=1;return;}
  if(!landing){ float x=1-clampf(h/H_E,0,1); if(v>0&&v*v>2*G_E*H_E/3*x*x*x)landing=1; if(!landing){o->code=2;return;} }
  // 달에서 멈추기: 남은 연료로 줄일 수 있는 속도
  float vh=fsqrt(40.f*40+2*G_M*H_M/3); for(int s=0;s<400&&vh>0;s++){ F=best_any(&f,&fl,&an); if(F<0.02f*f.m&&f.maxdepth>0){do_stage(&f);f.stagecd=0;continue;} if(F/f.m<G_M*1.15f)break; vh-=(F/f.m-G_M*0.7f)*0.1f; burn(&f,fl,0.1f); massprops(&f); }
  o->hit=vh>0?vh:0; float tot=0;for(int i=0;i<d->n;i++)if(!f.st[i])tot+=f.fuel[i]; o->left=tot/f.fuel0; o->code=vh>6?3:0; }
static void budget(Design*d,Budget*o){ int z=0; for(int i=0;i<d->n;i++)z|=T[d->type[i]].kind==K_SOLID; bsolid=0; budget1(d,o); if(!z)return; Budget b; bsolid=1; budget1(d,&b); // 폭죽을 쓰는 쪽과 안 쓰는 쪽 가운데 나은 것
  static const int rank[4]={3,0,1,2}; int better=rank[b.code]>rank[o->code]||(b.code==o->code&&(b.code==0?b.left>o->left:b.code==3?b.hit<o->hit:b.code==2?b.height>o->height:b.twr>o->twr)); if(better)*o=b; }
