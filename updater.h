// Updates from GitHub Releases (github.com/lturki9x/CornerChat). At start and every 6 hours the program
// asks for the latest release; when its tag (v1.2...) is newer than this build, an update button shows in the
// side bar. Pressing it downloads the release's .exe next to the program, swaps the files and restarts.
#define CORNERCHAT_VERSION "1.7"
#define CORNERCHAT_VERSION_W L"1.7"
extern D GetModuleFileNameW(H,W*,D);
extern B MoveFileExW(const W*,const W*,D),DeleteFileW(const W*),CreateProcessW(const W*,W*,H,H,B,D,H,const W*,void*,void*);
enum {updateFound=0x8007,updateFailed=0x8008};
static H updateBtn;static volatile int updateBusy;static W updateUrl[600];static char updateTag[32];
// "1.10" > "1.9": compares dot-separated numbers; a leading v is skipped.
static int newerVersion(const char*a,const char*b){
 if(*a=='v'||*a=='V')a++;if(*b=='v'||*b=='V')b++;
 for(;;){int x=0,y=0;while(*a>='0'&&*a<='9')x=x*10+*a++-'0';while(*b>='0'&&*b<='9')y=y*10+*b++-'0';
  if(x!=y)return x>y;if(*a=='.')a++;if(*b=='.')b++;if(!(*a>='0'&&*a<='9')&&!(*b>='0'&&*b<='9'))return 0;}}
// Picks the tag and the .exe download link out of the latest-release JSON. Returns 1 when it is newer.
static int readRelease(char*json,char*tag,int tagCap,W*url,int urlCap){
 W t[32];if(!fieldText(json,"tag_name",t,32))return 0;int n=0;while(t[n]&&n<tagCap-1){tag[n]=(char)t[n];n++;}tag[n]=0;
 if(!newerVersion(tag,CORNERCHAT_VERSION))return 0;
 char*assets=field(json,"assets");if(!assets||*assets!='[')return 0;char*p=spaces(assets+1);
 while(*p=='{'){W name[120];if(fieldText(p,"name",name,120)){int k=0;while(name[k])k++;
   if(k>4&&name[k-4]=='.'&&lowerW(name[k-3])=='e'&&lowerW(name[k-2])=='x'&&lowerW(name[k-1])=='e'&&fieldText(p,"browser_download_url",url,urlCap))return 1;}
  p=spaces(skipValue(p));if(*p==',')p=spaces(p+1);else break;}
 return 0;}
enum {updateNone=0x8009,updateError=0x800a};
// One look at the latest release: posts updateFound, updateNone or updateError.
static void checkOnce(char*buf){
 H base=WinHttpOpen(L"CornerChat-updater",4,0,0,0),conn=base?WinHttpConnect(base,L"api.github.com",443,0):0;
 int got=conn?httpText(conn,L"/repos/lturki9x/CornerChat/releases/latest",buf,262144):0;
 if(conn)WinHttpCloseHandle(conn);if(base)WinHttpCloseHandle(base);
 if(updateBusy)return;
 if(got&&readRelease(buf,updateTag,32,updateUrl,600))PostMessageW(panel,updateFound,0,0);
 else{W t[32];PostMessageW(panel,got&&(fieldText(buf,"tag_name",t,32)||field(buf,"message"))?updateNone:updateError,0,0);}}
static D updateChecker(void*arg){
 (void)arg;char*buf=HeapAlloc(GetProcessHeap(),0,262144);if(!buf)return 0;
 for(;;){checkOnce(buf);for(int i=0;i<6*3600;i++)Sleep(1000);}
 return 0;}
