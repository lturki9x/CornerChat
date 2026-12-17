#include "app.c"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
B InvalidateRect(H w,Rect*r,B b){return 1;}
static int clockFrozen;D GetTickCount(void){static D t=5000;return clockFrozen?t:(t+=1000);}
B WritePrivateProfileStringW(const W*a,const W*b,const W*c,const W*d){return 1;}
static int chimes;B PlaySoundW(const void*s,H h,D f){chimes++;return 1;}
const unsigned char inter_chime[4];
static int keysDown[256];short GetKeyState(int k){return keysDown[k&255]?-128:0;}
static int registered[16];B RegisterHotKey(H h,int id,D mod,D vk){registered[id]=1;return vk!='X';}B UnregisterHotKey(H h,int id){registered[id]=0;return 1;}
B SetWindowTextW(H h,const W*t){return 1;}
H GetProcessHeap(void){return 0;}
void*HeapAlloc(H h,D f,U n){return calloc(1,n);}
B HeapFree(H h,D f,H p){free(p);return 1;}
D GetPrivateProfileIntW(const W*a,const W*b,int d,const W*c){return d;}
D GetPrivateProfileStringW(const W*a,const W*b,const W*d,W*o,D n,const W*c){int i=0;while(d[i]){o[i]=d[i];i++;}o[i]=0;return i;}
static Line make(const W*name,const W*body,int kind){Line l={0};int i=0;while(name[i]){l.name[i]=name[i];i++;}i=0;while(body[i]){l.body[i]=body[i];i++;}l.kind=kind;return l;}
void AcquireSRWLockExclusive(void**l){}void ReleaseSRWLockExclusive(void**l){}

// ---- fake WIC: a 4x4 GIF with two frames, the second a 2x2 patch at (1,1) ----
#include <stdarg.h>
typedef struct {void**vt;int kind,index;} Fake;
static void*fvt[5][20];static Fake fwic={fvt[0],0},fdec={fvt[1],1},fstream={fvt[2],2};
static Fake fframes[2]={{fvt[3],3,0},{fvt[3],3,1}},fconv={fvt[4],4},fmeta[3]={{fvt[2],5,0},{fvt[2],5,1},{fvt[2],5,2}};
static int convFrame;
static I fOk(H o,...){return 0;}
static I fCreate(H o,...){va_list a;va_start(a,o);H*out=va_arg(a,H*);va_end(a);*out=&fstream;return 0;}
static I fFromStream(H o,...){va_list a;va_start(a,o);va_arg(a,H);va_arg(a,H);va_arg(a,int);H*out=va_arg(a,H*);va_end(a);*out=&fdec;return 0;}
static I fConvNew(H o,...){va_list a;va_start(a,o);H*out=va_arg(a,H*);va_end(a);*out=&fconv;return 0;}
static I fCount(H o,...){va_list a;va_start(a,o);unsigned*c=va_arg(a,unsigned*);va_end(a);*c=2;return 0;}
static I fFrame(H o,...){va_list a;va_start(a,o);unsigned i=va_arg(a,unsigned);H*out=va_arg(a,H*);va_end(a);*out=&fframes[i];return 0;}
static I fDecMeta(H o,...){va_list a;va_start(a,o);H*out=va_arg(a,H*);va_end(a);*out=&fmeta[2];return 0;}
static I fFrameMeta(H o,...){va_list a;va_start(a,o);H*out=va_arg(a,H*);va_end(a);*out=&fmeta[((Fake*)o)->index];return 0;}
static I fConvInit(H o,...){va_list a;va_start(a,o);Fake*src=va_arg(a,Fake*);va_end(a);convFrame=src->index;return 0;}
static I fSize(H o,...){va_list a;va_start(a,o);unsigned*w=va_arg(a,unsigned*),*h=va_arg(a,unsigned*);va_end(a);*w=*h=convFrame?2:4;return 0;}
static I fPixels(H o,...){va_list a;va_start(a,o);va_arg(a,H);va_arg(a,unsigned);unsigned n=va_arg(a,unsigned);D*p=va_arg(a,D*);va_end(a);for(unsigned i=0;i<n/4;i++)p[i]=convFrame?0xff0000ffu:0xffff0000u;return 0;}
static I fMetaByName(H o,...){va_list a;va_start(a,o);const W*name=va_arg(a,const W*);unsigned char*v=va_arg(a,unsigned char*);va_end(a);int i=((Fake*)o)->index;
 const W*n=name;int key=n[1]=='l'?(n[13]=='W'?1:2):n[10]=='D'&&n[11]=='e'?3:n[10]=='D'?4:n[9]=='L'?5:6;
 int val=i==2?4:key==3?(i?0:5):key==4?1:key==5||key==6?(i?1:0):0;*(unsigned short*)v=18;*(unsigned short*)(v+8)=val;return 0;}
