// Extras: alert switches, sound, stream counter, bot and word filters, mentions,
// message duration, overlay corner and Twitch emote images.
extern D GetPrivateProfileIntW(const W*,const W*,int,const W*);
extern B WritePrivateProfileStringW(const W*,const W*,const W*,const W*);
extern D GetPrivateProfileStringW(const W*,const W*,const W*,W*,D,const W*);
extern B PlaySoundW(const void*,H,D);
extern int CoCreateInstance(const void*,H,D,const void*,H*);
extern B WinHttpQueryDataAvailable(H,D*),WinHttpReadData(H,void*,D,D*),GetWindowRect(H,Rect*);
static W ini[1024];
enum {emoteReady=0x8003};
// alertOn[1..6]: follow, subscription, gift, bits, raid, donation.
static int alertOn[7]={1,1,1,1,1,1,1},soundOn=1,counterOn=1,viewersOn=1,lifeSec=10,corner=2;
static int tally[7];
static W botList[300],wordList[300];
static int iniInt(const W*key,int def,int low,int high){int n=ini[0]?(int)GetPrivateProfileIntW(L"extras",key,def,ini):def;return n>=low&&n<=high?n:def;}
static void iniPut(const W*key,int v){W num[8];int i=7;num[i]=0;if(v<0)v=0;do{num[--i]='0'+v%10;v/=10;}while(v);if(ini[0])WritePrivateProfileStringW(L"extras",key,num+i,ini);}
static void keyName(W*out,const W*base,int i){int n=0;while(*base)out[n++]=*base++;out[n++]='0'+i;out[n]=0;}
static void loadExtras(void){
 for(int i=1;i<=6;i++){W key[16];keyName(key,L"alert",i);alertOn[i]=iniInt(key,1,0,1);}
 soundOn=iniInt(L"sound",1,0,1);counterOn=iniInt(L"counter",1,0,1);viewersOn=iniInt(L"viewers",1,0,1);lifeSec=iniInt(L"seconds",10,5,90);corner=iniInt(L"corner",2,0,3);
 if(ini[0]){GetPrivateProfileStringW(L"extras",L"bots",L"nightbot, streamelements, streamlabs, moobot, fossabot, wizebot, soundalerts",botList,300,ini);
  GetPrivateProfileStringW(L"extras",L"words",L"",wordList,300,ini);}
 else{const W*d=L"nightbot, streamelements, streamlabs, moobot, fossabot, wizebot, soundalerts";int n=0;while(*d)botList[n++]=*d++;botList[n]=0;}
}
// Positions are stored with an offset so screens left of or above the main one still work.
static int iniPos(const W*key){int v=iniInt(key,0,1,400000);return v?v-200000:-999999;}
static void putPos(const W*key,int v){iniPut(key,v+200000);}
static void saveText(const W*key,const W*text){if(ini[0])WritePrivateProfileStringW(L"extras",key,text,ini);}
static void loadText(const W*key,W*out,int cap){out[0]=0;if(ini[0])GetPrivateProfileStringW(L"extras",key,L"",out,cap,ini);}
static void saveList(const W*key,const W*text){if(ini[0])WritePrivateProfileStringW(L"extras",key,text,ini);}
static int lowerW(int c){return c>='A'&&c<='Z'?c+32:c;}
// Does `text` contain `word` (case-insensitive)? whole=1 asks for the whole text to match.
static int hasWord(const W*text,const W*word,int n,int whole){
 if(n<=0)return 0;
 for(const W*t=text;*t;t++){int k=0;while(k<n&&t[k]&&lowerW(t[k])==lowerW(word[k]))k++;if(k==n&&(!whole||(t==text&&!t[n])))return 1;if(whole)return 0;}
 return 0;}
// Walk a comma separated list; returns 1 when any entry matches.
static int listHit(const W*list,const W*text,int whole){
 const W*p=list;
 while(*p){while(*p==','||*p==' '||*p==0x60c)p++;const W*s=p;while(*p&&*p!=','&&*p!=0x60c)p++;const W*e=p;while(e>s&&e[-1]==' ')e--;
  if(e>s&&hasWord(text,s,(int)(e-s),whole))return 1;}
 return 0;}