static volatile int manualCheck;
static D manualChecker(void*arg){(void)arg;char*buf=HeapAlloc(GetProcessHeap(),0,262144);if(buf){checkOnce(buf);HeapFree(GetProcessHeap(),0,buf);}manualCheck=0;return 0;}
static void selfPath(W*out,const W*file){int n=GetModuleFileNameW(0,out,1000);if(!file)return;while(n&&out[n-1]!=92)n--;while(*file)out[n++]=*file++;out[n]=0;}
static D updateDownloader(void*arg){
 (void)arg;W host[200],*path=0;int ok=0;
 // https://host/path...
 {const W*u=updateUrl;if(u[0]=='h'&&u[4]=='s')u+=8;int n=0;while(*u&&*u!='/'&&n<199)host[n++]=*u++;host[n]=0;path=(W*)u;}
 W self[1100],fresh[1100],old[1100];selfPath(self,0);selfPath(fresh,L"CornerChat.new.exe");selfPath(old,L"CornerChat.old.exe");
 H base=WinHttpOpen(L"CornerChat-updater",4,0,0,0),conn=base&&*path?WinHttpConnect(base,host,443,0):0;
 H req=conn?WinHttpOpenRequest(conn,L"GET",path,0,0,0,0x00800000):0;
 if(req&&WinHttpSendRequest(req,0,0,0,0,0,0)&&WinHttpReceiveResponse(req,0)){
  H file=CreateFileW(fresh,0x40000000,0,0,2,0x80,0);
  if(file&&file!=(H)-1){char chunk[16384];D total=0;int first=1,good=1;
   for(;;){D avail=0,read=0;if(!WinHttpQueryDataAvailable(req,&avail)||!avail)break;if(avail>sizeof chunk)avail=sizeof chunk;
    if(!WinHttpReadData(req,chunk,avail,&read)||!read)break;if(first){good=read>=2&&chunk[0]=='M'&&chunk[1]=='Z';first=0;}
    D w=0;if(!good||!WriteFile(file,chunk,read,&w,0)){good=0;break;}total+=read;}
   CloseHandle(file);ok=good&&total>100000;}}
 if(req)WinHttpCloseHandle(req);if(conn)WinHttpCloseHandle(conn);if(base)WinHttpCloseHandle(base);
 // A running program can be renamed but not overwritten: move it aside, put the new one in its place, start it.
 if(ok&&MoveFileExW(self,old,1)){
  if(MoveFileExW(fresh,self,1)){char si[104]={0};*(D*)si=104;char pi[24];
   if(CreateProcessW(self,0,0,0,0,0,0,0,si,pi)){CloseHandle(*(H*)pi);CloseHandle(*(H*)(pi+8));ExitProcess(0);}}
  else MoveFileExW(old,self,1);}
 DeleteFileW(fresh);updateBusy=0;PostMessageW(panel,updateFailed,0,0);return 0;}
static int updateReady,updateQuiet=1;
static void showUpdate(void){if(!updateBtn)return;updateReady=1;W t[80]={0};addW(t,tr(L"تحديث جديد ",L"New update "));int n=0;while(t[n])n++;for(int i=0;updateTag[i]&&n<70;i++)t[n++]=updateTag[i];t[n]=0;SetWindowTextW(updateBtn,t);InvalidateRect(updateBtn,0,0);}
// The side-bar button: "تحقق من التحديثات" until a newer version is found, then "تحديث جديد vX" which installs it.
static void updateResult(int found,int failed){
 if(found){showUpdate();return;}if(updateReady||updateQuiet){updateQuiet=0;return;}
 {W t[60]={0};addW(t,failed?tr(L"تعذّر التحقق · جرّب بعدين",L"Could not check · try later"):tr(L"عندك آخر نسخة ",L"Up to date "));if(!failed)addW(t,CORNERCHAT_VERSION_W);SetWindowTextW(updateBtn,t);}}
static void runUpdate(void){
 if(updateBusy)return;
 if(!updateReady){if(manualCheck)return;manualCheck=1;updateQuiet=0;SetWindowTextW(updateBtn,tr(L"جارٍ التحقق…",L"Checking…"));H t=CreateThread(0,0,manualChecker,0,0,0);if(t)CloseHandle(t);else manualCheck=0;return;}
 updateBusy=1;SetWindowTextW(updateBtn,tr(L"جارٍ التحديث…",L"Updating…"));H t=CreateThread(0,0,updateDownloader,0,0,0);if(t)CloseHandle(t);else updateBusy=0;}
static void startUpdateCheck(void){W old[1100];selfPath(old,L"CornerChat.old.exe");DeleteFileW(old);H t=CreateThread(0,0,updateChecker,0,0,0);if(t)CloseHandle(t);}
