#include <stdint.h>
#include <stddef.h>
#define W __WCHAR_TYPE__
typedef void *H;
typedef uintptr_t U;
typedef intptr_t I;
typedef uint32_t D;
typedef int B;
typedef struct {int x,y,r,b;} Rect;
typedef struct {H dc; int erase; Rect area; int restore,update; char reserved[32];} Paint;
typedef struct {H hwnd;D msg;U wp;I lp;D time;int x,y;D priv;} Msg;
typedef I (*Proc)(H,D,U,I);
typedef struct {D style; Proc proc; int clsExtra,winExtra; H inst,icon,cursor,brush; const W *menu,*name;} Class;
extern H GetModuleHandleW(const W*),LoadCursorW(H,const W*),GetStockObject(int);
extern unsigned short RegisterClassW(Class*);
extern H CreateWindowExW(D,const W*,const W*,D,int,int,int,int,H,H,H,H);
extern I DefWindowProcW(H,D,U,I),DispatchMessageW(Msg*),SendMessageW(H,D,U,I);
extern B ShowWindow(H,int),GetMessageW(Msg*,H,D,D),TranslateMessage(Msg*),PostMessageW(H,D,U,I),SetWindowTextW(H,const W*),InvalidateRect(H,Rect*,B),GetClientRect(H,Rect*),SetLayeredWindowAttributes(H,D,unsigned char,D),SystemParametersInfoW(D,D,void*,D);
extern void PostQuitMessage(int),ExitProcess(D),Sleep(D);
extern int GetWindowTextW(H,W*,int),SetBkMode(H,int),DrawTextW(H,W*,int,Rect*,D),FillRect(H,Rect*,H);
extern int GetWindowLongW(H,int),SetWindowLongW(H,int,int);
extern B SetWindowPos(H,H,int,int,int,int,D);
extern H BeginPaint(H,Paint*),SelectObject(H,H),CreateSolidBrush(D),CreateFontW(int,int,int,int,int,D,D,D,D,D,D,D,D,const W*);
extern B EndPaint(H,Paint*),DeleteObject(H);
extern D SetTextColor(H,D),GetTickCount(void);
extern U SetTimer(H,U,D,H);
extern H CreateThread(H,U,D(*)(void*),void*,D,D*),GetProcessHeap(void),HeapAlloc(H,D,U);
extern B HeapFree(H,D,H),CloseHandle(H);
extern int MultiByteToWideChar(D,D,const char*,int,W*,int);
extern H WinHttpOpen(const W*,D,const W*,const W*,D),WinHttpConnect(H,const W*,unsigned short,D),WinHttpOpenRequest(H,const W*,const W*,const W*,const W*,const W**,D),WinHttpWebSocketCompleteUpgrade(H,U);
extern B WinHttpSetOption(H,D,void*,D),WinHttpSetTimeouts(H,int,int,int,int),WinHttpSendRequest(H,const W*,D,void*,D,D,U),WinHttpReceiveResponse(H,void*),WinHttpCloseHandle(H);
extern D WinHttpWebSocketSend(H,int,void*,D),WinHttpWebSocketReceive(H,void*,D,D*,int*);
extern void AcquireSRWLockExclusive(void**),ReleaseSRWLockExclusive(void**);
extern int SetProcessDPIAware(void);
enum {update=0x8001, report=0x8002};
static H infoBtn,saverBtns[2];static H panel,overlay,entry,status,moveBtn,inst,font,uiFont,clearBrush,editBrush;
static int editing, generation, count, ow, oh;
static int opacity=255;
static void setOpacity(int value){if(value!=opacity){opacity=value;InvalidateRect(overlay,0,0);}}
static void *socketLock; static H activeSocket;
// kind: 0 chat, 1 follow, 2 subscription, 3 gift, 4 bits, 5 raid. Events stay on screen twice as long.
// emote[i] = {first UTF-16 index, end index, cache slot}. roles: 1 broadcaster, 2 moderator, 4 VIP, 8 subscriber.
typedef struct {W name[90],body[520]; D born; int gen,platform,kind,sample,amount,mention,roles,emotes; short emote[24][3];} Line;
static int limit=6;static Line rows[20]; static H twitchBtn; static char selected[26];
typedef struct {int gen;char channel[26];} Job;
static int len(const char*s){int n=0;while(s[n])n++;return n;}
static int starts(const char*s,const char*p){while(*p)if(*s++!=*p++)return 0;return 1;}
static char* find(char*s,const char*p){for(;*s;s++)if(starts(s,p))return s;return 0;}
static void copy(char*d,const char*s,int n){while(--n>0 && *s)*d++=*s++;*d=0;}
static void decode(W*d,int cap,const char*s,int n){if(n>0){int k=MultiByteToWideChar(65001,0,s,n,d,cap-1);d[k]=0;}else d[0]=0;}
static void append(Line*l);
// Interface language: 0 Arabic, 1 English (chosen in the settings, applied on restart).
static int lang;
static const W*tr(const W*ar,const W*en){return lang?en:ar;}
static const char*tr8(const char*ar,const char*en){return lang?en:ar;}
#include "json.h"
#include "web.h"
#include "extras.h"
#include "streamlabs.h"
#include "updater.h"
#include "obs.h"
static int tagValue(const char*t,const char*key,char*out,int cap){
 int k=len(key);if(!t)return 0;
 while(*t){if(starts(t,key)&&t[k]=='='){t+=k+1;int n=0;while(*t&&*t!=';'&&n<cap-1){char c=*t++;if(c=='\\'&&*t=='s'){c=' ';t++;}out[n++]=c;}out[n]=0;return n>0;}
 while(*t&&*t!=';')t++;if(*t)t++;}
 out[0]=0;return 0;}