static int hidden(const Line*l){
 W name[90];int i=0;const W*n=l->name;if(*n=='@')n++;while(n[i]&&i<89){name[i]=n[i];i++;}name[i]=0;
 return listHit(botList,name,1)||(!l->kind&&listHit(wordList,l->body,0));}
// Someone wrote the streamer's name: every channel typed in the settings counts.
static W ownNames[3][66];
static int mentions(const W*body){
 for(int i=0;i<3;i++){int n=0;while(ownNames[i][n])n++;if(n<3)continue;
  for(const W*t=body;*t;t++){int k=0;while(k<n&&t[k]&&lowerW(t[k])==ownNames[i][k])k++;
   if(k==n){int before=t==body?' ':lowerW(t[-1]),after=lowerW(t[n]);
    int inWord=(before>='a'&&before<='z')||(before>='0'&&before<='9')||before=='_'||(after>='a'&&after<='z')||(after>='0'&&after<='9')||after=='_';
    if(!inWord)return 1;}}}
 return 0;}
static void setOwnName(int i,const W*text){int n=0,k=0;if(text[0]=='@')k=1;while(text[k]&&n<64){ownNames[i][n++]=lowerW(text[k++]);}ownNames[i][n]=0;}
extern const unsigned char inter_chime[] __attribute__((visibility("hidden")));
static D lastChime;
static void chime(void){D now=GetTickCount();if(!soundOn||now-lastChime<700)return;lastChime=now;PlaySoundW(inter_chime,0,0x0001|0x0002|0x0004);}
// Chat history: every message shown is also kept here (last 400), for the history view (Ctrl+Alt+H).
enum {historyMax=400};
static Line*history;static int histCount,histStart,histOpen,histScroll,histShown,histTrackTop,histTrackH,histThumbH,histDrag,histHeight;
static Line*histAt(int i){return history+(histStart+i)%historyMax;}
static void remember(const Line*l){
 if(!history){history=HeapAlloc(GetProcessHeap(),8,sizeof(Line)*historyMax);if(!history)return;}
 int at=(histStart+histCount)%historyMax;if(histCount<historyMax)histCount++;else histStart=(histStart+1)%historyMax;
 history[at]=*l;if(histOpen&&histScroll>0&&histScroll<histCount-1)histScroll++;}
static D lifeOf(const Line*l){D s=(D)lifeSec*1000;return l->kind?2*s:s;}
static void append(Line*l){
 if(hidden(l))return;
 if(l->kind>=1&&l->kind<=6){if(!alertOn[l->kind])return;if(!l->sample){tally[l->kind]+=l->amount>0?l->amount:1;}chime();}
 l->mention=!l->kind&&mentions(l->body);
 setOpacity(255);if(count==limit){for(int i=1;i<count;i++)rows[i-1]=rows[i];count--;}rows[count++]=*l;rows[count-1].born=GetTickCount();remember(rows+count-1);InvalidateRect(overlay,0,0);}

// Twitch emote images: downloaded once per emote id, decoded with WIC, kept in memory.
// Ids are numbers for old emotes ("25") and "emotesv2_" + 32 hex digits (41 characters) for newer ones, like most sub emotes.
// Animated emotes keep every frame, one after another in `pixels`; ends[i] is when frame i ends, in ms from the start of the loop.
typedef struct {char id[72];volatile int state;int w,h,frames;D*pixels;int*ends;} Emote;
enum {emoteSlots=512}; // about 12 KB each, so a full cache is about 6 MB
static Emote emoteCache[emoteSlots];static void*emoteLock;static int emoteThread;
typedef struct {D a;unsigned short b,c;unsigned char d[8];} Guid;
static const Guid wicFactoryClass={0xcacaf262,0x9370,0x4615,{0xa1,0x3b,0x9f,0x55,0x39,0xda,0x4c,0x0a}};
static const Guid wicFactoryId={0xec5ec8a9,0xc395,0x4314,{0x9c,0x77,0x54,0xd7,0xa9,0x35,0xff,0x70}};
static const Guid pbgra={0x6fddc324,0x4e03,0x4bfe,{0xb1,0x85,0x3d,0x77,0x76,0x8d,0xc9,0x10}};
// Reads a small number from GIF metadata ("/grctlext/Delay" and so on). PROPVARIANT: type at 0, value at 8.
static int metaNumber(H reader,const W*name,int fallback){
 if(!reader)return fallback;unsigned char v[24]={0};if((int)CALL(reader,5,name,v)<0)return fallback;
 unsigned short t=*(unsigned short*)v;return t==17?v[8]:t==18?*(unsigned short*)(v+8):t==19?(int)*(D*)(v+8):fallback;}