static void fakeSetup(void){for(int t=0;t<5;t++)for(int k=0;k<20;k++)fvt[t][k]=(void*)fOk;
 fvt[0][14]=(void*)fCreate;fvt[0][4]=(void*)fFromStream;fvt[0][10]=(void*)fConvNew;
 fvt[1][12]=(void*)fCount;fvt[1][13]=(void*)fFrame;fvt[1][8]=(void*)fDecMeta;fvt[3][8]=(void*)fFrameMeta;
 fvt[4][8]=(void*)fConvInit;fvt[4][3]=(void*)fSize;fvt[4][7]=(void*)fPixels;fvt[2][5]=(void*)fMetaByName;}
static char sent[2000];D WinHttpWebSocketSend(H ws,int t,void*b,D n){memcpy(sent,b,n);sent[n]=0;return 0;}
static Line*lastCard(void){return count?rows+count-1:0;}
int main(void){
 loadExtras();limit=20;
 Line a=make(L"Nightbot",L"!discord",0);append(&a);assert(count==0);
 Line b=make(L"Sami",L"hello",0);append(&b);assert(count==1);
 int n=0;const W*words=L"spoiler, حرق";while(words[n]){wordList[n]=words[n];n++;}wordList[n]=0;
 Line c=make(L"Sami",L"no SPOILER please",0);append(&c);assert(count==1);
 Line c2=make(L"Sami",L"لا تحرق علينا",0);append(&c2);assert(count==1);
 setOwnName(0,L"@Turki99");Line d=make(L"Sami",L"هلا turki99 كيفك",0);append(&d);assert(count==2&&rows[1].mention);
 Line e=make(L"Sami",L"turki999 not me",0);append(&e);assert(!rows[2].mention);
 Line f=make(L"Sami",L"x",2);append(&f);assert(tally[2]==1&&chimes==1);
 alertOn[3]=0;Line g=make(L"Sami",L"gift",3);append(&g);assert(tally[3]==0&&count==4);
 Line h=make(L"Sami",L"bits",4);h.amount=300;h.sample=0;append(&h);assert(tally[4]==300);
 Line s=make(L"Sami",L"bits",4);s.amount=300;s.sample=1;append(&s);assert(tally[4]==300);
 W out[160];counterText(out);
 lifeSec=10;assert(lifeOf(&rows[0])==10000&&lifeOf(&rows[3])==20000);
 // badge shapes as a picture for a visual check
 ow=4*40;static D buf[160*40];pixels=buf;for(int r=0,i=0;r<=3;r++){int role=1<<r;roleIcon(role,i*40+4,4,32,40);i++;}
 FILE*fp=fopen("roles.ppm","wb");fprintf(fp,"P6 %d %d 255\n",ow,40);for(int i=0;i<ow*40;i++){D p=buf[i];unsigned a=p>>24;unsigned char px[3]={(p>>16)&255,(p>>8)&255,p&255};if(!a){px[0]=px[1]=px[2]=30;}fwrite(px,1,3,fp);}fclose(fp);
 assert(uptimeSeconds("1 day, 7 hours, 45 minutes, 30 seconds")==86400+7*3600+45*60+30);assert(uptimeSeconds("lturkii is offline")==-1);assert(uptimeSeconds("12 minutes, 3 seconds")==723);
 assert(viewerNumber("442")==442&&viewerNumber("lturkii is offline")==-1&&viewerNumber("0\n")==0);
 liveViewers=442;W live[80];assert(liveText(live)>5);viewersOn=0;assert(!liveText(live));
 // history keeps what was shown, newest last, and drops the oldest past 400
 int before=histCount;Line m=make(L"Old",L"first",0);append(&m);assert(histCount==before+1&&histAt(histCount-1)->body[0]=='f');
 for(int i=0;i<450;i++){Line z=make(L"Z",L"x",0);append(&z);}assert(histCount==400&&histAt(399)->name[0]=='Z');
 histOpen=1;histScroll=5;Line q=make(L"Q",L"new",0);append(&q);assert(histScroll==6);histOpen=0;
 // shortcuts: defaults, change one, Esc cancels, Backspace removes, a taken key is marked
 loadHotkeys();W name[60];hotkeyName(0,name);assert(!memcmp(name,L"Ctrl + Alt + H",30));
 registerHotkeys();assert(registered[1]&&!registered[2]&&registered[6]&&!registered[7]&&registered[9]&&registered[10]);
 captureIndex=5;keysDown[0x11]=1;keysDown[0x10]=1;assert(captureKey(0x100,'K'));assert(hotKey[5]=='K'&&hotMod[5]==6&&captureIndex==-1);keysDown[0x10]=0;
 hotkeyName(5,name);assert(!memcmp(name,L"Ctrl + Shift + K",32));
 captureIndex=6;keysDown[0x11]=0;assert(captureKey(0x100,'Q')&&captureIndex==6);assert(captureKey(0x100,0x71)&&hotKey[6]==0x71&&hotMod[6]==0);
 captureIndex=6;assert(captureKey(0x100,27)&&hotKey[6]==0x71&&captureIndex==-1);
 captureIndex=6;assert(captureKey(0x100,8)&&hotKey[6]==0);
 captureIndex=7;keysDown[0x11]=1;keysDown[0x12]=1;captureKey(0x100,'X');assert(hotFail[7]);hotkeyName(7,name);
 captureIndex=0;captureKey(0x104,'K');assert(hotKey[0]=='K'&&hotMod[0]==3&&hotKey[5]=='K');
 assert(newerVersion("v1.1","1.0")&&!newerVersion("v1.0","1.0")&&newerVersion("1.10","1.9")&&!newerVersion("0.9","1.0")&&newerVersion("2","1.9"));
 {char rel[]="{\"tag_name\":\"v9.9\",\"name\":\"x\",\"assets\":[{\"name\":\"notes.txt\",\"browser_download_url\":\"https://github.com/a/b/n.txt\"},{\"name\":\"CornerChat.exe\",\"browser_download_url\":\"https://github.com/lturki9x/CornerChat/releases/download/v1.2/CornerChat.exe\"}]}";
  char tag[32];W url[600];assert(readRelease(rel,tag,32,url,600)&&!strcmp(tag,"v9.9")&&url[0]=='h'&&url[8]=='g');
  char same[]="{\"tag_name\":\"v1.0\",\"assets\":[{\"name\":\"CornerChat.exe\",\"browser_download_url\":\"https://x/y.exe\"}]}";assert(!readRelease(same,tag,32,url,600));
  char none[]="{\"message\":\"Not Found\"}";assert(!readRelease(none,tag,32,url,600));}
 {obsReady=1;obsSocket=(H)1;
  char a[]="{\"requestType\":\"GetSceneList\",\"requestId\":\"GetSceneList\",\"requestStatus\":{\"result\":true,\"code\":100},\"responseData\":{\"currentProgramSceneName\":\"Game \\\"1\\\"\",\"scenes\":[{\"sceneIndex\":0,\"sceneName\":\"Ending\"},{\"sceneIndex\":1,\"sceneName\":\"Game \\\"1\\\"\"},{\"sceneIndex\":2,\"sceneName\":\"\u0627\u0644\u0628\u062f\u0627\u064a\u0629\"}]}}";
  obsRead(a);assert(obsSceneCount==3&&obsSceneNow==1&&obsScenes[0][0]==0x627&&obsScenes[2][0]=='E');
  obsStep(1);assert(strstr(sent,"\"requestType\":\"SetCurrentProgramScene\"")&&strstr(sent,"\"sceneName\":\"Ending\""));
  obsStep(-1);assert(strstr(sent,"\"sceneName\":\"\xd8\xa7\xd9\x84"));
  char m[]="{\"requestType\":\"GetSpecialInputs\",\"requestStatus\":{\"result\":true},\"responseData\":{\"desktop1\":\"Desktop Audio\",\"mic1\":\"Mic/Aux\",\"mic2\":null}}";
  obsRead(m);assert(equalW(obsMic,L"Mic/Aux")&&strstr(sent,"GetInputMute"));
  char e1[]="{\"eventType\":\"InputMuteStateChanged\",\"eventIntent\":8,\"eventData\":{\"inputName\":\"Mic/Aux\",\"inputUuid\":\"u\",\"inputMuted\":true}}";
  obsRead(e1);assert(obsMuted==1&&lastCard()->kind==9);
  char e2[]="{\"eventType\":\"StreamStateChanged\",\"eventIntent\":64,\"eventData\":{\"outputActive\":true,\"outputState\":\"OBS_WEBSOCKET_OUTPUT_STARTED\"}}";
  obsRead(e2);assert(obsLive==1&&lastCard()->kind==8);
  W line[160];assert(obsText(line));{const W*want=tr(L"المايك مكتوم",L"Mic muted");int found=0;for(int i=0;line[i];i++){int k=0;while(want[k]&&line[i+k]==want[k])k++;if(!want[k])found=1;}assert(found);}
  obsStream();assert(obsArmed&&!strstr(sent,"StopStream"));obsStream();assert(!obsArmed&&strstr(sent,"\"StopStream\""));
  char h[]="{\"requestType\":\"GetStreamStatus\",\"requestStatus\":{\"result\":true},\"responseData\":{\"outputActive\":true,\"outputReconnecting\":false,\"outputCongestion\":0.0,\"outputDuration\":3723000,\"outputSkippedFrames\":0,\"outputTotalFrames\":1000}}";
  obsRead(h);char h2[]="{\"requestType\":\"GetStreamStatus\",\"requestStatus\":{\"result\":true},\"responseData\":{\"outputActive\":true,\"outputReconnecting\":false,\"outputCongestion\":0.0,\"outputDuration\":3725000,\"outputSkippedFrames\":90,\"outputTotalFrames\":1120}}";
  obsWarnAt=0;obsRead(h2);assert(obsWarnAt&&lastCard()->kind==9&&obsLiveSince);
  char bad[]="{\"requestType\":\"StartStream\",\"requestStatus\":{\"result\":false,\"code\":500,\"comment\":\"Stream already active.\"}}";
  obsRead(bad);assert(lastCard()->kind==9);
  char so[]="{\"eventType\":\"StreamStateChanged\",\"eventData\":{\"outputActive\":false,\"outputState\":\"OBS_WEBSOCKET_OUTPUT_STOPPED\"}}";
  obsRead(so);assert(!obsLive);
  char au[48];obsAuth("supersecretpassword","lM1GncleQOaCu9lT1yeUZhFYnqhsLLP1G5lAGo3ixaI=","+IxH4CnCiqpX1rM9scsNynZzbOe4KhDeYcTNS3PDaeY=",au);assert(!strcmp(au,"1Ct943GAT+6YQUUX47Ia/ncufilbe6+oD6lY+5kaCu4="));
  obsReady=0;obsSocket=0;}
 {clockFrozen=1;int before=count;for(int i=0;i<emoteSlots;i++)emoteCache[i].state=0;emoteCache[0].state=1;
  Line*a=HeapAlloc(0,8,sizeof(Line));addW(a->name,L"A");addW(a->body,L"lturkiH6f");a->emotes=1;a->emote[0][1]=9;
  Line*b=HeapAlloc(0,8,sizeof(Line));addW(b->name,L"B");addW(b->body,L"after");
  arrive(a);arrive(b);assert(count==before&&waitCount==2);
  emoteCache[0].state=2;releaseWaiting();assert(waitCount==0&&count>=2&&rows[count-2].name[0]=='A'&&rows[count-1].name[0]=='B');(void)before;
  Line*c=HeapAlloc(0,8,sizeof(Line));addW(c->name,L"C");c->emotes=1;emoteCache[1].state=1;c->emote[0][2]=1;arrive(c);assert(waitCount==1);
  releaseWaiting();assert(waitCount==1);clockFrozen=0;GetTickCount();releaseWaiting();assert(waitCount==0&&rows[count-1].name[0]=='C');emoteCache[0].state=emoteCache[1].state=0;}
 {fakeSetup();Emote e={0};unsigned char gif[16]={0};assert(decodeImage((H)&fwic,gif,16,&e));
  assert(e.w==4&&e.h==4&&e.frames==2&&e.ends[0]==50&&e.ends[1]==150);
  assert(e.pixels[0]==0xffff0000u&&e.pixels[16+0]==0xffff0000u&&e.pixels[16+5]==0xff0000ffu&&e.pixels[16+10]==0xff0000ffu&&e.pixels[16+15]==0xffff0000u&&e.pixels[5]==0xffff0000u);
  saverMode=1;assert(emoteFrame(&e)==e.pixels);saverMode=0;animating=0;emoteFrame(&e);assert(animating);}
 puts("filters, mentions, alert switches, counter, durations, live viewer, history, shortcut, update, OBS, emote wait and animated emote checks passed");}
