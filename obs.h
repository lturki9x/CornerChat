// OBS: start/stop streaming and recording, mute the mic and switch scenes through OBS WebSocket 5
// (built into OBS 28 and newer, ws://127.0.0.1:4455). OBS stays in charge; CornerChat only sends it requests.
// The connection thread only moves text; every packet is copied to the settings window and read there.
enum {obsReport=0x800b, obsPacket=0x800c};
static int obsOn,obsGen,obsReady,obsLive,obsRec,obsMuted=-1,obsSceneCount,obsSceneNow=-1,obsPort=4455;
static volatile int obsAuthFail;
static D obsLiveSince,obsArmed,obsLastHealth,obsWarnAt,obsLastWarnCard,obsSkipped,obsTotal;
static H obsSocket,obsField,obsBtn,obsStatus,obsStreamBtn,obsRecBtn,obsMicBtn,obsSceneLabel;static void*obsLock;
static W obsScene[128],obsMic[128],obsScenes[24][64];
typedef struct {int gen;char password[400];} ObsJob;

// ---- SHA-256 and base64, for the OBS password handshake ----
typedef struct {unsigned h[8];unsigned char buf[64];unsigned long long bytes;int used;} Sha;
static unsigned rotr(unsigned x,int n){return (x>>n)|(x<<(32-n));}
static void shaBlock(Sha*c,const unsigned char*p){
 static const unsigned k[64]={0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
 0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
 0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
 0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
 unsigned w[64];for(int i=0;i<16;i++)w[i]=(unsigned)p[i*4]<<24|(unsigned)p[i*4+1]<<16|(unsigned)p[i*4+2]<<8|p[i*4+3];
 for(int i=16;i<64;i++){unsigned s0=rotr(w[i-15],7)^rotr(w[i-15],18)^(w[i-15]>>3),s1=rotr(w[i-2],17)^rotr(w[i-2],19)^(w[i-2]>>10);w[i]=w[i-16]+s0+w[i-7]+s1;}
 unsigned a=c->h[0],b=c->h[1],cc=c->h[2],d=c->h[3],e=c->h[4],f=c->h[5],g=c->h[6],h=c->h[7];
 for(int i=0;i<64;i++){unsigned t1=h+(rotr(e,6)^rotr(e,11)^rotr(e,25))+((e&f)^(~e&g))+k[i]+w[i],t2=(rotr(a,2)^rotr(a,13)^rotr(a,22))+((a&b)^(a&cc)^(b&cc));
  h=g;g=f;f=e;e=d+t1;d=cc;cc=b;b=a;a=t1+t2;}
 c->h[0]+=a;c->h[1]+=b;c->h[2]+=cc;c->h[3]+=d;c->h[4]+=e;c->h[5]+=f;c->h[6]+=g;c->h[7]+=h;}
static void shaStart(Sha*c){static const unsigned iv[8]={0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};for(int i=0;i<8;i++)c->h[i]=iv[i];c->bytes=0;c->used=0;}
static void shaAdd(Sha*c,const char*s,int n){for(int i=0;i<n;i++){c->buf[c->used++]=(unsigned char)s[i];c->bytes++;if(c->used==64){shaBlock(c,c->buf);c->used=0;}}}
static void shaEnd(Sha*c,unsigned char out[32]){unsigned long long bits=c->bytes*8;char one=(char)0x80,zero=0;shaAdd(c,&one,1);while(c->used!=56)shaAdd(c,&zero,1);
 for(int i=7;i>=0;i--){char b=(char)(bits>>(i*8));shaAdd(c,&b,1);}for(int i=0;i<8;i++){out[i*4]=c->h[i]>>24;out[i*4+1]=c->h[i]>>16;out[i*4+2]=c->h[i]>>8;out[i*4+3]=c->h[i];}}
static void base64(const unsigned char*in,int n,char*out){const char*t="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";int o=0;
 for(int i=0;i<n;i+=3){unsigned v=in[i]<<16|(i+1<n?in[i+1]<<8:0)|(i+2<n?in[i+2]:0);out[o++]=t[v>>18&63];out[o++]=t[v>>12&63];out[o++]=i+1<n?t[v>>6&63]:'=';out[o++]=i+2<n?t[v&63]:'=';}out[o]=0;}
// OBS: secret = base64(sha256(password + salt)); auth = base64(sha256(secret + challenge)).
static void obsAuth(const char*password,const char*salt,const char*challenge,char*out){
 Sha c;unsigned char d[32];char secret[48];
 shaStart(&c);shaAdd(&c,password,len(password));shaAdd(&c,salt,len(salt));shaEnd(&c,d);base64(d,32,secret);
 shaStart(&c);shaAdd(&c,secret,len(secret));shaAdd(&c,challenge,len(challenge));shaEnd(&c,d);base64(d,32,out);}

// Appends `s` as a JSON string body (no quotes): UTF-16 to UTF-8, with quotes, backslashes and control characters escaped.
static void jsonPut(char*d,const W*s,int cap){int n=len(d);
 for(;*s&&n<cap-8;s++){unsigned c=*s;
  if(c>=0xd800&&c<0xdc00&&s[1]>=0xdc00&&s[1]<0xe000){c=0x10000+((c-0xd800)<<10)+(s[1]-0xdc00);s++;}
  if(c=='"'||c=='\\'){d[n++]='\\';d[n++]=(char)c;}
  else if(c<32)d[n++]=' ';
  else if(c<128)d[n++]=(char)c;
  else if(c<0x800){d[n++]=(char)(0xc0|c>>6);d[n++]=(char)(0x80|(c&63));}
  else if(c<0x10000){d[n++]=(char)(0xe0|c>>12);d[n++]=(char)(0x80|(c>>6&63));d[n++]=(char)(0x80|(c&63));}
  else{d[n++]=(char)(0xf0|c>>18);d[n++]=(char)(0x80|(c>>12&63));d[n++]=(char)(0x80|(c>>6&63));d[n++]=(char)(0x80|(c&63));}}
 d[n]=0;}
static int obsCurrent(int gen){AcquireSRWLockExclusive(&obsLock);int r=gen==obsGen;ReleaseSRWLockExclusive(&obsLock);return r;}
static int obsSendRaw(H ws,const char*m){return WinHttpWebSocketSend(ws,2,(void*)m,len(m))==0;}
// A request from the settings window. `data` is the requestData object, or 0.
static void obsRequest(const char*type,const char*data){
 char m[1200];m[0]=0;catS(m,"{\"op\":6,\"d\":{\"requestType\":\"",1200);catS(m,type,1200);catS(m,"\",\"requestId\":\"",1200);catS(m,type,1200);catS(m,"\"",1200);
 if(data){catS(m,",\"requestData\":",1200);catS(m,data,1200);}catS(m,"}}",1200);
 AcquireSRWLockExclusive(&obsLock);if(obsSocket&&obsReady)obsSendRaw(obsSocket,m);ReleaseSRWLockExclusive(&obsLock);}
static void obsNamed(const char*type,const char*key,const W*name){char d[700]="{\"";catS(d,key,700);catS(d,"\":\"",700);jsonPut(d,name,690);catS(d,"\"}",700);obsRequest(type,d);}

static void obsSession(ObsJob*j){
 H base=0,conn=0,req=0,ws=0;char*buf=0;int identified=0;
 base=WinHttpOpen(L"CornerChat/1",1,0,0,0);if(!base)goto done;// OBS is on this PC: never through a proxy
 WinHttpSetTimeouts(base,3000,3000,8000,8000);
 conn=WinHttpConnect(base,L"127.0.0.1",(unsigned short)obsPort,0);if(!conn)goto done;
 req=WinHttpOpenRequest(conn,L"GET",L"/",0,0,0,0);
 if(!req||!WinHttpSetOption(req,114,0,0)||!WinHttpSendRequest(req,L"Sec-WebSocket-Protocol: obswebsocket.json",(D)-1,0,0,0,0)||!WinHttpReceiveResponse(req,0))goto done;
 ws=WinHttpWebSocketCompleteUpgrade(req,0);if(!ws)goto done;
 AcquireSRWLockExclusive(&obsLock);if(obsGen!=j->gen){ReleaseSRWLockExclusive(&obsLock);WinHttpCloseHandle(ws);ws=0;goto done;}
 {D forever=0;WinHttpSetOption(ws,6,&forever,4);}obsSocket=ws;ReleaseSRWLockExclusive(&obsLock);
 buf=HeapAlloc(GetProcessHeap(),0,262144);if(!buf)goto done;
 D used=0;
 while(obsCurrent(j->gen)){D got=0;int kind=0;D err=WinHttpWebSocketReceive(ws,buf+used,262143-used,&got,&kind);if(err||kind==4)break;
  used+=got;if(kind==3){if(used>=262143)used=0;continue;}if(kind!=2){used=0;continue;}buf[used]=0;used=0;
  char*d=field(buf,"d");W op[4];if(!fieldText(buf,"op",op,4)||!d)continue;
  if(op[0]=='0'){// Hello: answer with Identify, adding the password proof when OBS asks for one
   char m[600]="{\"op\":1,\"d\":{\"rpcVersion\":1,\"eventSubscriptions\":77";char*a=field(d,"authentication");
   if(a&&*a=='{'){W salt[80],challenge[80];char s8[80],c8[80],proof[48];fieldText(a,"salt",salt,80);fieldText(a,"challenge",challenge,80);
    int i=0;for(;salt[i]&&i<79;i++)s8[i]=(char)salt[i];s8[i]=0;for(i=0;challenge[i]&&i<79;i++)c8[i]=(char)challenge[i];c8[i]=0;
    if(!j->password[0]){obsAuthFail=1;break;}
    obsAuth(j->password,s8,c8,proof);catS(m,",\"authentication\":\"",600);catS(m,proof,600);catS(m,"\"",600);}
   catS(m,"}}",600);if(!obsSendRaw(ws,m))break;continue;}
  if(op[0]=='2'){identified=1;AcquireSRWLockExclusive(&obsLock);obsReady=1;ReleaseSRWLockExclusive(&obsLock);PostMessageW(panel,obsReport,j->gen,1);continue;}
  if(op[0]=='5'||op[0]=='7'){int n=len(d);char*copy=HeapAlloc(GetProcessHeap(),0,n+1);if(copy){for(int i=0;i<=n;i++)copy[i]=d[i];if(!PostMessageW(panel,obsPacket,j->gen,(I)copy))HeapFree(GetProcessHeap(),0,copy);}}}
 // OBS closes the socket right after a wrong password, before it says "identified".
 if(ws&&!identified&&obsCurrent(j->gen))obsAuthFail=1;
 done:
 if(buf)HeapFree(GetProcessHeap(),0,buf);
 AcquireSRWLockExclusive(&obsLock);obsReady=0;if(ws&&obsSocket==ws){obsSocket=0;WinHttpCloseHandle(ws);}ReleaseSRWLockExclusive(&obsLock);
 if(req)WinHttpCloseHandle(req);if(conn)WinHttpCloseHandle(conn);if(base)WinHttpCloseHandle(base);}
static D obsWorker(void*arg){ObsJob*j=arg;obsAuthFail=0;
 while(obsCurrent(j->gen)){PostMessageW(panel,obsReport,j->gen,0);obsSession(j);if(!obsCurrent(j->gen))break;
  if(obsAuthFail){PostMessageW(panel,obsReport,j->gen,3);break;}
  PostMessageW(panel,obsReport,j->gen,2);for(int i=0;i<12&&obsCurrent(j->gen);i++)Sleep(250);}
 HeapFree(GetProcessHeap(),0,j);return 0;}

// ---- settings window side ----
static void obsCard(const W*text,int warn){Line l={0};addW(l.name,L"OBS");addW(l.body,text);l.kind=warn?9:8;l.born=GetTickCount();append(&l);InvalidateRect(overlay,0,0);}
static void obsButtons(void){
 if(obsStreamBtn)SetWindowTextW(obsStreamBtn,obsArmed?tr(L"اضغط مرة ثانية للإيقاف",L"Press again to stop"):obsLive?tr(L"إيقاف البث",L"Stop stream"):tr(L"بدء البث",L"Start stream"));
 if(obsRecBtn)SetWindowTextW(obsRecBtn,obsRec?tr(L"إيقاف التسجيل",L"Stop recording"):tr(L"بدء التسجيل",L"Start recording"));
 if(obsMicBtn)SetWindowTextW(obsMicBtn,obsMuted==1?tr(L"إلغاء كتم المايك",L"Unmute mic"):tr(L"كتم المايك",L"Mute mic"));
 if(obsSceneLabel)SetWindowTextW(obsSceneLabel,obsScene[0]?obsScene:tr(L"لا يوجد مشهد",L"No scene"));
 if(obsStreamBtn){InvalidateRect(obsStreamBtn,0,0);InvalidateRect(obsRecBtn,0,0);InvalidateRect(obsMicBtn,0,0);}
 InvalidateRect(overlay,0,0);}
static int obsUsable(void){if(obsReady)return 1;obsCard(obsOn?tr(L"OBS مو متصل · افتح OBS",L"OBS is not connected · open OBS"):tr(L"اربط OBS من صفحة OBS أول",L"Connect OBS on the OBS page first"),1);return 0;}
static void obsStream(void){if(!obsUsable())return;
 if(!obsLive){obsRequest("StartStream",0);obsCard(tr(L"جارٍ بدء البث…",L"Starting the stream…"),0);return;}
 if(!obsArmed){obsArmed=GetTickCount()|1;obsButtons();obsCard(tr(L"اضغط مرة ثانية خلال 4 ثواني لإيقاف البث",L"Press again within 4 seconds to stop the stream"),1);return;}
 obsArmed=0;obsRequest("StopStream",0);obsButtons();}
static void obsRecord(void){if(obsUsable())obsRequest("ToggleRecord",0);}
static void obsMicToggle(void){if(!obsUsable())return;if(!obsMic[0]){obsCard(tr(L"ما فيه مايك في OBS (Mic/Aux)",L"No mic found in OBS (Mic/Aux)"),1);return;}obsNamed("ToggleInputMute","inputName",obsMic);}
static void obsStep(int dir){if(!obsUsable())return;if(obsSceneCount<2){obsCard(tr(L"ما فيه مشاهد ثانية في OBS",L"No other scenes in OBS"),1);return;}
 int i=obsSceneNow<0?0:(obsSceneNow+dir+obsSceneCount)%obsSceneCount;obsNamed("SetCurrentProgramScene","sceneName",obsScenes[i]);}
static int isTrue(char*obj,const char*key){W t[8];return fieldText(obj,key,t,8)&&t[0]=='t';}
static void findScene(void){obsSceneNow=-1;for(int i=0;i<obsSceneCount;i++)if(equalW(obsScenes[i],obsScene))obsSceneNow=i;}
static void readScenes(char*list){// OBS lists scenes bottom-first; keep them top-first like the OBS window.
 obsSceneCount=0;char*p=list?spaces(list):0;if(!p||*p!='[')return;p=spaces(p+1);W tmp[24][64];int n=0;
 while(*p=='{'&&n<24){if(fieldText(p,"sceneName",tmp[n],64))n++;p=spaces(skipValue(p));if(*p==',')p=spaces(p+1);}
 for(int i=0;i<n;i++){tmp[n-1-i][63]=0;obsScenes[i][0]=0;addW(obsScenes[i],tmp[n-1-i]);}obsSceneCount=n;findScene();}
static void obsHealth(char*r){
 obsLive=isTrue(r,"outputActive");W v[24];
 if(fieldText(r,"outputDuration",v,24)){D ms=0;for(int i=0;v[i]>='0'&&v[i]<='9';i++)ms=ms*10+v[i]-'0';obsLiveSince=GetTickCount()-ms;}
 D skipped=0,total=0;if(fieldText(r,"outputSkippedFrames",v,24))for(int i=0;v[i]>='0'&&v[i]<='9';i++)skipped=skipped*10+v[i]-'0';
 if(fieldText(r,"outputTotalFrames",v,24))for(int i=0;v[i]>='0'&&v[i]<='9';i++)total=total*10+v[i]-'0';
 int congested=0;if(fieldText(r,"outputCongestion",v,24)&&v[0]=='0'&&v[1]=='.'&&v[2]>='3')congested=1;else if(v[0]=='1')congested=1;
 int dropping=total>obsTotal&&skipped>obsSkipped&&(skipped-obsSkipped)*100>(total-obsTotal)*2;obsSkipped=skipped;obsTotal=total;
 int warn=obsLive&&(isTrue(r,"outputReconnecting")||congested||dropping);
 if(warn){obsWarnAt=GetTickCount();if(!obsLastWarnCard||GetTickCount()-obsLastWarnCard>30000){obsLastWarnCard=GetTickCount()|1;
  obsCard(isTrue(r,"outputReconnecting")?tr(L"البث انقطع · OBS يحاول يرجعه",L"Stream disconnected · OBS is reconnecting"):tr(L"البث يقطّع · النت أو الجهاز ما يلحق",L"Stream is dropping frames · check your internet or PC"),1);}}
 obsButtons();}
static void obsRead(char*d){
 W type[48];
 if(fieldText(d,"requestType",type,48)){char*st=field(d,"requestStatus"),*r=field(d,"responseData");
  if(st&&!isTrue(st,"result")){W why[160];if(fieldText(st,"comment",why,160)){W t[220]={0};addW(t,tr(L"OBS رفض: ",L"OBS said no: "));addW(t,why);obsCard(t,1);}return;}
  if(!r||*r!='{')return;
  if(equalW(type,L"GetStreamStatus"))obsHealth(r);
  else if(equalW(type,L"GetRecordStatus")){obsRec=isTrue(r,"outputActive");obsButtons();}
  else if(equalW(type,L"GetSceneList")){fieldText(r,"currentProgramSceneName",obsScene,128);readScenes(field(r,"scenes"));obsButtons();}
  else if(equalW(type,L"GetSpecialInputs")){if(fieldText(r,"mic1",obsMic,128))obsNamed("GetInputMute","inputName",obsMic);else{obsMic[0]=0;obsMuted=-1;obsButtons();}}
  else if(equalW(type,L"GetInputMute")){obsMuted=isTrue(r,"inputMuted");obsButtons();}
  return;}
 if(!fieldText(d,"eventType",type,48))return;char*e=field(d,"eventData");if(!e||*e!='{')e=0;
 if(equalW(type,L"StreamStateChanged")&&e){W s[48];fieldText(e,"outputState",s,48);int on=isTrue(e,"outputActive");
  if(equalW(s,L"OBS_WEBSOCKET_OUTPUT_RECONNECTING")){obsWarnAt=GetTickCount();obsCard(tr(L"البث انقطع · OBS يحاول يرجعه",L"Stream disconnected · OBS is reconnecting"),1);}
  else if(equalW(s,L"OBS_WEBSOCKET_OUTPUT_RECONNECTED"))obsCard(tr(L"البث رجع",L"Stream is back"),0);
  else if(equalW(s,L"OBS_WEBSOCKET_OUTPUT_STARTED")){obsLive=1;obsLiveSince=GetTickCount();obsSkipped=obsTotal=0;obsCard(tr(L"البث بدأ · أنت لايف الحين",L"You are live"),0);}
  else if(equalW(s,L"OBS_WEBSOCKET_OUTPUT_STOPPED")){obsLive=0;obsArmed=0;obsCard(tr(L"البث توقف",L"Stream stopped"),0);}
  else obsLive=on;obsButtons();}
 else if(equalW(type,L"RecordStateChanged")&&e){W s[48];fieldText(e,"outputState",s,48);
  if(equalW(s,L"OBS_WEBSOCKET_OUTPUT_STARTED")){obsRec=1;obsCard(tr(L"التسجيل بدأ",L"Recording started"),0);}
  else if(equalW(s,L"OBS_WEBSOCKET_OUTPUT_STOPPED")){obsRec=0;obsCard(tr(L"التسجيل توقف وانحفظ",L"Recording stopped and saved"),0);}
  obsButtons();}
 else if(equalW(type,L"CurrentProgramSceneChanged")&&e){fieldText(e,"sceneName",obsScene,128);findScene();W t[180]={0};addW(t,tr(L"المشهد: ",L"Scene: "));addW(t,obsScene);obsCard(t,0);obsButtons();}
 else if(equalW(type,L"SceneListChanged")&&e){readScenes(field(e,"scenes"));obsButtons();}
 else if(equalW(type,L"InputMuteStateChanged")&&e){W name[128];if(fieldText(e,"inputName",name,128)&&obsMic[0]&&equalW(name,obsMic)){obsMuted=isTrue(e,"inputMuted");obsCard(obsMuted?tr(L"المايك مكتوم",L"Mic muted"):tr(L"المايك شغال",L"Mic is on"),obsMuted);obsButtons();}}
 else if(equalW(type,L"InputNameChanged")&&e){W old[128];if(fieldText(e,"oldInputName",old,128)&&equalW(old,obsMic))fieldText(e,"inputName",obsMic,128);}
 else if(equalW(type,L"ExitStarted"))obsCard(tr(L"OBS انقفل",L"OBS was closed"),1);}
static void obsShowState(int gen,int state){if(gen!=obsGen||!obsOn)return;
 if(state==1){obsRequest("GetStreamStatus",0);obsRequest("GetRecordStatus",0);obsRequest("GetSceneList",0);obsRequest("GetSpecialInputs",0);}
 if(state!=1){obsLive=obsRec=0;obsMuted=-1;obsScene[0]=0;obsSceneCount=0;obsArmed=0;obsButtons();}
 SetWindowTextW(obsStatus,state==1?tr(L"متصل بـ OBS",L"Connected to OBS"):state==2?tr(L"بانتظار OBS…",L"Waiting for OBS…"):state==3?tr(L"باسورد OBS غلط",L"Wrong OBS password"):tr(L"جارٍ الاتصال…",L"Connecting…"));
 if(state==3){obsOn=0;iniPut(L"obs",0);SetWindowTextW(obsBtn,tr(L"اتصال",L"Connect"));}}
static void obsToggle(void){
 if(obsOn){AcquireSRWLockExclusive(&obsLock);obsGen++;H old=obsSocket;obsSocket=0;obsReady=0;ReleaseSRWLockExclusive(&obsLock);if(old)WinHttpCloseHandle(old);
  obsOn=0;iniPut(L"obs",0);obsShowState(obsGen,0);SetWindowTextW(obsBtn,tr(L"اتصال",L"Connect"));SetWindowTextW(obsStatus,tr(L"غير متصل",L"Not connected"));return;}
 ObsJob*j=HeapAlloc(GetProcessHeap(),8,sizeof(ObsJob));if(!j)return;
 W raw[200];int n=GetWindowTextW(obsField,raw,200);W clean[200];int k=0;for(int i=0;i<n;i++)if(raw[i]>32)clean[k++]=raw[i];clean[k]=0;
 if(!WideCharToMultiByte(65001,0,clean,-1,j->password,399,0,0))j->password[0]=0;
 AcquireSRWLockExclusive(&obsLock);j->gen=++obsGen;ReleaseSRWLockExclusive(&obsLock);
 obsPort=iniInt(L"obsPort",4455,1,65535);obsOn=1;iniPut(L"obs",1);SetWindowTextW(obsBtn,tr(L"فصل",L"Disconnect"));
 H t=CreateThread(0,0,obsWorker,j,0,0);if(t)CloseHandle(t);else{obsOn=0;HeapFree(GetProcessHeap(),0,j);SetWindowTextW(obsBtn,tr(L"اتصال",L"Connect"));SetWindowTextW(obsStatus,tr(L"تعذّر بدء الاتصال",L"Could not start the connection"));}}
// From the settings window timer: stream health every 2 s while live, and the stop confirmation runs out after 4 s.
static void obsTick(void){D now=GetTickCount();
 if(obsArmed&&now-obsArmed>4000){obsArmed=0;obsButtons();}
 if(obsReady&&obsLive&&now-obsLastHealth>=2000){obsLastHealth=now;obsRequest("GetStreamStatus",0);}}
// The OBS line at the top of the chat: live time, recording, muted mic and the scene.
static int obsText(W*out){out[0]=0;if(!obsReady)return 0;int n=0;
 #define PUT(s) do{const W*q_=(s);if(n){const W*dot=L"  ·  ";while(*dot)out[n++]=*dot++;}while(*q_&&n<150)out[n++]=*q_++;out[n]=0;}while(0)
 if(GetTickCount()-obsWarnAt<15000&&obsLive)PUT(tr(L"! البث يقطّع",L"! Stream problem"));
 if(obsLive){W t[40]={0};addW(t,tr(L"لايف ",L"LIVE "));D secs=(GetTickCount()-obsLiveSince)/1000;int h=(int)(secs/3600),m=(int)(secs/60%60),s=(int)(secs%60);
  int k=wlen(t);W num[8];int j=7;num[j]=0;do{num[--j]='0'+h%10;h/=10;}while(h);while(num[j])t[k++]=num[j++];
  t[k++]=':';t[k++]='0'+m/10;t[k++]='0'+m%10;t[k++]=':';t[k++]='0'+s/10;t[k++]='0'+s%10;t[k]=0;PUT(t);}
 else PUT(tr(L"مو لايف",L"Offline"));
 if(obsRec)PUT(tr(L"تسجيل",L"REC"));
 if(obsMuted==1)PUT(tr(L"المايك مكتوم",L"Mic muted"));
 if(obsScene[0])PUT(obsScene);
 #undef PUT
 return n;}