// Decodes a PNG or an animated GIF. GIF frames are drawn onto the full picture one by one, honoring each frame's place and disposal.
static int decodeImage(H wic,unsigned char*data,D size,Emote*e){
 H stream=0,decoder=0,meta=0;int ok=0;unsigned count=0;D*canvas=0,*saved=0,*all=0;int*ends=0;
 if((int)CALL(wic,14,&stream)<0||!stream)goto out;
 if((int)CALL(stream,16,data,size)<0)goto out;
 if((int)CALL(wic,4,stream,0,0,&decoder)<0||!decoder)goto out;
 if((int)CALL(decoder,12,&count)<0||!count)goto out;if(count>150)count=150;
 CALL(decoder,8,&meta);
 int W_=metaNumber(meta,L"/logscrdesc/Width",0),H_=metaNumber(meta,L"/logscrdesc/Height",0);if(meta){CALL(meta,2);meta=0;}
 for(unsigned f=0;f<count;f++){H frame=0,conv=0,fm=0;unsigned w=0,h=0;int good=0;D*px=0;
  if((int)CALL(decoder,13,f,&frame)<0||!frame)goto next;
  if((int)CALL(wic,10,&conv)<0||!conv)goto next;
  if((int)CALL(conv,8,frame,&pbgra,0,0,0.0,0)<0)goto next;
  if((int)CALL(conv,3,&w,&h)<0||!w||!h||w>224||h>224)goto next;
  if(!f){if(W_<(int)w||W_>224)W_=w;if(H_<(int)h||H_>224)H_=h;if(W_>224||H_>112)goto next;
   canvas=HeapAlloc(GetProcessHeap(),8,W_*H_*4);saved=HeapAlloc(GetProcessHeap(),0,W_*H_*4);
   all=HeapAlloc(GetProcessHeap(),0,(size_t)W_*H_*4*count);ends=HeapAlloc(GetProcessHeap(),0,count*sizeof(int));if(!canvas||!saved||!all||!ends)goto next;}
  px=HeapAlloc(GetProcessHeap(),0,w*h*4);if(!px||(int)CALL(conv,7,0,w*4,w*h*4,px)<0)goto next;
  CALL(frame,8,&fm);
  {int left=metaNumber(fm,L"/imgdesc/Left",0),top=metaNumber(fm,L"/imgdesc/Top",0),disposal=metaNumber(fm,L"/grctlext/Disposal",0),delay=metaNumber(fm,L"/grctlext/Delay",10)*10;
   if(count==1){left=top=0;}if(delay<20)delay=100;
   if(disposal==3)for(int i=0;i<W_*H_;i++)saved[i]=canvas[i];
   for(unsigned y=0;y<h;y++){int cy=top+y;if(cy<0||cy>=H_)continue;for(unsigned x=0;x<w;x++){int cx=left+x;if(cx<0||cx>=W_)continue;D c=px[y*w+x];unsigned a=c>>24;if(!a)continue;
     D*d=canvas+cy*W_+cx;if(a==255)*d=c;else{unsigned k=255-a;D o=*d;*d=((((o>>24)*k/255)+a)<<24)|((((o>>16)&255)*k/255+((c>>16)&255))<<16)|((((o>>8)&255)*k/255+((c>>8)&255))<<8)|((o&255)*k/255+(c&255));}}}
   D*out=all+(size_t)f*W_*H_;for(int i=0;i<W_*H_;i++)out[i]=canvas[i];ends[f]=(f?ends[f-1]:0)+delay;
   if(disposal==2)for(unsigned y=0;y<h;y++){int cy=top+y;if(cy<0||cy>=H_)continue;for(unsigned x=0;x<w;x++){int cx=left+x;if(cx>=0&&cx<W_)canvas[cy*W_+cx]=0;}}
   else if(disposal==3)for(int i=0;i<W_*H_;i++)canvas[i]=saved[i];}
  good=1;
  next:
  if(px)HeapFree(GetProcessHeap(),0,px);if(fm)CALL(fm,2);if(conv)CALL(conv,2);if(frame)CALL(frame,2);
  if(!good){if(!f)goto out;count=f;break;}}
 e->w=W_;e->h=H_;e->frames=count;e->ends=ends;e->pixels=all;all=0;ends=0;ok=1;
 out:
 if(canvas)HeapFree(GetProcessHeap(),0,canvas);if(saved)HeapFree(GetProcessHeap(),0,saved);if(all)HeapFree(GetProcessHeap(),0,all);if(ends)HeapFree(GetProcessHeap(),0,ends);
 if(meta)CALL(meta,2);if(decoder)CALL(decoder,2);if(stream)CALL(stream,2);return ok;}
