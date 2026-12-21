#include "words.h"
extern int SetFilePointerEx(H,I,I*,D);
static W out[3][400000],source[1100000],extra[512][128],item[256],val[512];
static const W *mapped[512];
static int count,reads,archives,serverHits,total=3;
static W cached[N],vpath[N],chunk[N],loc[N];
static B tree[16777216],raw[2100000];
static int fold(int x){return x>='A'&&x<='Z'?x+32:x;}
static int equal(const W*a,const W*b){
 while(*a&&fold(*a)==fold(*b)){a++;b++;}
 return !*a&&!*b;
}
static int valid(W*s){
 if(!*s||len(s)>125)return 0;
 for(;*s;s++)if(!((*s>='0'&&*s<='9')||(fold(*s)>='a'&&fold(*s)<='z')||*s=='_'||*s=='-'))return 0;
 return 1;
}
static W* quoted(W*s,W*dst,int cap,W**left){
 while(*s&&*s!='"'){
 if(s[0]=='/'&&s[1]=='/'){while(*s&&*s!='\n')s++;}else s++;
 }
 if(!*s)return 0;
 *left=++s;int n=0;
 while(*s&&*s!='"'){
 if(*s=='\\'&&s[1]){if(n<cap-1){dst[n++]=*s;}s++;}
 if(n<cap-1){dst[n++]=*s;}s++;
 }
 if(!*s)return 0;
 if(n>=cap-1)n=0;
 dst[n]=0;return s+1;
}
static W* put(W*d,const W*s){while(*s)*d++=*s++;return d;}
static W serverKeys[512][128], serverValues[512][512];
static int kept;
static void parseText(D n,int server){
 if(n<4||n>2097152)return;
 int m=0;
 if(raw[0]==255&&raw[1]==254){
 for(D i=2;i+1<n;i+=2)source[m++]=raw[i]|(raw[i+1]<<8);
 }else m=MultiByteToWideChar(65001,8,(char*)raw,n,source,1099999);
 if(m<1||m>1050000)return;
 source[m]=0;
 W*s=source,*left=0;
 while((s=quoted(s,item,256,&left)))if(equal(item,L"Tokens"))break;
 if(!s)return;
 reads++;
 while((s=quoted(s,item,256,&left))&&(s=quoted(s,val,512,&left))){
 if(!valid(item)||!val[0])continue;
 if(server&&kept<512&&val[len(val)-1]!='\\'){
 put(serverKeys[kept],item)[0]=0;put(serverValues[kept++],val)[0]=0;
 }
 int l=len(val);while(l&&(val[l-1]=='.'||val[l-1]==':'||val[l-1]==' '))val[--l]=0;

 W*v=val;while(*v==' '||*v=='&')v++;
 for(D j=0;j<sizeof words/sizeof words[0];j++)if(equal(v,words[j][0])){
 int i=0;while(i<count&&!equal(extra[i],item))i++;
 if(i==count&&count<512){put(extra[count],item)[0]=0;mapped[count++]=words[j][1];}
 if(server)serverHits++;
 break;
 }
 }
}
static int readAt(const W*f,I pos,B*dst,D n){
 if(!regular(f))return 0;
 H h=CreateFileW(f,0x80000000,7,0,3,128,0);if(h==(H)-1)return 0;
 D r=0;int ok=SetFilePointerEx(h,pos,0,0)&&ReadFile(h,dst,n,&r,0)&&r==n;CloseHandle(h);return ok;
}
static D u16(const B*p){return p[0]+256u*p[1];}
static D u32(const B*p){return u16(p)+65536u*u16(p+2);}
static char* word(B**s,B*end){
 B*b=*s;while(*s<end&&**s)(*s)++;
 if(*s>=end)return 0;
 (*s)++;return (char*)b;
}
static const char*const filenames[]={"serverbrowser_english","valve_english","gameui_english","vgui_english","platform_english","cstrike_english","vgui2_english","sourceengine_english","servers_english","vgui_controls_english","engine_english","steamui_english","gameui_english_base"};
#define NF (sizeof filenames/sizeof filenames[0])
static void vpk(const W*f){
 B header[12];if(!readAt(f,0,header,12)||u32(header)!=0x55aa1234)return;
 D version=u32(header+4),n=u32(header+8),head=version==1?12:28;
 if((version!=1&&version!=2)||n>sizeof tree||!readAt(f,head,tree,n))return;
 archives++;B*p=tree,*end=p+n;char*x,*d,*a;
 while((x=word(&p,end))&&*x){
 while((d=word(&p,end))&&*d){
 int use=eq(x,"txt")&&(eq(d,"resource")||eq(d,"servers"));
 while((a=word(&p,end))&&*a){
 if(end-p<18||u16(p+16)!=65535)return;
 D pre=u16(p+4),id=u16(p+6),off=u32(p+8),bytes=u32(p+12);p+=18;
 if(end-p<pre)return;
 B*prefix=p;p+=pre;if(!use||bytes>2097152-pre)continue;
 for(D j=0;j<NF;j++)if(eq(a,filenames[j])){
 for(D t=0;t<pre;t++)raw[t]=prefix[t];
 I pos=off;join(chunk,f,L"");
 if(id==32767)pos+=head+n;
 else if(id<1000){int k=len(chunk)-7;chunk[k]='0'+id/100;chunk[k+1]='0'+id/10%10;chunk[k+2]='0'+id%10;}
 else continue;
 if(!bytes||readAt(chunk,pos,raw+pre,bytes))parseText(bytes+pre,(j==0||j==8));
 }
 }
 }
 }
}
static int hasKey(W*d,const W*k){
 int n=len(k);
 for(;*d;d++)if(*d=='"'&&d[1]&&fold(d[1])==fold(k[0])){
 int i=0;while(i<n&&fold(d[i+1])==fold(k[i]))i++;
 if(i==n&&d[i+1]=='"')return 1;
 }
 return 0;
}
static void prepare(void){
 if(!game[0]||equal(cached,game))return;
 join(cached,game,L"");total=3;kept=reads=count=archives=serverHits=0;
 static const W*const dirs[]={L"\\platform",L"\\hl2",L"\\cstrike"};
 for(int i=0;i<3;i++){
 join(loc,game,dirs[i]);
 for(int sub=0;sub<2;sub++)for(D j=0;j<NF;j++){
 wide(filenames[j],folder);join(temp,loc,sub?L"\\servers\\":L"\\resource\\");join(candidate,temp,folder);join(vpath,candidate,L".txt");
 if(!regular(vpath))continue;
 D n=readfile(vpath,filebuf);if(n>2097152)continue;
 for(D t=0;t<n;t++)raw[t]=filebuf[t];
 parseText(n,(j==0||j==8));
 }
 struct {D fields[11];W file[260],shortname[14];} fd;
 join(temp,loc,L"\\*_dir.vpk");H h=FindFirstFileW(temp,&fd);
 if(h!=(H)-1){do{join(temp,loc,L"\\");join(vpath,temp,fd.file);vpk(vpath);}while(FindNextFileW(h,&fd));FindClose(h);}
 }
 for(int i=0;i<3;i++){
 const B*b=i==2?_binary_resource_serverbrowser_english_txt_start:i?_binary_resource_gameui_english_txt_start:_binary_resource_cstrike_english_txt_start;
 const B*end=i==2?_binary_resource_serverbrowser_english_txt_end:i?_binary_resource_gameui_english_txt_end:_binary_resource_cstrike_english_txt_end;
 W*t=out[i];
 for(;b+1<end;b+=2)*t++=u16(b);
 *t=0;
 while(t>out[i]&&t[-1]!='}')t--;
 if(t>out[i])t--;
 while(t>out[i]&&t[-1]!='}')t--;
 if(t>out[i])t--;
 *t=0;
 for(int k=0;k<count;k++)if(i<2&&!hasKey(out[i],extra[k])){
 t=put(t,L"\t\"");t=put(t,extra[k]);t=put(t,L"\"\t\"");t=put(t,mapped[k]);t=put(t,L"\"\r\n");*t=0;
 }
 if(i==2)for(int k=0;k<kept;k++){
 if(hasKey(out[i],serverKeys[k]))continue;
 const W*v=serverValues[k];
 for(int j=0;j<count;j++)if(equal(extra[j],serverKeys[k])){v=mapped[j];break;}
 if(t-out[i]+len(v)+len(serverKeys[k])+32>=400000)break;
 t=put(t,L"\t\"");t=put(t,serverKeys[k]);t=put(t,L"\"\t\"");t=put(t,v);t=put(t,L"\"\r\n");*t=0;
 }
 t=put(t,L"\t}\r\n}\r\n");*t=0;data[i]=(const B*)out[i];size[i]=2*(t-out[i]);
 }
}
static void number(int n){W z[12];int j=11;z[j]=0;do{z[--j]='0'+n%10;n/=10;}while(n);line(z+j);}
