#include "app.c"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static Line received;static char sent[128];static int joined;
H GetProcessHeap(void){return 0;}
H HeapAlloc(H h,D f,U size){return calloc(1,size);}
B HeapFree(H h,D f,H p){free(p);return 1;}
int MultiByteToWideChar(D cp,D flags,const char*s,int n,W*dst,int lim){int k=0;
 for(int i=0;i<n;){unsigned c=(unsigned char)s[i++];int more=c<128?0:c<224?1:c<240?2:3;if(more)c&=more==1?31:more==2?15:7;while(more--&&i<n)c=(c<<6)|((unsigned char)s[i++]&63);
  if(c>65535){c-=65536;assert(k+2<=lim);dst[k++]=0xd800+(c>>10);dst[k++]=0xdc00+(c&1023);}else{assert(k<lim);dst[k++]=c;}}
 return k;}
static int slState=-1;
B PostMessageW(H h,D m,U w,I l){if(m==streamReport){slState=l;return 1;}if(m==update||m==streamUpdate){received=*(Line*)l;free((void*)l);}else if(m==report)joined=l;return 1;}
static int downloads;
void AcquireSRWLockExclusive(void**l){} void ReleaseSRWLockExclusive(void**l){}
H CreateThread(H a,U b,D(*f)(void*),void*p,D c,D*d){downloads++;return 0;} B CloseHandle(H h){return 1;}
int CoCreateInstance(const void*a,H b,D c,const void*d,H*e){return -1;} int CoInitializeEx(H a,D b){return 0;} void Sleep(D d){}
H WinHttpOpen(const W*a,D b,const W*c,const W*d,D e){return 0;} H WinHttpConnect(H a,const W*b,unsigned short c,D d){return 0;}
H WinHttpOpenRequest(H a,const W*b,const W*c,const W*d,const W*e,const W**f,D g){return 0;} B WinHttpCloseHandle(H h){return 1;}
B WinHttpSendRequest(H a,const W*b,D c,void*d,D e,D f,U g){return 0;} B WinHttpReceiveResponse(H a,void*b){return 0;}
B WinHttpQueryDataAvailable(H a,D*b){return 0;} B WinHttpReadData(H a,void*b,D c,D*d){return 0;}
D WinHttpWebSocketSend(H h,int kind,void*s,D n){memcpy(sent,s,n);sent[n]=0;return 0;}
int main(void){
 Job j={1,"example"};char p[]="PING :server", welcome[]=":server 001 justinfan :Welcome",room[]="@room-id=1 :server ROOMSTATE #example",message[]="@color=;display-name=Player :user!user@host PRIVMSG #example :hello";
assert(process(0,&j,p)&&!strcmp(sent,"PONG :server"));assert(process(0,&j,welcome)&&!strcmp(sent,"JOIN #example"));process(0,&j,room);assert(joined);process(0,&j,message);assert(!memcmp(received.name,L"Player",14)&&!memcmp(received.body,L"hello",12)); char sub[]="@badge-info=;display-name=Turki;login=turki;msg-id=resub;msg-param-cumulative-months=3 :tmi.twitch.tv USERNOTICE #example :keep going";
 process(0,&j,sub);assert(received.kind==2&&!memcmp(received.name,L"Turki",10));
 const W*expect=L"جدّد اشتراكه · الشهر 3 — keep going";int n=0;while(expect[n])n++;assert(!memcmp(received.body,expect,(n+1)*2));
 char bits[]="@bits=100;display-name=Nora :nora!nora@host PRIVMSG #example :Cheer100 hi";process(0,&j,bits);assert(received.kind==4&&!memcmp(received.name,L"Nora",8));
 char part[]="@display-name=A;msg-id=subgift;msg-param-community-gift-id=9 :tmi.twitch.tv USERNOTICE #example";received.kind=-1;process(0,&j,part);assert(received.kind==-1);
 char mystery[]="@display-name=A;msg-id=submysterygift;msg-param-mass-gift-count=5 :tmi.twitch.tv USERNOTICE #example";process(0,&j,mystery);assert(received.kind==3);
 char plain[]="@display-name=B :b!b@host PRIVMSG #example :hello";process(0,&j,plain);assert(received.kind==0&&!memcmp(received.body,L"hello",12));
 puts("Twitch chat, subs, bits and gift checks passed"); char modline[]="@badges=moderator/1,subscriber/6;emotes=25:0-4,12-16;display-name=Mod :mod!mod@host PRIVMSG #example :Kappa hello Kappa";process(0,&j,modline);
 assert(received.kind==0&&received.roles==(2|8)&&received.emotes==2&&received.emote[0][0]==0&&received.emote[0][1]==5&&received.emote[1][0]==12&&received.emote[1][1]==17&&received.emote[0][2]==received.emote[1][2]&&downloads==1);
 char emoji[]="@emotes=25:2-6;display-name=E :e!e@host PRIVMSG #example :\xf0\x9f\x91\x8b Kappa";process(0,&j,emoji);assert(received.emotes==1&&received.emote[0][0]==3&&received.emote[0][1]==8);
 char subEmote[]="@emotes=emotesv2_a1b2c3d4e5f60718293a4b5c6d7e8f90:0-8;display-name=S :s!s@host PRIVMSG #example :lturkiH6f nice";process(0,&j,subEmote);
 assert(received.emotes==1&&received.emote[0][0]==0&&received.emote[0][1]==9&&!strcmp(emoteCache[received.emote[0][2]].id,"emotesv2_a1b2c3d4e5f60718293a4b5c6d7e8f90"));
 char shared[]="@display-name=S;msg-id=sharedchatnotice;source-msg-id=sub;msg-param-sub-plan=1000 :tmi.twitch.tv USERNOTICE #example";process(0,&j,shared);assert(received.kind==2);
 char raid[]="@display-name=R;msg-id=raid;msg-param-viewerCount=25 :tmi.twitch.tv USERNOTICE #example";process(0,&j,raid);assert(received.kind==5);
 char other[]="@display-name=R;msg-id=announcement :tmi.twitch.tv USERNOTICE #example :hi";received.kind=-1;process(0,&j,other);assert(received.kind==-1);
 char sample[]="@display-name=P;msg-id=sub;x-sample=1 :tmi.twitch.tv USERNOTICE #example";process(0,&j,sample);assert(received.sample==1&&received.kind==2);
 char documented[]="@badge-info=;badges=staff/1,broadcaster/1,turbo/1;color=#008000;display-name=ronni;emotes=;id=db25007f-7a18-43eb-9379-80131e44d633;login=ronni;mod=0;msg-id=resub;msg-param-cumulative-months=6;msg-param-streak-months=2;msg-param-should-share-streak=1;msg-param-sub-plan=Prime;msg-param-sub-plan-name=Prime;room-id=12345678;subscriber=1;system-msg=ronni\\shas\\ssubscribed\\sfor\\s6\\smonths!;tmi-sent-ts=1507246572675;turbo=1;user-id=87654321;user-type=staff :tmi.twitch.tv USERNOTICE #dallas :Great stream -- keep it up!";
 process(0,&j,documented);assert(received.kind==2&&received.roles==1&&!memcmp(received.name,L"ronni",10));
 puts("Twitch roles, emotes, shared chat, raids and documented resub checks passed"); char don[]="42[\"event\",{\"type\":\"donation\",\"message\":[{\"id\":96164121,\"name\":\"Fahad\",\"amount\":\"13.37\",\"formatted_amount\":\"$13.37\",\"message\":\"\\u0628\\u0627\\u0644\\u062a\\u0648\\u0641\\u064a\\u0642\",\"currency\":\"USD\",\"from\":\"Fahad\",\"_id\":\"a1\"}],\"event_id\":\"e1\"}]";
 received.kind=-1;assert(slPacket(don,1));assert(received.kind==6&&!memcmp(received.name,L"Fahad",10));
 {const W*want=L"تبرع بـ $13.37 — بالتوفيق";int n=0;while(want[n])n++;assert(!memcmp(received.body,want,(n+1)*2));}
 received.kind=-1;char again[]="42[\"event\",{\"type\":\"donation\",\"message\":[{\"name\":\"Fahad\",\"formatted_amount\":\"$13.37\"}],\"event_id\":\"e1\"}]";slPacket(again,1);assert(received.kind==-1);
 char fol[]="42[\"event\",{\"type\":\"follow\",\"message\":[{\"created_at\":\"2026-12-08 10:00:00\",\"id\":\"1\",\"name\":\"newfan\",\"_id\":\"x\",\"priority\":10}],\"for\":\"twitch_account\",\"event_id\":\"e2\"}]";
 slPacket(fol,1);assert(received.kind==1&&!memcmp(received.name,L"newfan",12)&&!memcmp(received.body,L"تابع القناة",12));
 char yt[]="42[\"event\",{\"type\":\"follow\",\"message\":[{\"name\":\"ytfan\"}],\"for\":\"youtube_account\",\"event_id\":\"e3\"}]";received.kind=-1;slPacket(yt,1);assert(received.kind==1&&!memcmp(received.name,L"ytfan",12));
 received.kind=-1;char slsub[]="42[\"event\",{\"type\":\"subscription\",\"message\":[{\"name\":\"s\"}],\"for\":\"twitch_account\",\"event_id\":\"e4\"}]";slPacket(slsub,1);assert(received.kind==-1);
 char two[]="42[\"event\",{\"type\":\"follow\",\"for\":\"twitch_account\",\"message\":[{\"name\":\"a\"},{\"name\":\"bb\"}],\"event_id\":\"e5\"}]";slPacket(two,1);assert(received.kind==1&&!memcmp(received.name,L"bb",6));
 char ok[]="40";slPacket(ok,7);assert(slState==1);char bad[]="44{\"message\":\"Invalid token\"}";assert(!slPacket(bad,7)&&slError);
 puts("Streamlabs follow and donation checks passed"); char seFollow[]="{\"id\":\"1\",\"ts\":\"x\",\"type\":\"message\",\"topic\":\"channel.activities\",\"room\":\"603abc123\",\"data\":{\"_id\":\"a1\",\"channel\":\"603abc123\",\"type\":\"follow\",\"provider\":\"twitch\",\"data\":{\"username\":\"jtv\",\"displayName\":\"JTV\",\"providerId\":\"14027\"},\"activityId\":\"z1\"}}";
 received.kind=-1;assert(sePacket(seFollow,1));assert(received.kind==1&&!memcmp(received.name,L"JTV",8));
 received.kind=-1;sePacket(seFollow,1);assert(received.kind==-1);
 char seTip[]="{\"type\":\"message\",\"topic\":\"channel.activities\",\"data\":{\"_id\":\"t1\",\"type\":\"tip\",\"provider\":\"twitch\",\"data\":{\"username\":\"fahad\",\"amount\":5,\"currency\":\"USD\",\"message\":\"go\"}}}";
 sePacket(seTip,1);assert(received.kind==6&&!memcmp(received.name,L"fahad",12));{const W*want=L"تبرع بـ 5 USD — go";int n=0;while(want[n])n++;assert(!memcmp(received.body,want,(n+1)*2));}
 char seOk[]="{\"id\":\"2\",\"type\":\"response\",\"nonce\":\"cornerchat\",\"data\":{\"message\":\"successfully subscribed\"}}";slState=-1;assert(sePacket(seOk,3)&&slState==1);
 char seBad[]="{\"id\":\"3\",\"type\":\"response\",\"nonce\":\"cornerchat\",\"error\":\"err_unauthorized\",\"data\":{\"message\":\"bad token\"}}";slError=0;assert(!sePacket(seBad,3)&&slError);
 W jwt[]=L"eyJhbGciOiJIUzI1NiJ9.eyJjaGFubmVsIjoiNjAzYWJjMTIzIiwicm9sZSI6Im93bmVyIn0.sig";char seRoom[64];assert(jwtChannel(jwt,seRoom,64)&&!strcmp(seRoom,"603abc123"));
 puts("StreamElements follow, tip, token and duplicate checks passed"); char seReal[]="{\"id\":\"11111111-1111-1111-1111-111111111111\",\"ts\":\"2026-12-09T10:36:26.392Z\",\"type\":\"message\",\"topic\":\"channel.activities\",\"room\":\"000000000000000000000001\",\"data\":{\"type\":\"follow\",\"provider\":\"twitch\",\"channel\":\"000000000000000000000001\",\"flagged\":false,\"createdAt\":\"2026-12-09T10:36:26.376Z\",\"data\":{\"username\":\"examplefollower\",\"displayName\":\"examplefollower\",\"providerId\":\"123456789\",\"quantity\":0,\"avatar\":\"https://static-cdn.jtvnw.net/user-default-pictures-uv/00000000-0000-0000-0000-000000000000-profile_image-300x300.png\"},\"_id\":\"6b192f2abb8cd038b2f20add\",\"expiresAt\":\"2027-11-10T10:36:26.380Z\",\"updatedAt\":\"2026-12-09T10:36:26.376Z\",\"activityId\":\"6b192f2abb8cd038b2f20add\",\"sessionEventsCount\":6}}";received.kind=-1;assert(sePacket(seReal,1));assert(received.kind==1&&!memcmp(received.name,L"examplefollower",18));
 puts("StreamElements real follow from the log passed"); lang=1;char en[]="@display-name=T;msg-id=resub;msg-param-cumulative-months=4 :tmi.twitch.tv USERNOTICE #example";process(0,&j,en);
 {const W*want=L"resubscribed · month 4";int n=0;while(want[n])n++;assert(received.kind==2&&!memcmp(received.body,want,(n+1)*2));}lang=0;
 puts("English event text checks passed");}