// The frame to show now. All animated emotes share one clock, like on Twitch.
static int animating;
static const D*emoteFrame(const Emote*e){if(e->frames<=1||saverMode)return e->pixels;animating=1;
 int t=(int)(GetTickCount()%(D)e->ends[e->frames-1]),f=0;while(f<e->frames-1&&t>=e->ends[f])f++;return e->pixels+(size_t)f*e->w*e->h;}
static int download(H conn,const char*id,unsigned char*buf,D cap,D*got){
 W path[128];const W*a=L"/emoticons/v2/";int n=0;while(*a)path[n++]=*a++;for(const char*c=id;*c&&n<100;c++)path[n++]=*c;
 a=L"/default/dark/2.0";while(*a)path[n++]=*a++;path[n]=0; // "default" is the animated GIF when there is one, else the PNG
 H req=WinHttpOpenRequest(conn,L"GET",path,0,0,0,0x00800000);int ok=0;*got=0;
 if(req&&WinHttpSendRequest(req,0,0,0,0,0,0)&&WinHttpReceiveResponse(req,0)){
  for(;;){D avail=0,read=0;if(!WinHttpQueryDataAvailable(req,&avail)||!avail)break;if(*got+avail>cap){*got=0;break;}
   if(!WinHttpReadData(req,buf+*got,avail,&read)||!read)break;*got+=read;}
  ok=*got>8;}
 if(req)WinHttpCloseHandle(req);return ok;}
static D emoteWorker(void*arg){
 (void)arg;CoInitializeEx(0,0);H wic=0;CoCreateInstance(&wicFactoryClass,0,1,&wicFactoryId,&wic);
 H base=WinHttpOpen(L"CornerChat/1",4,0,0,0),conn=base?WinHttpConnect(base,L"static-cdn.jtvnw.net",443,0):0;
 unsigned char*buf=HeapAlloc(GetProcessHeap(),0,1<<20);
 for(;;){int found=0;
  for(int i=0;i<emoteSlots;i++)if(emoteCache[i].state==1){found=1;D got=0;Emote*e=&emoteCache[i];
   int ok=wic&&conn&&buf&&download(conn,e->id,buf,1<<20,&got)&&decodeImage(wic,buf,got,e);
   e->state=ok?2:3;PostMessageW(panel,emoteReady,0,0);}
  if(!found)Sleep(120);}
 return 0;}
// Returns the cache slot for an emote id, asking for a download the first time.
static int emoteSlot(const char*id,int n){
 if(n<1||n>70)return -1;int slot=-1;
 AcquireSRWLockExclusive(&emoteLock);
 for(int i=0;i<emoteSlots;i++){Emote*e=&emoteCache[i];if(!e->state){if(slot<0)slot=-2-i;continue;}
  int k=0;while(k<n&&e->id[k]==id[k])k++;if(k==n&&!e->id[n]){slot=i;break;}}
 if(slot<=-2){slot=-2-slot;Emote*e=&emoteCache[slot];for(int k=0;k<n;k++)e->id[k]=id[k];e->id[n]=0;e->state=1;
  if(!emoteThread){emoteThread=1;H t=CreateThread(0,0,emoteWorker,0,0,0);if(t)CloseHandle(t);}}
 ReleaseSRWLockExclusive(&emoteLock);
 return slot<0?-1:slot;}
