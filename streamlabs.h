// Streamlabs: follows and donations through the Streamlabs Socket API (socket.io v2 over WebSocket).
// Subscriptions, bits and raids already come from the Twitch chat, so only follows and donations are taken here.
enum {streamUpdate=0x8004, streamReport=0x8005};
static int slGen,slActive,slService;static volatile int slError;static H slPick[2];
// slService: 0 Streamlabs, 1 StreamElements.
static H slSocket,slBtn,slStatus,slField;static void*slLock;static D slLastPing;
typedef struct {int gen,service;W token[2048];} SlJob;
// Event log next to the program (CornerChat-events.log): raw messages from Streamlabs/StreamElements,
// started fresh each connection, capped at 256 KB. Helps to see what a service actually sends.
extern H CreateFileW(const W*,D,D,H,D,D,H);extern B WriteFile(H,const void*,D,D*,H);
static H logFile;static D logBytes,logStart;static void*logLock;
static void logOpen(void){W path[1100];int n=0;while(ini[n]&&n<1000){path[n]=ini[n];n++;}while(n&&path[n-1]!=92)n--;const W*f=L"CornerChat-events.log";while(*f)path[n++]=*f++;path[n]=0;
 AcquireSRWLockExclusive(&logLock);if(logFile&&logFile!=(H)-1)CloseHandle(logFile);logFile=ini[0]?CreateFileW(path,0x40000000,1,0,2,0x80,0):0;logBytes=0;logStart=GetTickCount();ReleaseSRWLockExclusive(&logLock);}

static void logLine(const char*tag,const char*text){
 AcquireSRWLockExclusive(&logLock);
 if(logFile&&logFile!=(H)-1&&logBytes<262144){D w;int a=len(tag),b=len(text);if(b>4000)b=4000;
  char stamp[16];D t=(GetTickCount()-logStart)/1000;int i=15;stamp[i]=0;stamp[--i]=' ';stamp[--i]=']';do{stamp[--i]='0'+t%10;t/=10;}while(t&&i>1);stamp[--i]='[';
  WriteFile(logFile,stamp+i,len(stamp+i),&w,0);WriteFile(logFile,tag,a,&w,0);WriteFile(logFile,text,b,&w,0);WriteFile(logFile,"\r\n",2,&w,0);logBytes+=a+b+2;}
 ReleaseSRWLockExclusive(&logLock);}
static char *skipValue(char*p){p=spaces(p);
 if(*p=='"'){p++;while(*p&&*p!='"'){if(*p=='\\'&&p[1])p++;p++;}return *p?p+1:p;}
 if(*p=='{'||*p=='['){int depth=0;do{if(*p=='"'){p=skipValue(p);continue;}if(*p=='{'||*p=='[')depth++;else if(*p=='}'||*p==']')depth--;p++;}while(*p&&depth>0);return p;}
 while(*p&&*p!=','&&*p!='}'&&*p!=']')p++;return p;}
// Value of `key` in the object that starts at `obj`, or 0.
static char *field(char*obj,const char*key){
 char*p=spaces(obj);if(*p!='{')return 0;p++;
 for(;;){p=spaces(p);if(*p!='"')return 0;char*k=p+1,*v=skipValue(p);int match=(int)(v-k-1)==len(key)&&starts(k,key);
  p=spaces(v);if(*p!=':')return 0;p=spaces(p+1);if(match)return p;
  p=spaces(skipValue(p));if(*p==',')p++;else return 0;}}
static int fieldText(char*obj,const char*key,W*out,int cap){out[0]=0;char*v=field(obj,key);if(!v)return 0;
 if(*v=='"')return jsonString(v,out,cap)&&out[0];
 int n=0;while(*v&&*v!=','&&*v!='}'&&*v!=']'&&n<cap-1){if(*v!=' ')out[n++]=*v;v++;}out[n]=0;return n>0&&!(n==4&&out[0]=='n');}
