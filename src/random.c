// 아무렇게나 조립하기: seed 하나로 로켓 하나. silly 0 = 멀쩡한 편, 1 = 아주 엉터리
static int rnd(u32*s,int n){int v=(int)(frand(s)*n);return v>=n?n-1:v;}
static int fits(const Design*d,int t,int x,int y){ int w=T[t].w,h=T[t].h; if(x<0||y<0||x+w>GW||y+h>GH)return 0;
  for(int i=0;i<d->n;i++){const PT*q=&T[d->type[i]]; if(x<d->gx[i]+q->w&&d->gx[i]<x+w&&y<d->gy[i]+q->h&&d->gy[i]<y+h)return 0;} return 1; }
static int touches(const Design*d,int t,int x,int y){ int w=T[t].w,h=T[t].h; for(int i=0;i<d->n;i++){const PT*q=&T[d->type[i]]; int X=d->gx[i],Y=d->gy[i];
    int ox=x<X+q->w&&X<x+w, oy=y<Y+q->h&&Y<y+h; if((ox&&(y+h==Y||Y+q->h==y))||(oy&&(x+w==X||X+q->w==x)))return 1;} return 0; }
static void put(Design*d,int t,int x,int y,int r){ if(d->n>=MAXP-2||!fits(d,t,x,y))return; int i=d->n++; d->type[i]=t;d->gx[i]=x;d->gy[i]=y;d->rot[i]=(r+48)%24; }
static float lift_ratio(const Design*d){ float m=0,F=0; for(int i=0;i<d->n;i++){const PT*t=&T[d->type[i]]; m+=t->dry+t->fuel; if(t->kind==K_ENGINE||t->kind==K_SOLID)F+=t->thrust*fcos(d->rot[i]*0.2617993878f);} return F/(m*G_E); }
static int random_design(Design*d,u32 seed,float silly){
  u32 s=seed*747796405u+2891336453u; if(!s)s=1; for(int k=0;k<5;k++)frand(&s);
  for(int tries=0;tries<200;tries++){ d->n=0; int cx=4,y=2; // 아래에서부터 쌓기
    int stages=frand(&s)<0.35f?2:1; int off=0;
    for(int g=0;g<stages;g++){ int wide=frand(&s)<0.4f; int nt=wide&&g==0?1:1+rnd(&s,2)+(stages==1);
      int ey=y-1; int ek=frand(&s);
      int x0=cx+off; (void)ek;
      if(g>0){put(d,9,cx,y,0);y++;ey=y;y++;}
      // 엔진
      int tilt=frand(&s)<silly*0.8f?rnd(&s,5)-2:0;
      if(wide&&g==0){ put(d,5,x0,ey,tilt); } else put(d,4,x0,ey,tilt);
      for(int k=0;k<nt;k++){ int t=wide&&g==0?3:(frand(&s)<0.5f?2:1); if(frand(&s)<silly*0.25f)off+=frand(&s)<0.5f?-1:1; if(!(fits(d,t,cx+off,y)&&(touches(d,t,cx+off,y))))off=0; put(d,t,cx+off,y,0); y+=T[t].h; }
      if(!wide||g>0){ // 옆 엔진과 옆 통
        if(frand(&s)<0.75f){ int l=frand(&s)<0.5f+0.0f?4:4; int yy=ey+1; if(g==0){ if(frand(&s)<0.55f){put(d,1,cx+1,yy,0);put(d,l,cx+1,yy-1,-(tilt)+(frand(&s)<silly?rnd(&s,3)-1:0));}
            if(frand(&s)<0.55f){put(d,1,cx-1,yy,0);put(d,l,cx-1,yy-1,(frand(&s)<silly?rnd(&s,5)-2:0));} } } }
    }
    put(d,0,cx+off,y,0); y++; if(frand(&s)<0.5f)put(d,12,cx+off,y,0);
    if(frand(&s)<0.5f){put(d,10,cx-2,0,0);} 
    // 붙이기: 다리, 날개, 분사기, 팽이, 장식
    int extra=2+(int)(silly*7*frand(&s))+rnd(&s,3);
    for(int k=0;k<extra*12&&extra>0;k++){ float q=frand(&s); int t; if(q<0.16f)t=10; else if(q<0.32f)t=11; else if(q<0.42f)t=7; else if(q<0.50f)t=8; else if(frand(&s)<silly)t=13+rnd(&s,11); else t=frand(&s)<0.5f?1:4; if(frand(&s)<silly*0.12f)t=6;
      int x=rnd(&s,GW),yy=rnd(&s,GH); if(t==10&&yy>3)continue; if(fits(d,t,x,yy)&&touches(d,t,x,yy)){put(d,t,x,yy,(t==4||t==6||t==14)?(frand(&s)<silly?rnd(&s,7)-3:0):0);extra--;} }
    // 바닥으로 내리기
    int lo=99;for(int i=0;i<d->n;i++)if(d->gy[i]<lo)lo=d->gy[i]; for(int i=0;i<d->n;i++)d->gy[i]-=lo;
    // 이어지지 않은 것은 빼고 다시
    if(design_build(d)&&lift_ratio(d)>1.3f-0.25f*silly)return 1; int core=-1;for(int i=0;i<d->n;i++)if(d->type[i]==0)core=i; if(core<0)continue;
    if(d->core<0)continue; Design e=*d; e.n=0; for(int i=0;i<d->n;i++)if(d->depth[i]<255){e.type[e.n]=d->type[i];e.gx[e.n]=d->gx[i];e.gy[e.n]=d->gy[i];e.rot[e.n]=d->rot[i];e.n++;} lo=99;for(int i=0;i<e.n;i++)if(e.gy[i]<lo)lo=e.gy[i]; for(int i=0;i<e.n;i++)e.gy[i]-=lo; *d=e; if(design_build(d)&&d->nact&&lift_ratio(d)>1.3f-0.25f*silly)return 1;
  } return 0; }