// A message whose emote pictures are still downloading waits (up to 1.5 s) so it shows with its emotes, not their names first.
// Messages behind it wait too, so the order never changes. Once an emote is downloaded, messages with it show at once.
enum {waitSlots=32};
static Line*waiting[waitSlots];static D waitSince[waitSlots];static int waitCount;
static int emotesReady(const Line*l){for(int i=0;i<l->emotes;i++)if(emoteCache[l->emote[i][2]].state==1)return 0;return 1;}
static void releaseWaiting(void){D now=GetTickCount();int k=0;
 while(k<waitCount&&(emotesReady(waiting[k])||now-waitSince[k]>=1500||waitCount-k>waitSlots-1)){append(waiting[k]);HeapFree(GetProcessHeap(),0,waiting[k]);k++;}
 for(int i=k;i<waitCount;i++){waiting[i-k]=waiting[i];waitSince[i-k]=waitSince[i];}waitCount-=k;}
// Shows a message from a connection, now or as soon as its emotes are ready. Takes the HeapAlloc'd line.
static void arrive(Line*l){
 if(!waitCount&&emotesReady(l)){append(l);HeapFree(GetProcessHeap(),0,l);return;}
 if(waitCount==waitSlots){append(waiting[0]);HeapFree(GetProcessHeap(),0,waiting[0]);for(int i=1;i<waitCount;i++){waiting[i-1]=waiting[i];waitSince[i-1]=waitSince[i];}waitCount--;}
 waiting[waitCount]=l;waitSince[waitCount]=GetTickCount();waitCount++;releaseWaiting();}
// Twitch gives emote places as code point ranges of the message; map them to the UTF-16 text.
static void readEmotes(Line*l,const char*tag){
 short at[520];int cp=0;for(int i=0;l->body[i]&&i<519;i++){if(l->body[i]>=0xdc00&&l->body[i]<0xe000)continue;if(cp<520)at[cp++]=i;}
 int bodyLen=0;while(l->body[bodyLen])bodyLen++;
 const char*p=tag;
 while(*p&&l->emotes<24){const char*id=p;while(*p&&*p!=':')p++;if(!*p)break;int idLen=(int)(p-id);p++;
  int slot=emoteSlot(id,idLen);
  while(*p&&*p!='/'){int a=0,b=0;while(*p>='0'&&*p<='9')a=a*10+*p++-'0';if(*p=='-')p++;while(*p>='0'&&*p<='9')b=b*10+*p++-'0';
   if(slot>=0&&a<=b&&b<cp&&l->emotes<24){int s=at[a],e=b+1<cp?at[b+1]:bodyLen;l->emote[l->emotes][0]=s;l->emote[l->emotes][1]=e;l->emote[l->emotes][2]=slot;l->emotes++;}
   if(*p==',')p++;else if(*p&&*p!='/'){while(*p&&*p!='/')p++;}}
  if(*p=='/')p++;}
 // keep them in text order
 for(int i=1;i<l->emotes;i++)for(int j=i;j>0&&l->emote[j][0]<l->emote[j-1][0];j--)for(int k=0;k<3;k++){short t=l->emote[j][k];l->emote[j][k]=l->emote[j-1][k];l->emote[j-1][k]=t;}
}
// Twitch roles from the badges tag: 1 broadcaster, 2 moderator, 4 VIP, 8 subscriber.
static int readRoles(const char*tag){
 int r=0;const char*p=tag;
 while(*p){if(starts(p,"broadcaster/"))r|=1;else if(starts(p,"moderator/"))r|=2;else if(starts(p,"vip/"))r|=4;else if(starts(p,"subscriber/")||starts(p,"founder/"))r|=8;
  while(*p&&*p!=',')p++;if(*p)p++;}
 return r;}

