#include "reader.inc"
extern int CoInitializeEx(H,D),SHGetFolderPathW(H,int,H,D,W*);
extern H FindFirstFileW(const W*,H),LoadLibraryExW(const W*,H,D),GetProcAddress(H,const char*);
extern H GetForegroundWindow(void);extern B SetForegroundWindow(H);
extern B FindNextFileW(H,H),FindClose(H),DestroyWindow(H),SetEnvironmentVariableW(const W*,const W*);
extern int WideCharToMultiByte(D,D,const W*,int,char*,int,const char*,int*);
typedef struct {D attr,times[6],hi,lo,res[2]; W name[260],alt[14];} FindInfo;
static int wlen(const W*s){int n=0;while(s[n])n++;return n;}
static void addW(W*d,const W*s){int i=wlen(d);while(*s)d[i++]=*s++;d[i]=0;}
static int newer(const W*a,const W*b){
 for(int i=0;i<4;i++){unsigned x=0,y=0;while(*a>='0'&&*a<='9')x=x*10+*a++-'0';while(*b>='0'&&*b<='9')y=y*10+*b++-'0';if(x!=y)return x>y;if(*a=='.')a++;if(*b=='.')b++;}return 0;}
static H loadRuntime(void){
 for(int root=0;root<3;root++){W path[600]={0},pattern[650]={0},best[64]={0};FindInfo data;
 if(SHGetFolderPathW(0,root==0?42:root==1?38:28,0,0,path)<0)continue;
 addW(path,L"\\Microsoft\\EdgeWebView\\Application\\");addW(pattern,path);addW(pattern,L"*");H search=FindFirstFileW(pattern,&data);if(search==(H)-1)continue;
 do{int n=wlen(data.name);if(!(data.attr&16)||n>60||!n)continue;int valid=1;for(int k=0;k<n;k++)if((data.name[k]<'0'||data.name[k]>'9')&&data.name[k]!='.')valid=0;
 if(valid&&newer(data.name,best)){best[0]=0;addW(best,data.name);}}while(FindNextFileW(search,&data));FindClose(search);
 if(!best[0])continue;addW(path,best);addW(path,L"\\EBWebView\\x64\\EmbeddedBrowserWebView.dll");
 H lib=LoadLibraryExW(path,0,0x1100);if(lib)return lib;
 }return 0;}
typedef I (*Method)(H,...);
#define CALL(o,n,...) ((*(Method**)(o))[n])((o),##__VA_ARGS__)
typedef struct Slot Slot;
typedef struct {H *vt;Slot*s;int kind;int version;} Callback;
struct Slot {H field,btn,label,preview,host,ctrl,view;int active,creating,polling,version,shown;D last;W channel[65],url[190],opened[190],path[110],script[sizeof(readerJS)/sizeof(W)+256];Callback create,read;};
static Slot slots[4];static void browserClosed(int i);static int saverMode;static void hideBrowser(int i);static H env,lib;static int starting;static H vt[4];static Callback environmentCallback;
static I query(Callback*c,const void*i,H*out){if(!out)return (int)0x80004003;*out=0;
 static const unsigned char ids[4][16]={{0,0,0,0,0,0,0,0,192,0,0,0,0,0,0,70},{137,51,138,78,216,201,210,75,182,181,18,79,238,108,193,77},{243,25,72,108,183,201,96,66,129,39,201,245,189,231,246,140},{114,17,81,73,103,204,202,75,153,35,19,113,18,244,196,204}};
 for(int k=0;k<4;k++){if(k&&k!=1+c->kind)continue;int n=0;while(n<16&&ids[k][n]==((const unsigned char*)i)[n])n++;if(n==16){*out=c;return 0;}}return (int)0x80004002;}
static D ref(Callback*c){(void)c;return 2;}
static void statusWeb(Slot*s,const W*text){if(s->label)SetWindowTextW(s->label,text);}
static void closeWeb(Slot*s){
 s->active=0;s->version++;
 if(s->ctrl){CALL(s->ctrl,24);CALL(s->ctrl,2);s->ctrl=0;}if(s->view){CALL(s->view,2);s->view=0;}
 if(s->host)ShowWindow(s->host,0);s->shown=0;s->opened[0]=0;if(s->btn)SetWindowTextW(s->btn,tr(L"اتصال",L"Connect"));}