static int fieldIs(char*obj,const char*key,const W*want){W t[40];return fieldText(obj,key,t,40)&&equalW(t,want);}
static char seenEvents[16][48];static int seenNext;
static void logNumber(const char*tag,D n){char t[16];int i=15;t[i]=0;do{t[--i]='0'+n%10;n/=10;}while(n&&i);logLine(tag,t+i);}
static int seenKey(char*obj,const char*idKey){W id[48];if(!fieldText(obj,idKey,id,48))return 0;char key[48];int n=0;while(id[n]&&n<47){key[n]=(char)id[n];n++;}key[n]=0;
 for(int i=0;i<16;i++){int k=0;while(k<=n&&seenEvents[i][k]==key[k])k++;if(k>n)return 1;}
 for(int i=0;i<=n;i++)seenEvents[seenNext][i]=key[i];seenNext=(seenNext+1)%16;return 0;}
static void slLine(char*item,int kind){
 Line*l=HeapAlloc(GetProcessHeap(),8,sizeof(Line));if(!l)return;
 if(!fieldText(item,"name",l->name,90)&&!fieldText(item,"displayName",l->name,90)&&!fieldText(item,"username",l->name,90)&&!fieldText(item,"from",l->name,90)){HeapFree(GetProcessHeap(),0,l);return;}
 l->kind=kind;l->platform=1;l->amount=1;
 if(kind==1)addW(l->body,tr(L"تابع القناة",L"followed"));
 else if(kind==2)addW(l->body,tr(L"اشترك",L"subscribed"));
 if(kind==6){W amount[40],message[400];addW(l->body,tr(L"تبرع بـ ",L"donated "));
  if(fieldText(item,"formatted_amount",amount,40)||fieldText(item,"displayString",amount,40))addW(l->body,amount);
  else{if(fieldText(item,"amount",amount,40))addW(l->body,amount);W cur[12];if(fieldText(item,"currency",cur,12)){addW(l->body,L" ");addW(l->body,cur);}}
  if(fieldText(item,"message",message,400)){addW(l->body,L" — ");addW(l->body,message);}}
 if(!PostMessageW(panel,streamUpdate,0,(I)l))HeapFree(GetProcessHeap(),0,l);}
// Handles one socket.io text packet. Returns 0 when the connection should be dropped.
static int slPacket(char*s,int gen){
 if(starts(s,"40")){PostMessageW(panel,streamReport,gen,1);return 1;}
 if(starts(s,"44")){slError=1;return 0;}
 if(starts(s,"41")||*s=='1')return 0;
 if(!starts(s,"42"))return 1;
 char*p=spaces(s+2);if(*p!='[')return 1;p=spaces(p+1);
 if(!starts(p,"\"event\""))return 1;p=spaces(skipValue(p));if(*p!=',')return 1;char*obj=spaces(p+1);
 W type[24];if(!fieldText(obj,"type",type,24)||seenKey(obj,"event_id"))return 1;
 // Follows and donations from every linked platform (Twitch, YouTube, Kick, TikTok...). Subscriptions only from
 // platforms other than Twitch, because Twitch subscriptions already come from the Twitch chat.
 int twitch=fieldIs(obj,"for",L"twitch_account");
 int kind=equalW(type,L"donation")||equalW(type,L"superchat")?6:equalW(type,L"follow")?1:
  !twitch&&(equalW(type,L"subscription")||equalW(type,L"resub")||equalW(type,L"membershipGift"))?2:0;if(!kind)return 1;
 char*m=field(obj,"message");if(!m)return 1;
 if(*m=='{')slLine(m,kind);
 else if(*m=='['){char*q=spaces(m+1);while(*q=='{'){slLine(q,kind);q=spaces(skipValue(q));if(*q==',')q=spaces(q+1);else break;}}
 return 1;}
