/* CSS BY | standalone x64 Windows installer. Compile with 16-bit wchar_t. */
#include <stddef.h>
typedef wchar_t W;
typedef unsigned int D;
typedef void *H;
typedef unsigned char B;
#define N 1024
#define CAP 4194304
#define BAD ((D)-1)
#define APP L"Mova Source"
extern int MessageBoxW(H,const W*,const W*,D);
extern void ExitProcess(D) __attribute__((noreturn));
extern D GetFileAttributesW(const W*);
extern D GetEnvironmentVariableW(const W*,W*,D);
extern int CreateDirectoryW(const W*,H),DeleteFileW(const W*),MoveFileW(const W*,const W*);
extern H CreateFileW(const W*,D,D,H,D,D,H);
extern D GetFileSize(H,D*);
extern int ReadFile(H,H,D,D*,H),WriteFile(H,const void*,D,D*,H),CloseHandle(H),FlushFileBuffers(H);
extern int MultiByteToWideChar(D,D,const char*,int,W*,int);
extern int RegGetValueW(H,const W*,const W*,D,D*,H,D*);
extern H CreateMutexW(H,int,const W*);
extern D GetLastError(void);
extern int SHGetPathFromIDListW(H,W*);
extern H SHBrowseForFolderW(H);
extern void CoTaskMemFree(H);
extern int OleInitialize(H);
extern const B _binary_resource_cstrike_english_txt_start[],_binary_resource_cstrike_english_txt_end[],_binary_resource_gameui_english_txt_start[],_binary_resource_gameui_english_txt_end[];
extern const B _binary_resource_serverbrowser_english_txt_start[],_binary_resource_serverbrowser_english_txt_end[];
static H win;
static W root[N],path[N],game[N],lib[N],msg[4096],orig[3][N],bak[3][N],stage[3][N],empty[3][N],folder[N],manual[N];
static char filebuf[CAP+1],list[CAP+1],key[512],value[4096];
static const B *data[3];static D size[3];
static int len(const W*s){int i=0;while(s[i])i++;return i;}
static int join(W*d,const W*a,const W*b){
 if(len(a)+len(b)>=N){d[0]=0;return 0;}
 while(*a)*d++=*a++;
 while(*b)*d++=*b++;
 *d=0;return 1;
}
static int eq(const char*a,const char*b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
static int dialog(const W*a,const W*b,const W*c,D flags){
 W*d=msg;while(*a)*d++=*a++;while(*b)*d++=*b++;while(*c)*d++=*c++;*d=0;return MessageBoxW(win,msg,APP,flags);
}
static void stop(const W*t){MessageBoxW(0,t,APP,16);ExitProcess(1);}
static int exists(const W*f){return GetFileAttributesW(f)!=BAD;}
static int regular(const W*f){D a=GetFileAttributesW(f);return a!=BAD&&!(a&0x410);}
static int dir(const W*f){D a=GetFileAttributesW(f);return a!=BAD&&(a&0x410)==16;}
static D readfile(const W*f,char*buf){
 H h=CreateFileW(f,0x80000000,7,0,3,128,0);if(h==(H)-1)return BAD;
 D hi=0,n=GetFileSize(h,&hi),r=0;
 int ok=!hi&&n<=CAP&&ReadFile(h,buf,n,&r,0)&&r==n;
 CloseHandle(h);if(!ok)return BAD;buf[n]=0;return n;
}
static int writefile(const W*f,const B*b,D n){
 H h=CreateFileW(f,0x40000000,0,0,1,128,0);if(h==(H)-1)return 0;
 D r=0;int ok=WriteFile(h,b,n,&r,0)&&n==r&&FlushFileBuffers(h);
 CloseHandle(h);if(!ok)DeleteFileW(f);return ok;
}
static int same(int i,const W*f){
 if(!regular(f)||readfile(f,filebuf)!=size[i])return 0;
 for(D j=0;j<size[i];j++)if((B)filebuf[j]!=data[i][j])return 0;
 return 1;
}
/* Read quoted VDF tokens, including escaped drive paths. */
static char* token(char*s,char*out,int cap){
 while(*s&&*s!='"'){if(s[0]=='/'&&s[1]=='/'){while(*s&&*s!='\n')s++;}else s++;}
 if(!*s)return 0;
 s++;int i=0;while(*s&&*s!='"'){
 if(*s=='\\'&&(s[1]=='\\'||s[1]=='"'))s++;
 if(i<cap-1)out[i++]=*s;else return 0;s++;}
 if(!*s)return 0;
 out[i]=0;return s+1;
}
static char* field(char*s,const char*k){
 while((s=token(s,key,sizeof key)))if(eq(key,k))return token(s,value,sizeof value);
 return 0;
}
static int wide(const char*v,W*d){return MultiByteToWideChar(65001,8,v,-1,d,N)>0;}
static int check(const W*library){
 if(!join(path,library,L"\\steamapps\\appmanifest_240.acf")||readfile(path,filebuf)==BAD)return 0;
 if(!field(filebuf,"appid")||!eq(value,"240")||!field(filebuf,"installdir")||!value[0])return 0;
 for(char*s=value;*s;s++)if(*s=='/'||*s=='\\'||*s==':'||*s=='.')return 0;
 if(!wide(value,folder)||!join(path,library,L"\\steamapps\\common\\")||!join(game,path,folder)||len(game)>170)return 0;
 return join(path,game,L"\\cstrike\\gameinfo.txt")&&regular(path);
}
static int search(void){
 if(!root[0]||len(root)>190)return 0;
 if(check(root))return 1;
 if(!join(path,root,L"\\steamapps\\libraryfolders.vdf")||readfile(path,list)==BAD)return 0;
 char*s=list;
 while((s=field(s,"path")))if(wide(value,lib)&&check(lib))return 1;
 return 0;
}
static int findgame(void){
 D n=sizeof root;
 if(!RegGetValueW((H)(long long)-2147483647,L"Software\\Valve\\Steam",L"SteamPath",2,0,root,&n)&&search())return 1;
 n=sizeof root;
 if(!RegGetValueW((H)(long long)-2147483646,L"SOFTWARE\\WOW6432Node\\Valve\\Steam",L"InstallPath",2,0,root,&n)&&search())return 1;
 D z=GetEnvironmentVariableW(L"ProgramFiles(x86)",folder,N);
 if(z&&z<N&&join(root,folder,L"\\Steam")&&search())return 1;
 return 0;
}
static int managed(int i){
 if(exists(bak[i])&&exists(empty[i]))return -1;
 if(exists(bak[i]))return regular(bak[i])?1:-1;
 if(exists(empty[i]))return regular(empty[i])&&readfile(empty[i],filebuf)==5&&eq(filebuf,"CSSBY")?2:-1;
 return 0;
}
static int restore(int i){
 int m=managed(i);if(m<1)return 0;
 if(exists(orig[i])&&(!same(i,orig[i])||!MoveFileW(orig[i],stage[i])))return 0;
 int ok=m==1?MoveFileW(bak[i],orig[i]):DeleteFileW(empty[i]);
 if(exists(stage[i])){
 if(!ok)MoveFileW(stage[i],orig[i]);else if(!DeleteFileW(stage[i]))return 0;}
 return ok;
}
static int install(int i){
 if(!writefile(stage[i],data[i],size[i]))return 0;
 if(!same(i,stage[i])){DeleteFileW(stage[i]);return 0;}
 int had=exists(orig[i]);
 if(!(had?MoveFileW(orig[i],bak[i]):writefile(empty[i],(const B*)"CSSBY",5))){
 DeleteFileW(stage[i]);return 0;}
 if(!MoveFileW(stage[i],orig[i])){
 DeleteFileW(stage[i]);if(had)MoveFileW(bak[i],orig[i]);else DeleteFileW(empty[i]);return 0;}
 return same(i,orig[i]);
}
typedef long long I;
extern H GetModuleHandleW(H),CreateWindowExW(D,const W*,const W*,D,int,int,int,int,H,H,H,H);
extern I DialogBoxIndirectParamW(H,H,H,I(*)(H,D,I,I),I),SendMessageW(H,D,I,I);
extern int SetWindowTextW(H,const W*),EnableWindow(H,int),EndDialog(H,I),SetWindowPos(H,H,int,int,int,int,D),GetSystemMetrics(int);
extern H CreateFontW(int,int,int,int,int,D,D,D,D,D,D,D,D,const W*);
extern H FindFirstFileW(const W*,H);extern int FindNextFileW(H,H),FindClose(H);
extern int lstrcmpiW(const W*,const W*);
extern H LoadImageW(H,const W*,D,int,int,D);
extern int DrawIconEx(H,int,int,H,int,int,D,H,D);
static H instance,logo;
static H appIcon(int size){return LoadImageW(instance,(const W*)1,1,size,size,0);}
static H controls[32],normal,bold,big;
static W servers[N],base[N],resource[N],custom[N],temp[N],candidate[N],backupGame[N],report[4096];
static int lang=1,found,ready,blocked,owned,conflicts;
#define T(r,b,e) (lang==1?L##b:lang==2?L##e:L##r)
#define PICK T("Выберите библиотеку Steam с папкой steamapps","Выберыце бібліятэку Steam з папкай steamapps","Choose the Steam library containing steamapps")
#define FAIL T("Операция не завершена. Закройте игру, проверьте доступ к файлам и откройте отчёт.","Аперацыя не завершана. Закрыйце гульню, праверце доступ да файлаў і адкрыйце справаздачу.","Operation incomplete. Close the game, check file access and open the report.")
#define TARGET L"MovaSource"
static const W* name(int i){return i==2?L"\\serverbrowser_english.txt":i?L"\\gameui_english.txt":L"\\cstrike_english.txt";}
static void add(const W*t){
 int n=len(report);if(n+len(t)<4000){while(*t)report[n++]=*t++;report[n]=0;}
}
static void line(const W*t){add(t);add(L"\r\n");}
#include "discover.h"
static void scan(const W*where){
 struct {D fields[11];W file[260],shortname[14];} fd;
 join(temp,where,L"\\*");
 H h=FindFirstFileW(temp,&fd);if(h==(H)-1)return;
 do{
 if(!(fd.fields[0]&16)||fd.file[0]=='.'||!lstrcmpiW(fd.file,TARGET))continue;
 join(path,where,L"\\");join(candidate,path,fd.file);join(path,candidate,L"\\resource");
 for(int i=0;i<total;i++){join(temp,path,name(i));if(regular(temp)){conflicts++;line(temp);}}
 }while(FindNextFileW(h,&fd));
 FindClose(h);
}
static void direct(const W*sub){
 join(path,game,sub);
 for(int i=0;i<total;i++){
 join(temp,path,name(i));join(candidate,temp,L".cssby-original");join(folder,temp,L".cssby-absent");
 if(regular(temp)){if(exists(candidate)||exists(folder))add(L"[+] ");line(temp);}
 }
}
static void inspect(void){
 ready=blocked=owned=conflicts=0;report[0]=0;if(!found)return;prepare();
 join(custom,game,L"\\cstrike\\custom");join(base,custom,L"\\" TARGET);join(resource,base,L"\\resource");
 if((exists(custom)&&!dir(custom))||(exists(base)&&!dir(base))||(exists(resource)&&!dir(resource)))blocked=1;
 join(servers,base,L"\\servers");
 if(exists(servers)&&!dir(servers))blocked=1;
 line(game);line(L"");line(T("Пакет","Пакет","Pack"));
 for(int i=0;i<total;i++){
 join(orig[i],i==2?servers:resource,name(i));join(bak[i],orig[i],L".cssby-original");join(stage[i],orig[i],L".cssby-new");join(empty[i],orig[i],L".cssby-absent");
 int m=managed(i),ok=same(i,orig[i]);
 if(m>0)owned++;
 if(m>0&&ok)ready++;
 if(m<0||exists(stage[i])||(exists(orig[i])&&(!m||!ok)))blocked=1;
 add(ok?L"[OK] ":exists(orig[i])?L"[!] ":L"[-] ");line(orig[i]);
 }
 line(L"");line(T("Другие файлы в custom (возможен конфликт)","Іншыя файлы ў custom (магчымы канфлікт)","Other files in custom (possible conflict)"));
 scan(custom);join(candidate,game,L"\\hl2\\custom");join(manual,candidate,L"");scan(manual);
 if(!conflicts)line(L"—");
 line(L"");line(T("Обычные каталоги ресурсов","Звычайныя каталогі рэсурсаў","Standard resource folders"));
 direct(L"\\cstrike\\resource");direct(L"\\hl2\\resource");direct(L"\\platform\\resource");
 line(L"");add(L"VPK: ");number(archives);add(L"TXT: ");number(reads);
 add(T("Найдено ключей: ","Знойдзена ключоў: ","Matched keys: "));number(count);
 add(L"ServerBrowser: ");number(serverHits);

}
static int ensure(const W*p){return dir(p)||(!exists(p)&&CreateDirectoryW(p,0)&&dir(p));}

#include "theme.h"
static int change(int undo){
 inspect();if(!found||blocked)return 0;
 if(undo){for(int i=0;i<total;i++)if(managed(i)&&!restore(i))return 0;return 1;}
 if(owned||!ensure(custom)||!ensure(base)||!ensure(resource)||!ensure(servers))return 0;
 for(int i=0;i<total;i++){
 if(exists(orig[i])||!install(i)){
 for(int j=i;j>=0;j--)if(managed(j)>0)restore(j);
 return 0;
 }}
 inspect();return ready==total;
}
static void label(int id,const W*t){SetWindowTextW(controls[id],t);}
static void refresh(void){
 inspect();
 SetWindowTextW(win,APP);
 label(1,APP);label(2,T("Язык программы","Мова праграмы","App language"));
 label(4,T("Папка игры","Папка гульні","Game folder"));
 label(5,found?game:T("Игра не найдена. Выберите библиотеку Steam.","Гульня не знойдзена. Выберыце бібліятэку Steam.","Game not found. Select your Steam library."));
 label(6,T("Выбрать…","Выбраць…","Browse…"));

 label(8,!found?T("Нет пути к игре","Няма шляху да гульні","Game not located"):blocked?T("Конфликт файлов","Канфлікт файлаў","Conflicting files"):ready==total?T("Перевод установлен","Пераклад усталяваны","Translation installed"):owned?T("Неполная установка","Няпоўная ўсталёўка","Incomplete installation"):T("Перевод не установлен","Пераклад не ўсталяваны","Translation not installed"));
 label(9,blocked?T("Проверьте файлы. Изменённые данные защищены.","Праверце файлы. Змененыя даныя абаронены.","Check files. Modified data is protected."):conflicts?T("Другие переводы в custom могут мешать установке.","Іншыя пераклады ў custom могуць замінаць усталяванню.","Other translations in custom may interfere."):T("Язык игры в Steam должен быть English.","Мова гульні ў Steam павінна быць English.","Set the game language to English in Steam."));
 label(10,T("Проверить файлы","Праверыць файлы","Check files"));
 label(11,T("Закройте игру перед установкой или удалением.","Перад усталяваннем ці выдаленнем закрыйце гульню.","Close the game before installing or removing the translation."));
 label(12,T("Установить перевод","Усталяваць пераклад","Install translation"));
 label(13,T("Удалить перевод","Выдаліць пераклад","Remove translation"));
 EnableWindow(controls[12],found&&!owned&&!blocked);
 InvalidateRect(win,0,1);
 EnableWindow(controls[13],owned&&!blocked);EnableWindow(controls[10],found);
}
static void make(int id,const W*cls,D style,int x,int y,int w,int h,H font){
 controls[id]=CreateWindowExW(0,cls,L"",0x50000000|style,x,y,w,h,win,(H)(I)(100+id),instance,0);
 if(!controls[id])stop(T("Ошибка окна","Памылка акна","Window error"));
 SendMessageW(controls[id],48,(I)font,1);
}
static H font(int n,int weight){return CreateFontW(-n,0,0,0,weight,0,0,0,1,0,0,5,0,L"Segoe UI");}
static void button(int id,int x,int y,int w){make(id,L"BUTTON",0x1000b,x,y,w,40,normal);}
static void text(int id,int x,int y,int w,int h,H f){make(id,L"STATIC",128,x,y,w,h,f);}
static void browse(void){
 struct {H owner,base;W*label;const W*title;D flags;H callback,param;int image;} options={win,0,folder,PICK,0x51,0,0,0};
 H id=SHBrowseForFolderW(&options);if(!id)return;
 int ok=SHGetPathFromIDListW(id,manual);CoTaskMemFree(id);
 join(backupGame,game,L"");
 if(ok&&join(root,manual,L"")&&search())found=1;
 else{join(game,backupGame,L"");MessageBoxW(win,PICK,APP,48);}
}
static I proc(H h,D m,I wp,I lp){
 if(m==43)return draw((Paint*)lp);
 if(m==310)return (I)bg;
 if(m==312||m==307){
 H dc=(H)wp,c=(H)lp;
 SetBkColor(dc,0x211510);
 SetTextColor(dc,c==controls[8]?(blocked?0x82bdff:0x8293ff):c==controls[1]||c==controls[4]||c==controls[5]?0xf9f6f1:0xcac0b7);
 return (I)bg;}
 if(m==272){
 win=h;palette();normal=font(16,400);big=font(32,700);bold=font(19,600);
 logo=appIcon(56);
 SendMessageW(h,128,0,(I)appIcon(GetSystemMetrics(49)));
 SendMessageW(h,128,1,(I)appIcon(GetSystemMetrics(11)));
 SetWindowPos(h,0,(GetSystemMetrics(0)-750)/2,(GetSystemMetrics(1)-464)/2,750,464,4);
 make(18,L"STATIC",13,32,28,56,56,normal);
 text(1,106,21,380,42,big);
 text(15,108,65,370,24,normal);label(15,L"Counter-Strike: Source    •    Steam");
 text(2,510,24,191,22,normal);make(3,L"COMBOBOX",0x10203,510,51,190,158,normal);
 SendMessageW(controls[3],323,0,(I)L"Русский");SendMessageW(controls[3],323,0,(I)L"Беларуская");SendMessageW(controls[3],323,0,(I)L"English");SendMessageW(controls[3],334,1,0);
 make(16,L"STATIC",13,32,104,668,8,normal);
 text(4,32,135,305,26,bold);
 make(5,L"EDIT",0x10880,32,171,493,28,normal);
 button(6,542,161,158);
 text(8,32,232,455,28,bold);
 text(9,32,267,660,25,normal);
 text(11,32,294,660,25,normal);
 button(12,32,346,244);button(10,288,346,196);button(13,496,346,204);
 found=findgame();refresh();return 1;
 }
 if(m==16||(m==273&&(wp&65535)==2)){EndDialog(h,0);return 1;}
 if(m!=273)return 0;
 int id=(wp&65535)-100;
 if(id==3&&(wp>>16)==1){lang=SendMessageW(controls[3],327,0,0);refresh();return 1;}
 if((wp>>16)!=0)return 0;
 if(id==6)browse();
 else if(id==10){inspect();MessageBoxW(h,report,APP,64);}
 else if(id==12||id==13){
 int undo=id==13;
 if(dialog(undo?T("Удалить только перевод?\n\n","Выдаліць толькі пераклад?\n\n","Remove only the translation?\n\n"):T("Установить белорусский перевод?\n\n","Усталяваць беларускі пераклад?\n\n","Install the Belarusian translation?\n\n"),game,L"\\cstrike\\custom\\" TARGET,0x124)==6){
 int ok=change(undo);
 MessageBoxW(h,!ok?FAIL:undo?T("Пакет удалён.","Пакет выдалены.","Pack removed."):T("Файлы проверены. Перезапустите CS:S с языком English.","Файлы правераны. Перазапусціце CS:S з мовай English.","Files verified. Restart CS:S with English selected."),APP,ok?64:16);}
 }else return 0;
 refresh();return 1;
}
void start(void){
 H mutex=CreateMutexW(0,0,L"Local\\CSS_BY_Setup_240");
 if(!mutex||GetLastError()==183)stop(L"Mova Source • Уже запущено / Ужо запушчана / Already running");
 data[0]=_binary_resource_cstrike_english_txt_start;size[0]=_binary_resource_cstrike_english_txt_end-data[0];
 data[1]=_binary_resource_gameui_english_txt_start;size[1]=_binary_resource_gameui_english_txt_end-data[1];
 OleInitialize(0);instance=GetModuleHandleW(0);
 static D dlg[8]={0x80c80880,0,0,0,0,0,0,0};
 if(DialogBoxIndirectParamW(instance,dlg,0,proc,0)==-1)stop(L"Mova Source • Ошибка окна / Памылка акна / Window error");
 ExitProcess(0);
}
