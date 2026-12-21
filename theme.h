/* Win32 colour values use BGR. */
typedef struct {int l,t,r,b;} Rect;
typedef struct {D type,id,idx,action,state;H child,dc;Rect rect;I data;} Paint;
extern H CreateSolidBrush(D),SelectObject(H,H);
extern D SetTextColor(H,D),SetBkColor(H,D);
extern int FillRect(H,const Rect*,H),DrawTextW(H,const W*,int,Rect*,D),GetWindowTextW(H,W*,int),DrawFocusRect(H,const Rect*),InvalidateRect(H,H,int);
static H bg,muted,pressed,accent,dim,mark;
static void palette(void){
 bg=CreateSolidBrush(0x211510);muted=CreateSolidBrush(0x433125);
 pressed=CreateSolidBrush(0x614a39);accent=CreateSolidBrush(0x8293ff);
 dim=CreateSolidBrush(0x32221a);mark=CreateSolidBrush(0x211510);
}
static I draw(Paint*p){
 H dc=p->dc;Rect r=p->rect;W buf[160];
 int primary=p->id==112,off=p->state&4,down=p->state&1;
 if(p->id==116){FillRect(dc,&r,bg);for(int i=0;i<83;i++){int y=i%2?3:1;Rect q={i*8,y,i*8+5,8-y};FillRect(dc,&q,i%6==0?accent:muted);}return 1;}
 if(p->id==118){
 FillRect(dc,&r,accent);
 for(int i=0;i<7;i++)for(int j=0;j<7;j++){
 int a=i-3,b=j-3;if(a<0)a=-a;if(b<0)b=-b;
 if(a+b==3||a+b==0||(a==3&&b==3)){
 Rect q={7+i*6,7+j*6,13+i*6,13+j*6};FillRect(dc,&q,mark);}
 }
 return 1;}
 FillRect(dc,&r,off?dim:down?pressed:primary?accent:muted);
 SetBkColor(dc,off?0x32221a:down?0x614a39:primary?0x8293ff:0x433125);
 SetTextColor(dc,off?0x968d83:primary&&!down?0x211510:0xf9f6f1);
 H old=SelectObject(dc,primary?bold:normal);
 GetWindowTextW(p->child,buf,160);DrawTextW(dc,buf,-1,&r,0x825);
 SelectObject(dc,old);
 if(p->state&16){r.l+=3;r.r-=3;r.t+=3;r.b-=3;DrawFocusRect(dc,&r);}
 return 1;
}