static int slCurrent(int gen){AcquireSRWLockExclusive(&slLock);int ok=slGen==gen;ReleaseSRWLockExclusive(&slLock);return ok;}
static void slSession(SlJob*j){
 H base=0,conn=0,req=0,ws=0;char*buf=0;
 base=WinHttpOpen(L"CornerChat/1",4,0,0,0);if(!base)goto done;
 WinHttpSetTimeouts(base,10000,10000,15000,15000);
 conn=WinHttpConnect(base,L"sockets.streamlabs.com",443,0);if(!conn)goto done;
 W path[2200]={0};addW(path,L"/socket.io/?token=");addW(path,j->token);addW(path,L"&EIO=3&transport=websocket");
 req=WinHttpOpenRequest(conn,L"GET",path,0,0,0,0x00800000);
 if(!req||!WinHttpSetOption(req,114,0,0)||!WinHttpSendRequest(req,0,0,0,0,0,0)||!WinHttpReceiveResponse(req,0))goto done;
 ws=WinHttpWebSocketCompleteUpgrade(req,0);if(!ws){logLine("streamlabs: ","could not open the connection");goto done;}
 AcquireSRWLockExclusive(&slLock);if(slGen!=j->gen){ReleaseSRWLockExclusive(&slLock);WinHttpCloseHandle(ws);ws=0;goto done;}
 {D forever=0;WinHttpSetOption(ws,6,&forever,4);}slSocket=ws;slLastPing=GetTickCount();ReleaseSRWLockExclusive(&slLock);
 buf=HeapAlloc(GetProcessHeap(),0,65536);if(!buf)goto done;D used=0;
 while(slCurrent(j->gen)){D got=0;int kind=0;D err=WinHttpWebSocketReceive(ws,buf+used,65535-used,&got,&kind);
  if(err||kind==4){if(!slCurrent(j->gen))logLine("streamlabs: ","stopped by the program");else if(kind==4)logLine("streamlabs: ","closed by the server");else logNumber("streamlabs receive error: ",err);break;}
  used+=got;buf[used]=0;if(kind==2){logLine("streamlabs: ",buf);if(!slPacket(buf,j->gen))break;used=0;}else if(kind!=3)used=0;if(used>=65535)used=0;}
 done:
 if(buf)HeapFree(GetProcessHeap(),0,buf);
 AcquireSRWLockExclusive(&slLock);if(ws&&slSocket==ws){slSocket=0;WinHttpCloseHandle(ws);}ReleaseSRWLockExclusive(&slLock);
 if(req)WinHttpCloseHandle(req);if(conn)WinHttpCloseHandle(conn);if(base)WinHttpCloseHandle(base);}
static void catS(char*d,const char*s,int cap){int n=len(d);while(*s&&n<cap-1)d[n++]=*s++;d[n]=0;}
// StreamElements (Astro WebSocket): subscribe to channel.activities with the JWT token from the dashboard.
static int b64(int c){return c>='A'&&c<='Z'?c-'A':c>='a'&&c<='z'?c-'a'+26:c>='0'&&c<='9'?c-'0'+52:c=='-'||c=='+'?62:c=='_'||c=='/'?63:-1;}
// The channel id sits in the JWT's middle part ("channel":"..."); used as the subscription room.
static int jwtChannel(const W*token,char*out,int cap){
 const W*p=token;while(*p&&*p!='.')p++;if(!*p)return 0;p++;
 char json[1200];int n=0,bits=0,acc=0;while(*p&&*p!='.'&&n<1199){int v=b64(*p++);if(v<0)return 0;acc=(acc<<6)|v;bits+=6;if(bits>=8){bits-=8;json[n++]=(char)((acc>>bits)&255);}}
 json[n]=0;W ch[64];if(!fieldText(json,"channel",ch,64))return 0;int k=0;while(ch[k]&&k<cap-1){out[k]=(char)ch[k];k++;}out[k]=0;return k>0;}
