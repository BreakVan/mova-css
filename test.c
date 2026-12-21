#include "setup.c"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <assert.h>
static char* narrow(const W*w){static char out[4][4096];static int k;char*d=out[k++%4];int i=0;while(*w){d[i++]=*w=='\\'?'/':*w;w++;}d[i]=0;return d;}
D GetFileAttributesW(const W*w){struct stat s;return stat(narrow(w),&s)?BAD:S_ISDIR(s.st_mode)?16:128;}
int MultiByteToWideChar(D a,D b,const char*s,int c,W*d,int n){int z=0;while(*s&&z<n-1&&(c<0||z<c)){*d++=*s++;z++;}*d=0;return z;}
H CreateFileW(const W*w,D access,D share,H a,D mode,D flags,H b){FILE*f=fopen(narrow(w),mode==1?"wbx":"rb");return f?f:(H)-1;}
D GetFileSize(H f,D*hi){fseek(f,0,2);D n=ftell(f);rewind(f);return n;}
int ReadFile(H f,H b,D n,D*r,H a){*r=fread(b,1,n,f);return 1;}
int WriteFile(H f,const void*b,D n,D*r,H a){*r=fwrite(b,1,n,f);return 1;}
int CloseHandle(H f){return !fclose(f);}
int FlushFileBuffers(H f){return !fflush(f);}
int CreateDirectoryW(const W*w,H a){return !mkdir(narrow(w),0700);}
int DeleteFileW(const W*w){return !unlink(narrow(w));}
int MoveFileW(const W*a,const W*b){return !exists(b)&&!rename(narrow(a),narrow(b));}
int MessageBoxW(H a,const W*b,const W*c,D flags){return 1;}
void ExitProcess(D n){exit(n);}
H FindFirstFileW(const W*path,H fd){return (H)-1;}
int FindNextFileW(H h,H fd){return 0;}
int FindClose(H h){return 1;}
int lstrcmpiW(const W*a,const W*b){return strcmp(narrow(a),narrow(b));}
int main(){
 join(root,L"Steam",L"");assert(search());assert(!strcmp(narrow(game),"D:/Library/steamapps/common/Counter-Strike Source"));
 data[0]=_binary_resource_cstrike_english_txt_start;size[0]=_binary_resource_cstrike_english_txt_end-data[0];
 data[1]=_binary_resource_gameui_english_txt_start;size[1]=_binary_resource_gameui_english_txt_end-data[1];
 found=1;
 W legacy[N];join(legacy,game,L"\\cstrike\\resource");assert(ensure(legacy));join(legacy,game,L"\\cstrike\\resource\\cstrike_english.txt");assert(writefile(legacy,(B*)"old",3));
 inspect();assert(!blocked&&!ready&&!owned);assert(change(0));assert(ready==total);assert(!change(0));assert(change(1));inspect();assert(!owned&&!exists(orig[0])&&!exists(orig[1])&&!exists(orig[2]));
 assert(writefile(stage[1],(B*)"blocked",7));assert(!change(0));assert(!exists(orig[0]));DeleteFileW(stage[1]);
 assert(change(0));assert(DeleteFileW(orig[0])&&writefile(orig[0],(B*)"user",4));assert(!change(1));assert(readfile(orig[0],filebuf)==4);assert(readfile(legacy,filebuf)==3&&eq(filebuf,"old"));
 assert(DeleteFileW(orig[0]));assert(change(1));assert(!exists(orig[1])&&!exists(orig[2]));
 for(lang=0;lang<3;lang++){inspect();assert(len(report)>30);}
 join(vpath,game,L"\\hl2\\test_dir.vpk");vpk(vpath);assert(serverHits==3&&total==3&&count==3);
 assert(change(0)&&ready==3);assert(change(1));
 join(vpath,game,L"\\hl2\\second_dir.vpk");vpk(vpath);assert(count==4);
 join(loc,game,L"\\\\hl2\\\\servers");assert(ensure(loc));join(temp,loc,L"\\\\serverbrowser_english.txt");
 const char sample[]="\"lang\" { \"Tokens\" { \"s_custom\" \"Unknown value\" \"s_tab\" \"Favorites\" \"s_file\" \"Downloading %s1\" } }";
 assert(writefile(temp,(const B*)sample,sizeof sample-1));cached[0]=0;inspect();assert(hasKey(out[2],L"Unknown value")&&hasKey(out[2],L"s_tab")&&hasKey(out[2],L"Спампоўванне %s1"));
 assert(change(0)&&same(2,orig[2])&&change(1)&&!exists(orig[2]));
 assert(hasKey(out[0],L"ЗНАЙСЦІ СЕРВЕРЫ"));assert(hasKey(out[0],L"Фіксаваць радар"));
 puts("PASS: VPK embedded, numbered archive, preload, untranslated retention, server labels");
 puts("PASS: secondary library, install/uninstall, conflict, modified files, missing file, 3 report languages");
}
int SetFilePointerEx(H f,I pos,I*unused,D method){return fseek(f,pos,0)==0;}