// Live viewers and stream time for the connected Twitch channel, read once a minute from decapi.me
// (a public helper used by chat bots; it needs no sign-in).
static volatile int liveViewers=-1;static volatile D liveSince;static char liveChannel[26];static void*liveLock;static int liveThread;
enum {liveUpdate=0x8006};
static int httpText(H conn,const W*path,char*out,int cap){
 H req=WinHttpOpenRequest(conn,L"GET",path,0,0,0,0x00800000);int n=0;
 if(req&&WinHttpSendRequest(req,0,0,0,0,0,0)&&WinHttpReceiveResponse(req,0)){
  for(;;){D avail=0,read=0;if(!WinHttpQueryDataAvailable(req,&avail)||!avail||n+(int)avail>=cap)break;if(!WinHttpReadData(req,out+n,avail,&read)||!read)break;n+=read;}}
 out[n]=0;if(req)WinHttpCloseHandle(req);return n;}
// "1 day, 7 hours, 45 minutes, 30 seconds" -> seconds; -1 when offline.
static int uptimeSeconds(const char*t){
 int total=0,any=0;
 while(*t){while(*t&&(*t<'0'||*t>'9'))t++;if(!*t)break;int n=0;while(*t>='0'&&*t<='9')n=n*10+*t++-'0';while(*t==' ')t++;
  int unit=starts(t,"day")?86400:starts(t,"hour")?3600:starts(t,"minute")?60:starts(t,"second")?1:0;if(!unit)return -1;total+=n*unit;any=1;}
 return any?total:-1;}
static int viewerNumber(const char*t){while(*t==' '||*t=='\n'||*t=='\r')t++;if(*t<'0'||*t>'9')return -1;int n=0;while(*t>='0'&&*t<='9')n=n*10+*t++-'0';while(*t==' '||*t=='\n'||*t=='\r')t++;return *t?-1:n;}
static D liveWorker(void*arg){
 (void)arg;H base=WinHttpOpen(L"CornerChat/1",4,0,0,0),conn=base?WinHttpConnect(base,L"decapi.me",443,0):0;char text[300],channel[26];
 for(;;){AcquireSRWLockExclusive(&liveLock);copy(channel,liveChannel,26);ReleaseSRWLockExclusive(&liveLock);
  if(channel[0]&&conn){W path[80];
   const W*a=L"/twitch/viewercount/";int n=0;while(*a)path[n++]=*a++;for(int i=0;channel[i];i++)path[n++]=channel[i];path[n]=0;
   int viewers=httpText(conn,path,text,300)?viewerNumber(text):-1;
   a=L"/twitch/uptime/";n=0;while(*a)path[n++]=*a++;for(int i=0;channel[i];i++)path[n++]=channel[i];path[n]=0;
   int secs=viewers>=0&&httpText(conn,path,text,300)?uptimeSeconds(text):-1;
   AcquireSRWLockExclusive(&liveLock);int same=1;for(int i=0;i<26&&(channel[i]||liveChannel[i]);i++)if(channel[i]!=liveChannel[i])same=0;
   if(same){liveViewers=secs>=0?viewers:-1;if(secs>=0)liveSince=GetTickCount()-(D)secs*1000;}
   ReleaseSRWLockExclusive(&liveLock);PostMessageW(panel,liveUpdate,0,0);}
  for(int i=0;i<60;i++){Sleep(1000);AcquireSRWLockExclusive(&liveLock);int changed=0;for(int k=0;k<26&&(channel[k]||liveChannel[k]);k++)if(channel[k]!=liveChannel[k])changed=1;ReleaseSRWLockExclusive(&liveLock);if(changed)break;}}
 return 0;}
static void watchLive(const char*channel){
 AcquireSRWLockExclusive(&liveLock);copy(liveChannel,channel?channel:"",26);liveViewers=-1;ReleaseSRWLockExclusive(&liveLock);
 if(channel&&*channel&&!liveThread){liveThread=1;H t=CreateThread(0,0,liveWorker,0,0,0);if(t)CloseHandle(t);}}