static void failWeb(Slot*s,const W*t){closeWeb(s);statusWeb(s,t);if(!s->label&&s->host){SetWindowTextW(s->host,t);ShowWindow(s->host,5);s->shown=1;}}
static void navigateWeb(Slot*s){if((int)CALL(s->view,5,s->url)<0)failWeb(s,tr(L"تعذّر فتح صفحة القناة",L"Could not open the channel page"));else{s->opened[0]=0;addW(s->opened,s->url);statusWeb(s,tr(L"جارٍ فتح الشات…",L"Opening chat…"));}}
static void createView(Slot*s){if(!s->active||s->creating||!env)return;s->creating=1;
 s->create=(Callback){vt,s,1,s->version};if((int)CALL(env,3,s->host,&s->create)<0){s->creating=0;failWeb(s,tr(L"تعذّر بدء نافذة الشات",L"Could not start the chat window"));}}
static void readResult(Slot*s,const W*json){
 static char payload[65536];if(!json||*json!='['||!WideCharToMultiByte(65001,0,json,-1,payload,sizeof(payload),0,0)){statusWeb(s,tr(L"تعذرت القراءة · افتح الصفحة",L"Could not read · open the page"));return;}
 char*p=payload+1;W state[12];p=jsonString(spaces(p),state,12);if(!p)return;
 statusWeb(s,equalW(state,L"ready")?tr(L"متصل بالشات",L"Connected to chat"):tr(L"بانتظار الشات · عرض الصفحة للتفاصيل",L"Waiting for chat · Show page for details"));
 while(*(p=spaces(p))==','){Line line={0};p=jsonString(spaces(p+1),line.name,90);if(!p||*(p=spaces(p))!=',')return;
 p=jsonString(spaces(p+1),line.body,520);if(!p||*(p=spaces(p))!=',')return;
 W kind[4];p=jsonString(spaces(p+1),kind,4);if(!p)return;line.kind=kind[0]>='1'&&kind[0]<='3'?kind[0]-'0':0;if(line.kind==1){line.body[0]=0;addW(line.body,tr(L"تابع القناة",L"followed"));}line.platform=s==slots?2:3;append(&line);}}
static I completed(Callback*c,int hr,H obj){
 Slot*s=c->s;
 if(c->kind==0){starting=0;if(hr>=0&&obj){env=obj;CALL(env,1);}for(int i=0;i<4;i++)if(slots[i].active){if(env)createView(&slots[i]);else failWeb(&slots[i],tr(L"تعذّر بدء WebView2",L"Could not start WebView2"));}return 0;}
 if(c->kind==1){s->creating=0;if(!s->active){if(obj)CALL(obj,24);return 0;}
 if(hr<0||!obj){failWeb(s,tr(L"تعذّر تشغيل نافذة الشات",L"Could not run the chat window"));return 0;}
 s->ctrl=obj;CALL(obj,1);Rect r;GetClientRect(s->host,&r);CALL(obj,6,&r);CALL(obj,4,1);
 if((int)CALL(obj,25,&s->view)<0||!s->view){failWeb(s,tr(L"تعذّر فتح المتصفح",L"Could not open the browser"));return 0;}navigateWeb(s);return 0;}
 s->polling=0;if(s->active&&s->version==c->version){if(hr>=0)readResult(s,obj);else statusWeb(s,tr(L"تعذرت قراءة الشات · افصل وأعد الاتصال",L"Could not read chat · reconnect"));}return 0;} /* Portable mode: when portable.txt is next to CornerChat.exe, the WebView2 data folder is kept next to it too. */ static int portableDir(W*out){extern D GetModuleFileNameW(H,W*,D);FindInfo data;int n=GetModuleFileNameW(0,out,1000);if(n<=0||n>=1000)return 0;while(n&&out[n-1]!=92)n--;if(!n)return 0;out[n-1]=0;W probe[1100]={0};addW(probe,out);addW(probe,L"\\portable.txt");H found=FindFirstFileW(probe,&data);if(found==(H)-1)return 0;FindClose(found);return 1;}