static int sePacket(char*s,int gen){
 char*obj=spaces(s);W type[24];if(!fieldText(obj,"type",type,24))return 1;
 if(equalW(type,L"response")){if(field(obj,"error")){slError=1;return 0;}PostMessageW(panel,streamReport,gen,1);return 1;}
 if(equalW(type,L"reconnect"))return 0;
 if(!equalW(type,L"message")||!fieldIs(obj,"topic",L"channel.activities"))return 1;
 char*act=field(obj,"data");if(!act||*act!='{')return 1;
 W kind[24];if(!fieldText(act,"type",kind,24))return 1;int k=equalW(kind,L"tip")?6:equalW(kind,L"follow")?1:0;if(!k)return 1;
 if(field(act,"_id")?seenKey(act,"_id"):seenKey(act,"activityId"))return 1;
 char*inner=field(act,"data");if(inner&&*inner=='{')slLine(inner,k);
 return 1;}
static void seSession(SlJob*j){
 H base=0,conn=0,req=0,ws=0;char*buf=0;
 base=WinHttpOpen(L"CornerChat/1",4,0,0,0);if(!base)goto done;
 WinHttpSetTimeouts(base,10000,10000,15000,15000);
 conn=WinHttpConnect(base,L"astro.streamelements.com",443,0);if(!conn)goto done;
 req=WinHttpOpenRequest(conn,L"GET",L"/",0,0,0,0x00800000);
 if(!req||!WinHttpSetOption(req,114,0,0)||!WinHttpSendRequest(req,0,0,0,0,0,0)||!WinHttpReceiveResponse(req,0))goto done;
 ws=WinHttpWebSocketCompleteUpgrade(req,0);if(!ws){logLine("streamelements: ","could not open the connection");goto done;}
 AcquireSRWLockExclusive(&slLock);if(slGen!=j->gen){ReleaseSRWLockExclusive(&slLock);WinHttpCloseHandle(ws);ws=0;goto done;}
 {D forever=0;WinHttpSetOption(ws,6,&forever,4);}slSocket=ws;ReleaseSRWLockExclusive(&slLock);
 buf=HeapAlloc(GetProcessHeap(),0,65536);if(!buf)goto done;
 {int dots=0;for(int i=0;j->token[i];i++)if(j->token[i]=='.')dots++;char room[64];int hasRoom=dots==2&&jwtChannel(j->token,room,64);
  char*m=buf;m[0]=0;catS(m,"{\"type\":\"subscribe\",\"nonce\":\"cornerchat\",\"data\":{\"topic\":\"channel.activities\",",4000);
  if(hasRoom){catS(m,"\"room\":\"",4000);catS(m,room,4000);catS(m,"\",",4000);}
  logLine("streamelements room: ",hasRoom?room:"(none)");
  catS(m,"\"token\":\"",4000);int n=len(m);for(int i=0;j->token[i]&&n<3900;i++)m[n++]=(char)j->token[i];m[n]=0;
  catS(m,dots==2?"\",\"token_type\":\"jwt\"}}":"\",\"token_type\":\"apikey\"}}",4000);
  if(WinHttpWebSocketSend(ws,2,m,len(m)))goto done;}
 D used=0;
 while(slCurrent(j->gen)){D got=0;int kind=0;D err=WinHttpWebSocketReceive(ws,buf+used,65535-used,&got,&kind);if(err||kind==4){if(!slCurrent(j->gen))logLine("streamelements: ","stopped by the program");else if(kind==4)logLine("streamelements: ","closed by the server");else logNumber("streamelements receive error: ",err);break;}
  used+=got;buf[used]=0;if(kind==2){logLine("streamelements: ",buf);if(!sePacket(buf,j->gen))break;used=0;}else if(kind!=3)used=0;if(used>=65535)used=0;}
 done:
 if(buf)HeapFree(GetProcessHeap(),0,buf);
 AcquireSRWLockExclusive(&slLock);if(ws&&slSocket==ws){slSocket=0;WinHttpCloseHandle(ws);}ReleaseSRWLockExclusive(&slLock);
 if(req)WinHttpCloseHandle(req);if(conn)WinHttpCloseHandle(conn);if(base)WinHttpCloseHandle(base);}