static int same(const char*a,const char*b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
static void cat(char*d,const char*s,int cap){int n=len(d);while(*s&&n<cap-1)d[n++]=*s++;d[n]=0;}
static int number(const char*v){int n=0;while(*v>='0'&&*v<='9')n=n*10+*v++-'0';return n;}
// Twitch event text: subs, resubs, gifts, raids (USERNOTICE) and bits (PRIVMSG with a bits tag).
// Returns the kind, 0 for plain chat, -1 for notices that are not shown.
static int eventText(const char*tags,int notice,const char*msg,char*text,int cap,int*amount){
 char v[90];text[0]=0;*amount=1;
 if(!notice){if(!tagValue(tags,"bits",v,16))return 0;*amount=number(v);cat(text,tr8("أرسل ","sent "),cap);cat(text,v,cap);cat(text,tr8(" بتس"," bits"),cap);if(*msg){cat(text," — ",cap);cat(text,msg,cap);}return 4;}
 char id[40];int kind;if(!tagValue(tags,"msg-id",id,40))return -1;
 // Shared chat: the event happened in a partner channel; its real type is in source-msg-id.
 if(same(id,"sharedchatnotice")&&!tagValue(tags,"source-msg-id",id,40))return -1;
 if(same(id,"sub")){kind=2;cat(text,tr8("اشترك","subscribed"),cap);if(tagValue(tags,"msg-param-sub-plan",v,90)&&same(v,"Prime"))cat(text," · Prime",cap);}
 else if(same(id,"resub")){kind=2;cat(text,tr8("جدّد اشتراكه","resubscribed"),cap);if(tagValue(tags,"msg-param-cumulative-months",v,90)){cat(text,tr8(" · الشهر "," · month "),cap);cat(text,v,cap);}}
 else if(same(id,"giftpaidupgrade")||same(id,"anongiftpaidupgrade")||same(id,"primepaidupgrade")){kind=2;cat(text,tr8("كمّل اشتراكه","continued their gifted sub"),cap);}
 else if(same(id,"subgift")||same(id,"anonsubgift")){if(tagValue(tags,"msg-param-community-gift-id",v,90))return -1;
  kind=3;cat(text,tr8("أهدى اشتراك لـ ","gifted a sub to "),cap);if(tagValue(tags,"msg-param-recipient-display-name",v,90))cat(text,v,cap);}
 else if(same(id,"submysterygift")||same(id,"anonsubmysterygift")){kind=3;int n=tagValue(tags,"msg-param-mass-gift-count",v,90)?number(v):1;if(n<1)n=1;*amount=n;
  cat(text,tr8("أهدى ","gifted "),cap);cat(text,n>1?v:"1",cap);cat(text,n>1?tr8(" اشتراكات للشات"," subs to the chat"):tr8(" اشتراك للشات"," sub to the chat"),cap);}
 else if(same(id,"raid")){kind=5;cat(text,tr8("سوّى ريد مع ","raided with "),cap);cat(text,tagValue(tags,"msg-param-viewerCount",v,90)?v:"0",cap);cat(text,tr8(" مشاهد"," viewers"),cap);}
 else return -1;
 if(*msg){cat(text," — ",cap);cat(text,msg,cap);}
 return kind;}
static void chatLine(char*s,int gen){
 char *tags=0;if(*s=='@'){tags=s+1;char*space=find(s," ");if(!space)return;*space=0;s=space+1;}
 if(*s!=':')return;
 char *end=find(s," ");if(!end)return;
 int notice=starts(end," USERNOTICE #");if(!notice&&!starts(end," PRIVMSG #"))return;
 char *body=find(end+1," :");if(!body&&!notice)return;
 const char*msg=body?body+2:"";
 char *name=s+1,*last=find(name,"!");char shown[90];
 if(tagValue(tags,"display-name",shown,90)){name=shown;last=shown+len(shown);}
 else if(notice&&tagValue(tags,"login",shown,90)){name=shown;last=shown+len(shown);}
 else if(!last||last>end)return;
 char text[520];int amount=1;int kind=eventText(tags,notice,msg,text,516,&amount);if(kind<0)return;
 Line*l=HeapAlloc(GetProcessHeap(),8,sizeof(Line));if(!l)return;
 decode(l->name,90,name,last-name);if(kind)decode(l->body,520,text,len(text));else decode(l->body,520,msg,len(msg));
 l->gen=gen;l->platform=1;l->kind=kind;l->amount=amount;
 char v[16];l->sample=tagValue(tags,"x-sample",v,16);
 char list[600];if(tagValue(tags,"badges",list,600))l->roles=readRoles(list);
 if(!kind&&tagValue(tags,"emotes",list,600))readEmotes(l,list);
 if(!PostMessageW(panel,update,0,(I)l))HeapFree(GetProcessHeap(),0,l);
}
static int sendText(H ws,char*s){return !WinHttpWebSocketSend(ws,2,s,len(s));}
static int process(H ws,Job*j,char*s){
 if(starts(s,"PING ")){s[1]='O';return sendText(ws,s);}
 char*cmd=find(s," ");if(*s=='@'&&cmd)cmd=find(cmd+1," ");
 if(cmd&&starts(cmd," 001 ")){char join[40]="JOIN #";copy(join+6,j->channel,26);return sendText(ws,join);}
 if(cmd&&(starts(cmd," ROOMSTATE ")||starts(cmd," 366 ")))PostMessageW(panel,report,j->gen,1);
 if(cmd&&(starts(cmd," RECONNECT")||starts(cmd," 464 ")))return 0;
 chatLine(s,j->gen);return 1;
}
static int current(int gen){AcquireSRWLockExclusive(&socketLock);int ok=generation==gen;ReleaseSRWLockExclusive(&socketLock);return ok;}
static void session(Job*j){
 H base=0,conn=0,req=0,ws=0;char *buf=0;
 base=WinHttpOpen(L"CornerChat/1",4,0,0,0);if(!base)goto done;
 WinHttpSetTimeouts(base,10000,10000,15000,15000);
 conn=WinHttpConnect(base,L"irc-ws.chat.twitch.tv",443,0);if(!conn)goto done;
 req=WinHttpOpenRequest(conn,L"GET",L"/",0,0,0,0x00800000);
 if(!req||!WinHttpSetOption(req,114,0,0)||!WinHttpSendRequest(req,0,0,0,0,0,0)||!WinHttpReceiveResponse(req,0))goto done;
 ws=WinHttpWebSocketCompleteUpgrade(req,0);if(!ws)goto done;
 AcquireSRWLockExclusive(&socketLock);
 if(generation!=j->gen){ReleaseSRWLockExclusive(&socketLock);WinHttpCloseHandle(ws);ws=0;goto done;}
 activeSocket=ws;ReleaseSRWLockExclusive(&socketLock);
 char nick[24]="NICK justinfan";D n=GetTickCount();for(int i=14;i<22;i++){nick[i]='0'+n%10;n/=10;}nick[22]=0;
 if(!sendText(ws,"CAP REQ :twitch.tv/tags twitch.tv/commands")||!sendText(ws,nick))goto done;
 buf=HeapAlloc(GetProcessHeap(),0,65536);if(!buf)goto done;
 D used=0;
 while(current(j->gen)){
 D got=0;int kind=0;if(WinHttpWebSocketReceive(ws,buf+used,65535-used,&got,&kind)||kind==4)break;
 used+=got;buf[used]=0;
 if(kind==2){char*line=buf;while(*line){char*next=find(line,"\n");if(next)*next=0;int size=len(line);if(size&&line[size-1]=='\r')line[size-1]=0;if(!process(ws,j,line))goto done;if(!next)break;line=next+1;}used=0;}
 if(used>=65535)break;
 }
 done:
 if(buf)HeapFree(GetProcessHeap(),0,buf);
 AcquireSRWLockExclusive(&socketLock);
 if(ws&&generation==j->gen&&activeSocket==ws){activeSocket=0;WinHttpCloseHandle(ws);}ReleaseSRWLockExclusive(&socketLock);
 if(req)WinHttpCloseHandle(req);if(conn)WinHttpCloseHandle(conn);if(base)WinHttpCloseHandle(base);
}
static D worker(void*arg){Job*j=arg;while(current(j->gen)){
 PostMessageW(panel,report,j->gen,0);session(j);if(!current(j->gen))break;
 PostMessageW(panel,report,j->gen,2);for(int i=0;i<20&&current(j->gen);i++)Sleep(250);}
 HeapFree(GetProcessHeap(),0,j);return 0;}
static void connectChat(void){
 if(selected[0]){AcquireSRWLockExclusive(&socketLock);generation++;H old=activeSocket;activeSocket=0;ReleaseSRWLockExclusive(&socketLock);
 if(old)WinHttpCloseHandle(old);selected[0]=0;watchLive(0);SetWindowTextW(twitchBtn,tr(L"اتصال",L"Connect"));SetWindowTextW(status,tr(L"غير متصل",L"Not connected"));return;}
 W input[28];int n=GetWindowTextW(entry,input,28);W*w=input;if(w[0]=='@'){w++;n--;}if(n<1||n>25)goto invalid;
 Job*j=HeapAlloc(GetProcessHeap(),8,sizeof(Job));if(!j)return;
 for(int i=0;i<n;i++){int c=w[i];if(c>='A'&&c<='Z')c+=32;
 if(!((c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_')){HeapFree(GetProcessHeap(),0,j);goto invalid;}j->channel[i]=c;}
 AcquireSRWLockExclusive(&socketLock);j->gen=++generation;H old=activeSocket; activeSocket=0;ReleaseSRWLockExclusive(&socketLock);
 if(old)WinHttpCloseHandle(old);
 copy(selected,j->channel,26);watchLive(selected);SetWindowTextW(twitchBtn,tr(L"فصل",L"Disconnect"));
 H t=CreateThread(0,0,worker,j,0,0);if(t)CloseHandle(t);else{selected[0]=0;SetWindowTextW(twitchBtn,tr(L"اتصال",L"Connect"));HeapFree(GetProcessHeap(),0,j);SetWindowTextW(status,tr(L"تعذّر بدء الاتصال",L"Could not start the connection"));}return;
 invalid:SetWindowTextW(status,tr(L"اكتب اسم القناة فقط",L"Type the channel name only"));
}
static void saveOverlayPlace(void){Rect r;if(!GetWindowRect(overlay,&r))return;putPos(L"overlayX",r.x);putPos(L"overlayY",corner<2?r.y:r.b);iniPut(L"overlayCustom",1);}
static void mode(int on){if(editing&&!on)saveOverlayPlace();editing=on;setOpacity(255);SetWindowLongW(overlay,-20,0x80000|0x80|8|(on?0:0x08000020));SetWindowPos(overlay,(H)-1,0,0,0,0,0x37);
 SetWindowTextW(moveBtn,on?tr(L"تثبيت المكان",L"Lock position"):tr(L"تحريك الشات",L"Move chat"));InvalidateRect(overlay,0,0);}
extern D GetModuleFileNameW(H,W*,D),GetPrivateProfileIntW(const W*,const W*,int,const W*);
extern B WritePrivateProfileStringW(const W*,const W*,const W*,const W*);
static W ini[1024];static D messageColor=0xffffff,nameColor=0xffffff,backgroundColor=0x181818;
static D visibleColor(D color){return color==0xff00ff?0xfe00ff:color;}
static void revealBackground(void);
static void commitColor(int names,D picked){D*color=names==2?&backgroundColor:names?&nameColor:&messageColor;
 *color=picked;if(names==2)revealBackground();InvalidateRect(panel,0,1);W value[12];int i=11;value[i]=0;D v=*color;do{value[--i]='0'+v%10;v/=10;}while(v);
 if(ini[0])WritePrivateProfileStringW(L"colors",names==2?L"background":names?L"name":L"messageText",value+i,ini);
 if(!count){Line sample={L"Player",L""};addW(sample.body,tr(L"معاينة ألوان الشات",L"Chat color preview"));append(&sample);}InvalidateRect(overlay,0,0);}
#include "render.h"
#include "panel.h"
#include "popup.h"
static H cornerBtns[4];
static void cornerPoint(int c,int*x,int*y){Rect area={0,0,1280,720};SystemParametersInfoW(48,0,&area,0);
 *x=c&1?area.r-ow-10:area.x+10;*y=c<2?area.y+10:area.b-oh-10;}
static void placeOverlay(int c){corner=c;iniPut(L"corner",c);iniPut(L"overlayCustom",0);int x,y;cornerPoint(c,&x,&y);SetWindowPos(overlay,0,x,y,ow,oh,0x14);InvalidateRect(overlay,0,0);}
static int historyMost(void){return histCount>histShown?histCount-histShown:0;}
static void scrollHistory(int by){if(!histOpen)return;histScroll+=by;if(histScroll>historyMost())histScroll=historyMost();if(histScroll<0)histScroll=0;InvalidateRect(overlay,0,0);}
// Dragging or clicking the scroll bar: the thumb's centre follows the mouse.
static void dragHistory(int y){int room=histTrackH-histThumbH,most=historyMost();if(room<=0||!most)return;
 int pos=y-histTrackTop-histThumbH/2;if(pos<0)pos=0;if(pos>room)pos=room;histScroll=most-pos*most/room;InvalidateRect(overlay,0,0);}
extern B RegisterHotKey(H,int,D,D),UnregisterHotKey(H,int);
static H hotkeyBtns[hotkeyCount],soundBtn;
static void showHotkeys(void){for(int i=0;i<hotkeyCount;i++)if(hotkeyBtns[i]){W name[60];if(i==captureIndex){name[0]=0;addText(name,tr(L"اضغط الأزرار الجديدة…",L"Press the new keys…"));}else hotkeyName(i,name);SetWindowTextW(hotkeyBtns[i],name);InvalidateRect(hotkeyBtns[i],0,0);}}
// Registers the shortcuts with Windows; the scrolling ones only while the history is open, none while one is being changed.
static void browserClosed(int i){Rect r;if(!GetWindowRect(slots[i].host,&r)||r.x<=-30000||r.r-r.x<100)return;
 W k[12]={'t','o','o','l',(W)('0'+i),0},key[14];
 key[0]=0;addW(key,k);addW(key,L"X");putPos(key,r.x);key[0]=0;addW(key,k);addW(key,L"Y");putPos(key,r.y);
 key[0]=0;addW(key,k);addW(key,L"W");putPos(key,r.r-r.x);key[0]=0;addW(key,k);addW(key,L"H");putPos(key,r.b-r.y);}
// 0 = Twitch Stream Manager (title, category, tags, raids...), 1 = the real Twitch popout chat (type, ban, delete as yourself).
static void openTwitchTool(int which){
 W name[70],ch[60];int n=GetWindowTextW(entry,name,70),off=name[0]=='@';n-=off;int ok=n>=1&&n<=25;
 for(int k=0;ok&&k<n;k++){int c=name[k+off];if(c>='A'&&c<='Z')c+=32;if(!((c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_'))ok=0;ch[k]=c;}
 if(!ok){SetWindowTextW(status,tr(L"اكتب اسم قناتك في Twitch أول",L"Type your Twitch channel name first"));showPage(0);ShowWindow(panel,9);SetForegroundWindow(panel);return;}
 ch[n]=0;W url[190]={0};
 if(!which){addW(url,L"https://dashboard.twitch.tv/u/");addW(url,ch);addW(url,L"/stream-manager");}
 else{addW(url,L"https://www.twitch.tv/popout/");addW(url,ch);addW(url,L"/chat?popout=");}
 openBrowser(2+which,url);}
static void registerHotkeys(void){
 for(int i=0;i<hotkeyCount;i++){UnregisterHotKey(panel,i+1);hotFail[i]=0;}
 if(captureIndex<0)for(int i=0;i<hotkeyCount;i++){if(!hotKey[i]||(i>=1&&i<=4))continue;if(!RegisterHotKey(panel,i+1,0x4000|hotMod[i],hotKey[i]))hotFail[i]=1;}
 showHotkeys();}
static void openHistory(int on){
 if(on){Rect r;histHeight=GetWindowRect(overlay,&r)?r.b-r.y:0;if(histHeight<240)histHeight=240;}
 histOpen=on;histScroll=0;histDrag=0;setOpacity(255);
 if(!editing)SetWindowLongW(overlay,-20,0x80000|0x80|8|(on?0:0x08000020));
 registerHotkeys();InvalidateRect(overlay,0,0);}
static void toggleChat(void){chatHidden=!chatHidden;ShowWindow(overlay,chatHidden?0:4);}
extern short GetKeyState(int);
// While a shortcut is being changed, the next key with Ctrl/Alt/Shift/Win (or an F key) becomes the new one.
// Esc cancels; Backspace or Delete removes the shortcut.
static int captureKey(D msg,U vk){
 if(captureIndex<0)return 0;
 if(msg==0x101||msg==0x105)return 1;
 if(msg!=0x100&&msg!=0x104)return 0;
 if(vk==16||vk==17||vk==18||vk==91||vk==92||(vk>=0xa0&&vk<=0xa5))return 1;
 int i=captureIndex,mod=(GetKeyState(0x11)<0?2:0)|(GetKeyState(0x12)<0?1:0)|(GetKeyState(0x10)<0?4:0)|(GetKeyState(0x5b)<0||GetKeyState(0x5c)<0?8:0);
 if(vk==27&&!mod){captureIndex=-1;registerHotkeys();return 1;}
 if((vk==8||vk==46)&&!mod){hotKey[i]=0;hotMod[i]=0;}
 else{if(!mod&&!(vk>=0x70&&vk<=0x87))return 1;
  for(int k=0;k<hotkeyCount;k++)if(k!=i&&hotKey[k]==(int)vk&&hotMod[k]==mod){hotKey[k]=0;hotMod[k]=0;saveHotkey(k);}
  hotKey[i]=(int)vk;hotMod[i]=mod;}
 saveHotkey(i);captureIndex=-1;registerHotkeys();return 1;}
static I overlayProc(H h,D m,U w,I l){if(m==15){animating=0;return draw(h);}if(m==20)return 1;if(m==0x84)return editing?2:histOpen?1:-1;
 if(m==0x20a){int delta=(short)(w>>16);scrollHistory(delta>0?3:-3);return 0;}
 if(histOpen&&m==0x201){int mx=(short)(l&65535),my=(short)(l>>16);if(mx>=ow-22){histDrag=1;SetCapture(h);dragHistory(my);}return 0;}
 if(histOpen&&m==0x200&&histDrag){dragHistory((short)(l>>16));return 0;}
 if(m==0x202&&histDrag){histDrag=0;ReleaseCapture();InvalidateRect(overlay,0,0);return 0;}
 return DefWindowProcW(h,m,w,l);}
// Switching language restarts the program so every label is drawn in the new language.
// The connections that were open come back on their own after the restart.
static void switchLanguage(void){
 iniPut(L"lang",!lang);
 int resume=(selected[0]?1:0)|(slots[0].active?2:0)|(slots[1].active?4:0)|(slActive?8:0);iniPut(L"resume",resume);
 Rect r;if(GetWindowRect(panel,&r)&&r.x>-30000){putPos(L"panelX",r.x);putPos(L"panelY",r.y);}
 W self[1100];selfPath(self,0);char si[104]={0};*(D*)si=104;char pi[24];
 if(CreateProcessW(self,0,0,0,0,0,0,0,si,pi)){CloseHandle(*(H*)pi);CloseHandle(*(H*)(pi+8));ExitProcess(0);}}
static void resumeConnections(void){
 // Connects again whatever was connected when the app was last closed (the timer keeps "resume" up to date).
 int resume=iniInt(L"resume",0,0,15);if(!resume)return;
 if(resume&1)connectChat();if(resume&2)toggleWeb(&slots[0]);if(resume&4)toggleWeb(&slots[1]);if(resume&8)slToggle();}
static I panelProc(H h,D m,U w,I l){
 if(m==15)return panelPaint(h);
 if(m==0x2b)return panelButton((DrawItem*)l);
 if(m==0x2c){struct Measure {D kind,id,item,width,height;U data;};struct Measure*measure=(void*)l;if(measure->kind==3){measure->height=23;return 1;}}
 if(m==0x138||m==0x133||m==0x134){H dc=(H)w;H ctrl=(H)l;int id=GetDlgCtrlID(ctrl);SetBkMode(dc,1);
 SetTextColor(dc,id>=310&&id<=314?themeColor(C_HINT):themeColor(C_TEXT));SetBkColor(dc,m==0x138?themeColor(C_CARD):themeColor(C_FIELD));
 return (I)(m==0x138?cardBrush:textBoxBrush);}
 if(m==0x111){int code=(int)(w>>16),cid=(int)(w&65535);
 if(cid>=200&&cid<=202){if(code==0x300){W t[70];GetWindowTextW((H)l,t,70);saveText(cid==200?L"twitch":cid==201?L"kick":L"tiktok",t);}return 0;}
 if(cid==205){if(code==0x300){static W t[2048];GetWindowTextW((H)l,t,2048);saveText(slService?L"streamelements":L"streamlabs",t);}return 0;}
 if(cid==206){if(code==0x300){W t[200];GetWindowTextW((H)l,t,200);saveText(L"obspass",t);}return 0;}
 if(code==0&&cid>=263&&cid<=267){if(cid==263)obsStream();else if(cid==264)obsRecord();else if(cid==265)obsMicToggle();else obsStep(cid==266?1:-1);return 0;}
 if(cid==127){if(code==0)obsToggle();return 0;}
 if(cid==125||cid==126){slChoose(cid-125);return 0;}
 if(cid==160){if(code==0)runUpdate();return 0;}
 if(cid>=240&&cid<=243){if(code==0){uiTheme=cid-240;iniPut(L"theme",uiTheme);applyTheme();}return 0;}
 if((cid==247||cid==248)&&code==0){saverMode=cid==247;iniPut(L"saver",saverMode);for(int i=2;i<4;i++)if(saverMode&&slots[i].active&&!slots[i].shown){slots[i].shown=1;hideBrowser(i);}InvalidateRect(saverBtns[0],0,0);InvalidateRect(saverBtns[1],0,0);return 0;}
 if(cid==249&&code==0){showInfo(infoBtn);return 0;}
 if(cid==245||cid==246){if(code==0&&(cid==245)!=(lang==1))switchLanguage();return 0;}
 if(cid>=600&&cid<600+hotkeyCount){if(code==0){captureIndex=cid-600;registerHotkeys();SetFocus(panel);}return 0;}
 if(code==5&&(cid==101||cid==121||cid==122||cid==124))return 0;
 if(cid==124){slToggle();return 0;}
 if(cid==203||cid==204){if(code==0x300){W*list=cid==203?botList:wordList;GetWindowTextW((H)l,list,300);saveList(cid==203?L"bots":L"words",list);}return 0;}
 if(cid>=180&&cid<=188){flipToggle(cid);InvalidateRect((H)l,0,0);return 0;}
 if(cid>=190&&cid<=193){placeOverlay(cid-190);for(int k=190;k<=193;k++)InvalidateRect(cornerBtns[k-190],0,0);return 0;}
 switch(w&65535){case 170:case 171:case 172:case 173:case 174:case 175:if(captureIndex>=0){captureIndex=-1;registerHotkeys();}showPage((w&65535)-170);iniPut(L"page",currentPage);break;case 145:case 146:case 147:case 144:case 140:case 111:case 112:openPopup(w&65535);break;
 case 121:case 122:{Slot*s=&slots[(w&65535)-121];W t[70];GetWindowTextW(s->field,t,70);if(!s->active)setOwnName(1+(int)(s-slots),t);toggleWeb(s);break;}
 case 161:case 162:openTwitchTool((w&65535)-161);break;
 case 131:case 132:{Slot*s=&slots[(w&65535)-131];if(s->active)ShowWindow(s->host,5);else statusWeb(s,tr(L"اتصل بالقناة أولاً",L"Connect to the channel first"));break;}case 101:{W t[70];GetWindowTextW(entry,t,70);if(!selected[0])setOwnName(0,t);connectChat();break;}case 102:{static int preview;int k=preview++%8;
 // Twitch samples are real IRC lines that go through the same parser as the live chat.
 const char*line=k==0?"@badges=moderator/1,subscriber/6;emotes=25:0-4;display-name=Player;x-sample=1 :player!player@player.tmi.twitch.tv PRIVMSG #test :Kappa الشات واضح 👋":
  k==1?"@badges=subscriber/3;display-name=Player;msg-id=resub;msg-param-cumulative-months=3;x-sample=1 :tmi.twitch.tv USERNOTICE #test :كمل يا بطل":
  k==2?"@badges=vip/1;display-name=Player;msg-id=submysterygift;msg-param-mass-gift-count=5;x-sample=1 :tmi.twitch.tv USERNOTICE #test":
  k==3?"@bits=100;badges=vip/1;display-name=Player;x-sample=1 :player!player@player.tmi.twitch.tv PRIVMSG #test :Cheer100 حماس":
  k==4?"@display-name=Player;msg-id=raid;msg-param-viewerCount=25;x-sample=1 :tmi.twitch.tv USERNOTICE #test":0;
 if(line){char raw[420];copy(raw,line,420);chatLine(raw,generation);break;}
 Line sample={L"Player",L"",0,0};sample.sample=1;const W*text;
 if(k==5){sample.platform=3;sample.kind=1;text=tr(L"تابع القناة",L"followed");}
 else if(k==6){sample.platform=3;sample.kind=3;text=tr(L"أرسل Rose ×5",L"sent Rose ×5");}
 else{sample.platform=2;text=ownNames[0][0]?tr(L"هلا والله @",L"hey @"):tr(L"الشات واضح 👋",L"chat looks good 👋");}
 W*d=sample.body;while(*text)*d++=*text++;if(k==7&&ownNames[0][0])for(const W*n=ownNames[0];*n;)*d++=*n++;*d=0;
 append(&sample);break;}
 case 103:mode(!editing);break;case 104:mode(0);ShowWindow(panel,6);break;}return 0;}
 if(m==emoteReady){releaseWaiting();InvalidateRect(overlay,0,0);return 0;}
 if(m==streamUpdate){append((Line*)l);HeapFree(GetProcessHeap(),0,(H)l);return 0;}
 if(m==streamReport){slShowState((int)w,(int)l);return 0;}
 if(m==obsReport){obsShowState((int)w,(int)l);return 0;}
 if(m==obsPacket){if((int)w==obsGen)obsRead((char*)l);HeapFree(GetProcessHeap(),0,(H)l);return 0;}
 if(m==liveUpdate){InvalidateRect(overlay,0,0);return 0;}
 if(m==updateFound){updateResult(1,0);return 0;}
 if(m==updateNone||m==updateError){updateResult(0,m==updateError);return 0;}
 if(m==updateFailed){SetWindowTextW(updateBtn,tr(L"تعذّر التحديث · جرّب مرة ثانية",L"Update failed · try again"));return 0;}
 if(m==0x312){int k=(int)w;if(k==1)openHistory(!histOpen);else if(k==2)scrollHistory(3);else if(k==3)scrollHistory(-3);else if(k==4)scrollHistory(12);else if(k==5)scrollHistory(-12);
  else if(k==6)toggleChat();else if(k==7){count=0;InvalidateRect(overlay,0,0);}else if(k==8){flipToggle(180);if(soundBtn)InvalidateRect(soundBtn,0,0);if(soundOn)chime();}else if(k==9||k==10)openTwitchTool(k-9);else if(k==11)obsStream();else if(k==12)obsRecord();else if(k==13)obsMicToggle();else if(k==14)obsStep(1);else if(k==15)obsStep(-1);return 0;}
 if(m==update){Line*item=(Line*)l;if(item->gen==generation)arrive(item);else HeapFree(GetProcessHeap(),0,item);return 0;}
 if(m==report){if((int)w==generation)SetWindowTextW(status,l==1?tr(L"متصل بالشات",L"Connected to chat"):l==2?tr(L"انقطع الاتصال. نحاول مجددًا…",L"Disconnected. Retrying…"):tr(L"جارٍ الاتصال…",L"Connecting…"));return 0;}
 if(m==0x113&&w==2){if(animating&&!chatHidden&&opacity>0)InvalidateRect(overlay,0,0);return 0;}
 if(m==0x113){pollWeb();slPing();obsTick();if(waitCount)releaseWaiting();{static int saved=-1;int now=(selected[0]?1:0)|(slots[0].active?2:0)|(slots[1].active?4:0)|(slActive?8:0);if(now!=saved){saved=now;iniPut(L"resume",now);}}{static int tries;if(tries<20){tries++;int failed=0;for(int i=0;i<hotkeyCount;i++)failed|=hotFail[i];if(failed&&tries%4==0)registerHotkeys();}}{static D lastTick;D t=GetTickCount();if(((liveViewers>=0&&viewersOn)||(obsReady&&obsLive))&&(count||editing)&&t-lastTick>=1000){lastTick=t;InvalidateRect(overlay,0,0);}}D now=GetTickCount();
 if(count&&!editing&&!histOpen){int left=0;for(int i=0;i<count;i++){int r=(int)lifeOf(rows+i)-(int)(now-rows[i].born);if(r>left)left=r;}setOpacity(left>1000?255:left<=0?0:left*255/1000);}
 for(int i=0;i<count;){if(now-rows[i].born>=lifeOf(rows+i)){for(int k=i+1;k<count;k++)rows[k-1]=rows[k];count--;InvalidateRect(overlay,0,0);}else i++;}return 0;}
 if(m==2){Rect r;if(GetWindowRect(h,&r)&&r.x>-30000){putPos(L"panelX",r.x);putPos(L"panelY",r.y);}if(editing)saveOverlayPlace();PostQuitMessage(0);return 0;}return DefWindowProcW(h,m,w,l);}
static H control(const W*cls,const W*label,int y,int height,int id,D style){
 H h=CreateWindowExW(id==100?0x200:0,cls,label,0x50000000|style,18,y,278,height,panel,(H)(U)id,inst,0);SendMessageW(h,0x30,(U)uiFont,1);return h;}
static H place(const W*cls,const W*label,int x,int y,int width,int height,int id,D style){
 if(lang&&(style&3)==2&&equalW(cls,L"STATIC"))style&=~3u;
 H h=CreateWindowExW(0,cls,label,0x50000000|style|(equalW(cls,L"BUTTON")?0x1000b:equalW(cls,L"COMBOBOX")?0x210:0),x,y,width,height,panel,(H)(U)id,inst,0);
 if(equalW(cls,L"COMBOBOX")||equalW(cls,L"EDIT"))SetWindowTheme(h,L"DarkMode_Explorer",0);
 if(buildingPage>=0&&pageCount[buildingPage]<24)pageControls[buildingPage][pageCount[buildingPage]++]=h;
 SendMessageW(h,0x30,(U)uiFont,1);return h;}
void entrypoint(void){
 CoInitializeEx(0,2);SetEnvironmentVariableW(L"WEBVIEW2_ADDITIONAL_BROWSER_ARGUMENTS",L"--mute-audio");
 vt[0]=(H)query;vt[1]=(H)ref;vt[2]=(H)ref;vt[3]=(H)completed;
 D nch=GetModuleFileNameW(0,ini,1000);if(nch&&nch<1000){while(nch&&ini[nch-1]!=92)nch--;const W*file=L"CornerChat.ini";while(*file)ini[nch++]=*file++;ini[nch]=0;
 loadExtras();loadHotkeys();lang=iniInt(L"lang",1,0,1);messageColor=GetPrivateProfileIntW(L"colors",L"messageText",messageColor,ini)&0xffffff;nameColor=GetPrivateProfileIntW(L"colors",L"name",nameColor,ini)&0xffffff;}else{ini[0]=0;lang=1;}
 SetProcessDPIAware();inst=GetModuleHandleW(0);H cursor=LoadCursorW(0,(W*)32512);
 clearBrush=CreateSolidBrush(0xff00ff);editBrush=CreateSolidBrush(0x34291e);
 const W*iconId=(const W*)101;
 largeIcon=LoadImageW(inst,iconId,1,GetSystemMetrics(11),GetSystemMetrics(12),0x8000);
 smallIcon=LoadImageW(inst,iconId,1,GetSystemMetrics(49),GetSystemMetrics(50),0x8000);
 brandIcon=LoadImageW(inst,iconId,1,48,48,0x8000);
 Class c={0};c.icon=largeIcon;c.proc=overlayProc;c.inst=inst;c.cursor=cursor;c.name=L"CornerChatOverlay";RegisterClassW(&c);
 uiTheme=iniInt(L"theme",0,0,3);applyTheme();saverMode=iniInt(L"saver",0,0,1);
c.proc=panelProc;c.brush=pageBrush;c.name=L"CornerChatSettings";RegisterClassW(&c);
 D loaded=0;AddFontMemResourceEx((void*)inter_start,(D)(inter_end-inter_start),0,&loaded);
 const W*family=loaded?L"CornerChat UI":L"Segoe UI";uiFamily=family;
 chatSize=settingNumber(L"chatSize",settingNumber(L"nameSize",18,12,40),12,40)&~1;
 backPct=settingNumber(L"overlayOpacity",0,0,100);
 backgroundColor=GetPrivateProfileIntW(L"colors",L"background",0x181818,ini)&0xffffff;
 updateFont(&font,chatSize,400);updateFont(&boldFont,chatSize,700);
 heroFont=CreateFontW(-39,0,0,0,700,0,0,0,1,0,0,5,0,family);
 headingFont=CreateFontW(-28,0,0,0,700,0,0,0,1,0,0,5,0,family);
 sectionFont=CreateFontW(-16,0,0,0,600,0,0,0,1,0,0,5,0,family);
 smallFont=CreateFontW(-14,0,0,0,400,0,0,0,1,0,0,5,0,family);
 uiFont=CreateFontW(-16,0,0,0,400,0,0,0,1,0,0,0,0,family);
 Rect area={0,0,1280,720};SystemParametersInfoW(48,0,&area,0);ow=area.r-area.x>442?420:area.r-area.x-16;oh=200;
 int ox,oy;cornerPoint(corner,&ox,&oy);
 if(iniInt(L"overlayCustom",0,0,1)){int sx=iniPos(L"overlayX"),sy=iniPos(L"overlayY");
  if(sx>-999999&&sy>-999999&&sx>=area.x-ow+40&&sx<=area.r-40&&sy>=area.y&&sy<=area.b+oh){ox=sx;oy=corner<2?sy:sy-oh;}}
 overlay=CreateWindowExW(0x080800a8,L"CornerChatOverlay",L"",0x80000000,ox,oy,ow,oh,0,0,inst,0);
 ShowWindow(overlay,4);
 int px=iniPos(L"panelX"),py=iniPos(L"panelY");if(px<area.x-800||px>area.r-100||py<area.y-10||py>area.b-100){px=(int)0x80000000;py=0;}
 panel=CreateWindowExW(0,L"CornerChatSettings",L"CornerChat",0x00ca0000,px,py,904,668,0,0,inst,0);
 darkTitle(panel);SendMessageW(panel,0x80,0,(I)smallIcon);SendMessageW(panel,0x80,1,(I)largeIcon);
 c.proc=popupProc;c.name=L"CornerChatPicker";RegisterClassW(&c);
 c.proc=hostProc;c.name=L"CornerChatSource";RegisterClassW(&c);
 c.proc=infoProc;c.name=L"CornerChatInfo";RegisterClassW(&c);infoWin=CreateWindowExW(0x88,L"CornerChatInfo",L"",0x80000000,0,0,480,416,panel,0,inst,0);
 place(L"BUTTON",tr(L"قنوات البث",L"Channels"),14,108,156,40,170,0);
 place(L"BUTTON",tr(L"مظهر الشات",L"Chat look"),14,153,156,40,171,0);
 place(L"BUTTON",tr(L"التنبيهات والفلاتر",L"Alerts & filters"),14,198,156,40,172,0);
 place(L"BUTTON",tr(L"الاختصارات",L"Shortcuts"),14,243,156,40,173,0);
 place(L"BUTTON",tr(L"المظهر واللغة",L"Theme & language"),14,288,156,40,174,0);
 place(L"BUTTON",L"OBS",14,333,156,40,175,0);
 place(L"BUTTON",tr(L"إدارة البث",L"Stream Manager"),14,392,156,36,161,0);
 place(L"BUTTON",tr(L"شات Twitch",L"Twitch chat"),14,433,156,36,162,0);
 place(L"BUTTON",tr(L"رسالة تجريبية",L"Test message"),14,474,156,36,102,0);
 moveBtn=place(L"BUTTON",tr(L"تحريك الشات",L"Move chat"),14,515,156,36,103,0);
 updateBtn=place(L"BUTTON",tr(L"تحقق من التحديثات",L"Check for updates"),14,556,156,36,160,0);
 buildingPage=0;
 for(int i=0;i<3;i++){int y=201+i*100;
 const W*platform=i==0?L"Twitch":i==1?L"Kick":L"TikTok LIVE";
 H platformName=place(L"STATIC",platform,231,y+3,160,28,300+i,0);SendMessageW(platformName,0x30,(U)sectionFont,1);
 H field=place(L"EDIT",L"",243,y+40,330,26,200+i,0x80);
 H btn=place(L"BUTTON",tr(L"اتصال",L"Connect"),596,y+36,104,34,i?120+i:101,0);
 H hint=place(L"STATIC",tr(L"غير متصل",L"Not connected"),407,y+3,434,28,310+i,2);
 SendMessageW(hint,0x30,(U)smallFont,1);if(!i){entry=field;status=hint;twitchBtn=btn;}else{Slot*s=&slots[i-1];s->field=field;s->btn=btn;s->label=hint;
 place(L"BUTTON",tr(L"عرض الصفحة",L"Show page"),710,y+36,133,34,130+i,0);
 s->host=CreateWindowExW(0,L"CornerChatSource",platform,0xcf0000,0x80000000,0,750,630,0,0,inst,0);darkTitle(s->host);}}
 for(int i=2;i<4;i++){W k[12]={'t','o','o','l',(W)('0'+i),0},kx[14],ky[14],kw[14],kh[14];kx[0]=ky[0]=kw[0]=kh[0]=0;addW(kx,k);addW(kx,L"X");addW(ky,k);addW(ky,L"Y");addW(kw,k);addW(kw,L"W");addW(kh,k);addW(kh,L"H");
  int x=iniPos(kx),y=iniPos(ky),wd=iniPos(kw),ht=iniPos(kh);if(wd<320||wd>5000||ht<300||ht>4000){wd=i==2?1280:460;ht=i==2?820:760;}
  if(x<area.x-wd+80||x>area.r-80||y<area.y-10||y>area.b-80){x=(int)0x80000000;y=0;}
  slots[i].host=CreateWindowExW(0,L"CornerChatSource",i==2?tr(L"إدارة البث · Twitch",L"Stream Manager · Twitch"):tr(L"شات Twitch",L"Twitch chat"),0xcf0000,x,y,wd,ht,0,0,inst,0);darkTitle(slots[i].host);
  SendMessageW(slots[i].host,0x80,0,(I)smallIcon);SendMessageW(slots[i].host,0x80,1,(I)largeIcon);}
 {slPick[0]=place(L"BUTTON",L"Streamlabs",229,502,110,28,125,0);slPick[1]=place(L"BUTTON",L"StreamElements",343,502,130,28,126,0);
  slStatus=place(L"STATIC",tr(L"غير متصل",L"Not connected"),477,502,98,28,313,2);SendMessageW(slStatus,0x30,(U)smallFont,1);
  slField=place(L"EDIT",L"",243,538,215,26,205,0x80|0x20);slBtn=place(L"BUTTON",tr(L"اتصال",L"Connect"),480,534,95,34,124,0);}
 buildingPage=1;
 place(L"BUTTON",tr(L"لون الرسائل",L"Message color"),230,253,196,43,111,0);place(L"BUTTON",tr(L"لون الأسماء",L"Name color"),437,253,196,43,112,0);
 place(L"BUTTON",tr(L"لون الخلفية",L"Background color"),644,253,196,43,144,0);
 place(L"STATIC",tr(L"عدد الرسائل",L"Messages shown"),230,390,188,25,0,2);
 limit=(int)GetPrivateProfileIntW(L"display",L"messages",6,ini);if(limit<1||limit>20)limit=6;
 limitBox=place(L"BUTTON",L"",230,421,190,39,140,0);
 for(int i=0;i<2;i++){int x=i==0?437:644;
 place(L"STATIC",i==0?tr(L"حجم الشات",L"Chat size"):tr(L"عتامة الخلفية",L"Background opacity"),x,390,188,25,0,2);
 appearanceBox[i]=place(L"BUTTON",L"",x,421,196,39,145+i,0);}
 buildingPage=2;
 for(int i=0;i<9;i++){const W*t=i==0?tr(L"الصوت",L"Sound"):i==1?tr(L"الفولو",L"Follows"):i==2?tr(L"الاشتراكات",L"Subs"):i==3?tr(L"الهدايا",L"Gifts"):i==4?tr(L"البتس",L"Bits"):i==5?tr(L"الريد",L"Raids"):i==6?tr(L"التبرعات",L"Donations"):i==7?tr(L"العداد",L"Counter"):tr(L"المشاهدين",L"Viewers");
  H b=place(L"BUTTON",t,228+i*70,236,65,40,180+i,0);if(!i)soundBtn=b;}
 place(L"STATIC",tr(L"بوتات مخفية",L"Hidden bots"),700,350,145,28,0,2);place(L"STATIC",tr(L"كلمات مخفية",L"Hidden words"),700,392,145,28,0,2);
 place(L"EDIT",botList,243,350,435,26,203,0x80);place(L"EDIT",wordList,243,392,435,26,204,0x80);
 for(int i=0;i<4;i++){const W*t=i==0?tr(L"أعلى يسار",L"Top left"):i==1?tr(L"أعلى يمين",L"Top right"):i==2?tr(L"أسفل يسار",L"Bottom left"):tr(L"أسفل يمين",L"Bottom right");cornerBtns[i]=place(L"BUTTON",t,228+i*88,484,82,34,190+i,0);}
 place(L"STATIC",tr(L"مدة الرسائل",L"Message time"),440,532,132,28,0,2);
 durationBox=place(L"BUTTON",L"",228,528,200,34,147,0);
 buildingPage=3;
 for(int i=0,slot=0;i<hotkeyCount;i++){if(i>=1&&i<=4)continue;int col=slot%3,row=slot/3,x=226+col*212,y=198+row*76;slot++;
  const W*t=i==0?tr(L"فتح وقفل سجل الشات",L"Open/close chat history"):i==1?tr(L"السجل: لفوق",L"History: up"):i==2?tr(L"السجل: لتحت",L"History: down"):i==3?tr(L"السجل: صفحة لفوق",L"History: page up"):i==4?tr(L"السجل: صفحة لتحت",L"History: page down"):i==5?tr(L"إخفاء وإظهار الشات",L"Hide/show chat"):i==6?tr(L"مسح الشات",L"Clear chat"):i==7?tr(L"تشغيل وإطفاء الصوت",L"Sound on/off"):i==8?tr(L"إدارة البث (Twitch)",L"Stream Manager (Twitch)"):i==9?tr(L"شات Twitch الحقيقي",L"Real Twitch chat"):i==10?tr(L"بدء وإيقاف البث (OBS)",L"Start/stop stream (OBS)"):i==11?tr(L"بدء وإيقاف التسجيل (OBS)",L"Start/stop recording (OBS)"):i==12?tr(L"كتم المايك (OBS)",L"Mute mic (OBS)"):i==13?tr(L"المشهد التالي (OBS)",L"Next scene (OBS)"):tr(L"المشهد السابق (OBS)",L"Previous scene (OBS)");
  H label=place(L"STATIC",t,x,y,200,26,0,2);SendMessageW(label,0x30,(U)smallFont,1);
  hotkeyBtns[i]=place(L"BUTTON",L"",x,y+28,200,36,600+i,0);}
 refreshValues();
 buildingPage=4;
 for(int i=0;i<4;i++)place(L"BUTTON",i==0?tr(L"داكن",L"Dark"):i==1?tr(L"وردي",L"Pink"):i==2?tr(L"أزرق",L"Blue"):tr(L"أسود وذهبي",L"Black & gold"),231+i*157,232,147,44,240+i,0);
 place(L"BUTTON",L"English",231,342,197,44,245,0);place(L"BUTTON",L"العربية",440,342,197,44,246,0);
 {int bx=lang?560:231;saverBtns[0]=place(L"BUTTON",tr(L"توفير الموارد",L"Resource saver"),bx,445,150,40,247,0);saverBtns[1]=place(L"BUTTON",tr(L"عادي",L"Normal"),bx+158,445,110,40,248,0);
  infoBtn=place(L"BUTTON",L"!",lang?430:552,447,36,36,249,0);}
 buildingPage=5;
 obsField=place(L"EDIT",L"",243,240,330,26,206,0x80|0x20);obsBtn=place(L"BUTTON",tr(L"اتصال",L"Connect"),596,236,104,34,127,0);
 obsStatus=place(L"STATIC",tr(L"غير متصل",L"Not connected"),407,199,434,28,314,2);SendMessageW(obsStatus,0x30,(U)smallFont,1);
 obsStreamBtn=place(L"BUTTON",L"",231,372,200,44,263,0);obsRecBtn=place(L"BUTTON",L"",441,372,200,44,264,0);obsMicBtn=place(L"BUTTON",L"",651,372,195,44,265,0);
 place(L"BUTTON",lang?L"<":L">",231,492,52,40,267,0);obsSceneLabel=place(L"STATIC",L"",291,498,238,28,315,1);place(L"BUTTON",lang?L">":L"<",537,492,52,40,266,0);
 obsButtons();
 buildingPage=-1;showPage(iniInt(L"page",0,0,5));
 {W t[70];loadText(L"twitch",t,70);SetWindowTextW(entry,t);setOwnName(0,t);
  for(int i=0;i<2;i++){loadText(i?L"tiktok":L"kick",t,70);SetWindowTextW(slots[i].field,t);setOwnName(1+i,t);}
  slService=iniInt(L"service",0,0,1);static W token[2048];loadText(slService?L"streamelements":L"streamlabs",token,2048);SetWindowTextW(slField,token);}
 place(L"BUTTON",tr(L"تصغير والعودة للعبة",L"Minimize, back to game"),602,511,262,40,104,0);
 {W t[200];loadText(L"obspass",t,200);SetWindowTextW(obsField,t);}
 ShowWindow(panel,5);SetTimer(panel,1,250,0);SetTimer(panel,2,50,0);registerHotkeys();startUpdateCheck();resumeConnections();if(iniInt(L"obs",0,0,1))obsToggle();
 Msg msg;while(GetMessageW(&msg,0,0,0)>0){if(captureKey(msg.msg,msg.wp))continue;if(popup&&msg.msg==0x100&&msg.wp==27){endPopup();continue;}
 if(popup&&IsDialogMessageW(popup,&msg))continue;TranslateMessage(&msg);DispatchMessageW(&msg);}ExitProcess(0);}