static void initWeb(Slot*s){
 if(env){createView(s);return;}if(starting)return;if(!lib)lib=loadRuntime();
 typedef int (*Start)(int,int,const W*,H,Callback*);
 Start start=lib?(Start)GetProcAddress(lib,"CreateWebViewEnvironmentWithOptionsInternal"):0;
 if(!start){failWeb(s,tr(L"يلزم Microsoft Edge WebView2 x64",L"Microsoft Edge WebView2 x64 is required"));return;}
 W userdata[1100];if(portableDir(userdata)){}else if(SHGetFolderPathW(0,28,0,0,userdata)<0){failWeb(s,tr(L"تعذّر فتح مجلد المتصفح",L"Could not open the browser folder"));return;}addW(userdata,L"\\CornerChat-WebView");
 environmentCallback=(Callback){vt,0,0,0};starting=1;if(start(1,0,userdata,0,&environmentCallback)<0){starting=0;failWeb(s,tr(L"تعذّر بدء WebView2",L"Could not start WebView2"));}}
static void toggleWeb(Slot*s){
 if(s->active){closeWeb(s);statusWeb(s,tr(L"غير متصل",L"Not connected"));return;}
 W name[70];int n=GetWindowTextW(s->field,name,70),off=name[0]=='@';n-=off;
 if(n<1||n>(s==slots?50:24))goto invalid;
 for(int k=0;k<n;k++){int c=name[k+off];if(c>='A'&&c<='Z')c+=32;
 if(!((c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_'||(s==slots?c=='-':c=='.')))goto invalid;
 s->channel[k]=c;}s->channel[n]=0;
 const W*origin=s==slots?L"https://kick.com":L"https://www.tiktok.com";
 s->path[0]=0;addW(s->path,s==slots?L"/popout/":L"/@");addW(s->path,s->channel);addW(s->path,s==slots?L"/chat":L"/live");
 s->url[0]=0;addW(s->url,origin);addW(s->url,s->path);
 s->script[0]=0;addW(s->script,L"{const expectedOrigin='");addW(s->script,origin);addW(s->script,L"',expectedPath='");addW(s->script,s->path);addW(s->script,L"';");addW(s->script,readerJS);addW(s->script,L"}");
 s->active=1;s->version++;SetWindowTextW(s->btn,tr(L"فصل",L"Disconnect"));statusWeb(s,tr(L"جارٍ الاتصال…",L"Connecting…"));initWeb(s);return;
 invalid:statusWeb(s,tr(L"اكتب اسم القناة فقط",L"Type the channel name only"));}
static void pollWeb(void){D now=GetTickCount();for(int i=0;i<2;i++){Slot*s=&slots[i];if(!s->active||s->polling||!s->view||now-s->last<700)continue;
 s->last=now;s->polling=1;s->read=(Callback){vt,s,2,s->version};if((int)CALL(s->view,29,s->script,&s->read)<0){s->polling=0;statusWeb(s,tr(L"تعذرت قراءة الشات",L"Could not read chat"));}}}
static I hostProc(H h,D m,U w,I l){if(m==16){for(int i=2;i<4;i++)if(slots[i].host==h){hideBrowser(i);return 0;}ShowWindow(h,0);return 0;}if(m==5){for(int i=0;i<4;i++)if(slots[i].host==h&&slots[i].ctrl){Rect r;GetClientRect(h,&r);CALL(slots[i].ctrl,6,&r);}}return DefWindowProcW(h,m,w,l);}
// Twitch tools: slot 2 = Stream Manager, slot 3 = the real Twitch chat. Same WebView profile, so one login covers both.
// Resource saver: a hidden tool window is closed for real and, when nothing else uses it, the browser engine too.
static void hideBrowser(int i){Slot*s=&slots[i];browserClosed(i);ShowWindow(s->host,0);s->shown=0;
 if(!saverMode)return;closeWeb(s);int busy=0;for(int k=0;k<4;k++)busy|=slots[k].active||slots[k].creating;
 if(!busy&&env&&!starting){CALL(env,2);env=0;}}
static void openBrowser(int i,const W*url){Slot*s=&slots[i];
 if(s->shown&&GetForegroundWindow()==s->host){hideBrowser(i);return;}
 s->url[0]=0;addW(s->url,url);s->shown=1;ShowWindow(s->host,9);SetForegroundWindow(s->host);
 if(!s->active){s->active=1;s->version++;initWeb(s);return;}
 if(s->view&&!equalW(s->opened,s->url))navigateWeb(s);}