static D slWorker(void*arg){SlJob*j=arg;
 slError=0;
 while(slCurrent(j->gen)){PostMessageW(panel,streamReport,j->gen,0);if(j->service)seSession(j);else slSession(j);if(!slCurrent(j->gen))break;
  if(slError){PostMessageW(panel,streamReport,j->gen,3);break;}
  logLine("program: ","reconnecting in 6 s");PostMessageW(panel,streamReport,j->gen,2);for(int i=0;i<24&&slCurrent(j->gen);i++)Sleep(250);}
 HeapFree(GetProcessHeap(),0,j);return 0;}
// socket.io (Engine.IO 3) needs a ping from the client every few seconds (the server asks for 10 s); sent from the settings window timer.
static void slPing(void){AcquireSRWLockExclusive(&slLock);if(slSocket&&!slService&&GetTickCount()-slLastPing>8000){slLastPing=GetTickCount();WinHttpWebSocketSend(slSocket,2,"2",1);}ReleaseSRWLockExclusive(&slLock);}
static void slToggle(void){
 if(slActive){logLine("program: ","disconnect pressed");AcquireSRWLockExclusive(&slLock);slGen++;H old=slSocket;slSocket=0;ReleaseSRWLockExclusive(&slLock);if(old)WinHttpCloseHandle(old);
  slActive=0;SetWindowTextW(slBtn,tr(L"اتصال",L"Connect"));SetWindowTextW(slStatus,tr(L"غير متصل",L"Not connected"));return;}
 SlJob*j=HeapAlloc(GetProcessHeap(),8,sizeof(SlJob));if(!j)return;
 static W raw[2048];int n=GetWindowTextW(slField,raw,2048),k=0;
 for(int i=0;i<n&&k<2047;i++){int c=raw[i];if(c>32&&c<127)j->token[k++]=c;}j->token[k]=0;
 if(k<20){HeapFree(GetProcessHeap(),0,j);SetWindowTextW(slStatus,tr(L"حط المفتاح أولاً",L"Paste the key first"));return;}
 j->service=slService;
 AcquireSRWLockExclusive(&slLock);j->gen=++slGen;ReleaseSRWLockExclusive(&slLock);
 slActive=1;SetWindowTextW(slBtn,tr(L"فصل",L"Disconnect"));logOpen();logLine("program: ",slService?"connect StreamElements":"connect Streamlabs");
 H t=CreateThread(0,0,slWorker,j,0,0);if(t)CloseHandle(t);else{slActive=0;SetWindowTextW(slBtn,tr(L"اتصال",L"Connect"));HeapFree(GetProcessHeap(),0,j);SetWindowTextW(slStatus,tr(L"تعذّر بدء الاتصال",L"Could not start the connection"));}}
static void slShowState(int gen,int state){if(gen!=slGen||!slActive)return;
 SetWindowTextW(slStatus,state==1?tr(L"متصل",L"Connected"):state==2?tr(L"نحاول مجددًا…",L"Retrying…"):state==3?tr(L"المفتاح غلط",L"Wrong key"):tr(L"جارٍ الاتصال…",L"Connecting…"));}
// Switching service: disconnect, remember the choice, show that service's saved key.
static void slChoose(int service){if(service==slService)return;if(slActive)slToggle();slService=service;iniPut(L"service",service);
 static W key[2048];loadText(service?L"streamelements":L"streamlabs",key,2048);SetWindowTextW(slField,key);
 SetWindowTextW(slStatus,tr(L"غير متصل",L"Not connected"));InvalidateRect(slPick[0],0,0);InvalidateRect(slPick[1],0,0);}
