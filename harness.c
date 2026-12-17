#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#define MS __attribute__((ms_abi))
typedef uintptr_t U;
typedef const unsigned short* Str;
static int fields, buttons, limits, shown, loaded;
static int same(Str s,const char*t){if(!s)return 0;while(*s&&*t&&*s==*t){s++;t++;}return !*s&&!*t;}
static U MS noop(void){return 0;}
static U MS window(U ex,Str cls,Str title,U style,int x,int y,int w,int h,U parent,U id){
 if(same(cls,"EDIT"))fields++;
 if(same(cls,"BUTTON")){assert((style&15)==11);buttons++;}
 if(same(cls,"CornerChatSettings"))return 77;
 return 42;
}
static U MS show(U h,int cmd){if(h==77&&cmd==5)shown++;return 1;}
static U MS send(U h,U msg,U wp,U lp){if(msg==0x143)limits++;return 1;}
static U MS font(const unsigned char*p,unsigned n,void*r,unsigned*out){assert(n>10000&&p[0]==0&&p[1]==1);*out=1;loaded++;return 1;}
static U MS done(void){assert(fields==7&&buttons==66&&limits==0&&shown==1&&loaded==1);puts("PE startup reached settings: 7 text fields, 66 buttons including Streamlabs, StreamElements, OBS, alerts and shortcuts");fflush(stdout);exit(0);}
void* resolve(const char*s){
 if(!strcmp(s,"CreateWindowExW"))return window;
 if(!strcmp(s,"ShowWindow"))return show;
 if(!strcmp(s,"SendMessageW"))return send;
 if(!strcmp(s,"AddFontMemResourceEx"))return font;
 if(!strcmp(s,"ExitProcess"))return done;
 return noop;
}
void run(void*p){((void(MS*)(void))p)();}