static int liveText(W*out){
 int v=liveViewers;if(!viewersOn||v<0){out[0]=0;return 0;}
 int n=0;W num[12];int j=11;num[j]=0;int x=v;do{num[--j]='0'+x%10;x/=10;}while(x);while(num[j])out[n++]=num[j++];
 const W*a=tr(L" مشاهد  ·  ",L" viewers  ·  ");while(*a)out[n++]=*a++;
 D secs=(GetTickCount()-liveSince)/1000;int h=(int)(secs/3600),m=(int)(secs/60%60),sec=(int)(secs%60);
 j=11;num[j]=0;x=h;do{num[--j]='0'+x%10;x/=10;}while(x);while(num[j])out[n++]=num[j++];
 out[n++]=':';out[n++]='0'+m/10;out[n++]='0'+m%10;out[n++]=':';out[n++]='0'+sec/10;out[n++]='0'+sec%10;out[n]=0;return n;}

// Keyboard shortcuts, changeable on the "الاختصارات" page. mod bits: 1 Alt, 2 Ctrl, 4 Shift, 8 Win; key 0 = none.
// 0 history, 1-4 old history scrolling (removed from the page, kept so saved indexes stay the same), 5 hide/show chat, 6 clear chat, 7 sound on/off, 8 Stream Manager, 9 Twitch chat, 10 OBS stream, 11 OBS record, 12 OBS mic, 13 next scene, 14 previous scene.
enum {hotkeyCount=15};
static int hotMod[hotkeyCount]={3,3,3,3,3,3,0,3,3,3,3,3,3,3,3},hotKey[hotkeyCount]={'H',0x26,0x28,0x21,0x22,'C',0,'M','D','T','S','R','V',0x22,0x21},hotFail[hotkeyCount],captureIndex=-1,chatHidden;
static void loadHotkeys(void){for(int i=0;i<hotkeyCount;i++){W key[16];keyName(key,L"hotkey",i);int v=iniInt(key,-1,0,65535);if(v>=0){hotMod[i]=v>>8;hotKey[i]=v&255;}}}
static void saveHotkey(int i){W key[16];keyName(key,L"hotkey",i);iniPut(key,hotMod[i]*256+hotKey[i]);}
static void addText(W*out,const W*s){int n=0;while(out[n])n++;while(*s)out[n++]=*s++;out[n]=0;}
static void hotkeyName(int i,W*out){
 out[0]=0;if(!hotKey[i]){addText(out,tr(L"بدون",L"None"));return;}
 if(hotMod[i]&2)addText(out,L"Ctrl + ");if(hotMod[i]&1)addText(out,L"Alt + ");if(hotMod[i]&4)addText(out,L"Shift + ");if(hotMod[i]&8)addText(out,L"Win + ");
 int k=hotKey[i];W one[2]={0,0};
 if((k>='A'&&k<='Z')||(k>='0'&&k<='9')){one[0]=k;addText(out,one);}
 else if(k>=0x70&&k<=0x87){addText(out,L"F");W num[4];int n=k-0x6f,j=3;num[j]=0;do{num[--j]='0'+n%10;n/=10;}while(n);addText(out,num+j);}
 else if(k>=0x60&&k<=0x69){addText(out,L"Num ");one[0]='0'+k-0x60;addText(out,one);}
 else addText(out,k==0x26?L"Up":k==0x28?L"Down":k==0x25?L"Left":k==0x27?L"Right":k==0x21?L"Page Up":k==0x22?L"Page Down":k==0x24?L"Home":k==0x23?L"End":
  k==0x2d?L"Insert":k==0x2e?L"Delete":k==0x20?L"Space":k==0x09?L"Tab":k==0xc0?L"`":k==0xbd?L"-":k==0xbb?L"=":k==0xdb?L"[":k==0xdd?L"]":k==0xba?L";":k==0xde?L"'":k==0xbc?L",":k==0xbe?L".":k==0xbf?L"/":k==0xdc?L"\\":L"?");
 if(hotFail[i])addText(out,tr(L"  (مأخوذ)",L"  (taken)"));}
