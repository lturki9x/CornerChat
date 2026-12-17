#include "icons.h"
typedef struct {int x,y;} Point;
typedef struct {D size;int width,height;unsigned short planes,depth;D compression,bytes;int xppm,yppm;D used,important;} BitmapInfo;
extern H CreateCompatibleDC(H),CreateDIBSection(H,const BitmapInfo*,D,void**,H,D),AddFontMemResourceEx(void*,D,void*,D*);
extern B GetWindowRect(H,Rect*),GdiFlush(void),UpdateLayeredWindow(H,H,Point*,Point*,H,Point*,D,const unsigned char*,D);
extern H MonitorFromWindow(H,D);
typedef struct {D size;Rect screen,work;D flags;} Monitor;
extern B GetMonitorInfoW(H,Monitor*);
extern const unsigned char inter_start[] __attribute__((visibility("hidden")));
extern const unsigned char inter_end[] __attribute__((visibility("hidden")));
static H offscreen,bitmap,previousBitmap,boldFont,limitBox;
static D*pixels;
static int capacityHeight;
static int minI(int a,int b){return a<b?a:b;}
static int maxI(int a,int b){return a>b?a:b;}
static int surface(int h){
 if(!offscreen)offscreen=CreateCompatibleDC(0);
 if(!offscreen)return 0;
 if(capacityHeight>=h&&pixels)return 1;
 BitmapInfo info={sizeof(BitmapInfo),ow,-h,1,32,0,0,0,0,0,0};
 D*data=0;H next=CreateDIBSection(offscreen,&info,0,(void**)&data,0,0);if(!next)return 0;
 H old=SelectObject(offscreen,next);if(bitmap)DeleteObject(old);else previousBitmap=old;
 bitmap=next;pixels=data;capacityHeight=h;SetBkMode(offscreen,1);SetTextColor(offscreen,0xffffff);return 1;
}
#include "typography.h"
// Event rows: a tinted rounded card with a colored edge behind the text.
// kind 6 is a donation; 7 is a message that mentions the streamer.
static D eventColor(int kind){return kind==8?0xd8c0a8:kind==9?0x6a6aff:kind==1?0x6d4fff:kind==2?0xff70a9:kind==3?0x552cfe:kind==4?0x80de4a:kind==5?0x24bffb:kind==6?0x99d334:0xfaa560;}
static D eventTint(int kind){return kind==8?0x2a2018:kind==9?0x16162e:kind==1?0x1c1628:kind==2?0x341821:kind==3?0x20142e:kind==4?0x1b2812:kind==5?0x0e222c:kind==6?0x202a0e:0x301c10;}
static void card(D edge,D tint,int edgeWidth,int top,int h,int height){
 int left=3,right=ow-3,radius=7;
 for(int y=maxI(0,top);y<minI(height,top+h);y++)for(int x=left;x<right;x++){
  int dy=y<top+radius?top+radius-y:y>=top+h-radius?y-(top+h-radius-1):0,dx=x<left+radius?left+radius-x:x>=right-radius?x-(right-radius-1):0;
  if(dx&&dy&&dx*dx+dy*dy>radius*radius)continue;
  D*p=pixels+y*ow+x;*p=x<left+edgeWidth?inkPixel(255,edge):behind(*p,tint,235);}
}
// Twitch role marks drawn as small rounded squares: 1 broadcaster, 2 moderator, 4 VIP, 8 subscriber.
static int roleShape(int role,float u,float v){
 const float r=0.24f;float cx=u<r?r-u:u>1-r?u-(1-r):0,cy=v<r?r-v:v>1-r?v-(1-r):0;
 if(cx*cx+cy*cy>r*r)return 0;
 float x=u-0.5f,y=v-0.5f,ax=x<0?-x:x,ay=y<0?-y:y;int g;
 if(role==1)g=x>-0.19f&&x<0.25f&&ay<(0.25f-x)*0.62f;
 else if(role==2){float d=x+y,t=x-y,tt=t+0.24f;if(d<0)d=-d;if(tt<0)tt=-tt;g=(d<0.1f&&t>-0.5f&&t<0.6f)||(tt<0.07f&&d<0.25f);}
 else if(role==4)g=ax+ay<0.3f;
 else g=(ax+ay<0.36f&&ax*ay<0.009f)||ax+ay<0.15f;
 return g?2:1;}
static void roleIcon(int role,int x0,int y0,int s,int height){
 D bg=role==1?0x1619e9:role==2?0x03ad00:role==4?0xb905e0:0xff4691;
 for(int py=0;py<s;py++){int yy=y0+py;if(yy<0||yy>=height)continue;
  for(int px=0;px<s;px++){int xx=x0+px;if(xx<0||xx>=ow)continue;int nb=0,ng=0;
   for(int j=0;j<4;j++)for(int i=0;i<4;i++){int k=roleShape(role,(px+(i+0.5f)/4)/s,(py+(j+0.5f)/4)/s);if(k==1)nb++;else if(k==2)ng++;}
   if(!nb&&!ng)continue;unsigned a=(nb+ng)*255/16;
   unsigned rr=((bg&255)*nb+255*ng)/16,gg=(((bg>>8)&255)*nb+255*ng)/16,bb=(((bg>>16)&255)*nb+255*ng)/16;
   pixels[yy*ow+xx]=(a<<24)|(rr<<16)|(gg<<8)|bb;}}
}
static int roleCount(int roles){int n=0;for(int b=1;b<=8;b<<=1)if(roles&b)n++;return n;}
// Paints a downloaded emote scaled into (x,y,w,h), over what is already there.
static void paintEmote(const Emote*e,int x0,int y0,int w,int h,int height){
 const D*src=emoteFrame(e);
 for(int py=0;py<h;py++){int yy=y0+py;if(yy<0||yy>=height)continue;int sy0=py*e->h/h,sy1=maxI(sy0+1,(py+1)*e->h/h);
  for(int px=0;px<w;px++){int xx=x0+px;if(xx<0||xx>=ow)continue;int sx0=px*e->w/w,sx1=maxI(sx0+1,(px+1)*e->w/w);
   unsigned a=0,rr=0,gg=0,bb=0,n=0;
   for(int sy=sy0;sy<sy1;sy++)for(int sx=sx0;sx<sx1;sx++){D c=src[sy*e->w+sx];a+=c>>24;rr+=(c>>16)&255;gg+=(c>>8)&255;bb+=c&255;n++;}
   a/=n;rr/=n;gg/=n;bb/=n;if(!a)continue;D*p=pixels+yy*ow+xx;D d=*p;unsigned keep=255-a;
   unsigned da=(d>>24)*keep/255+a,dr=((d>>16)&255)*keep/255+rr,dg=((d>>8)&255)*keep/255+gg,db=(d&255)*keep/255+bb;
   *p=(minI(da,255)<<24)|(minI(dr,255)<<16)|(minI(dg,255)<<8)|minI(db,255);}}
}
// Message text with emote pictures, laid out word by word (right to left for Arabic text).
static int textWidth(W*str){SelectObject(maskDC,font);Rect r={0,0,0,0};DrawTextW(maskDC,str,-1,&r,0xc20);return (r.r+scale-1)/scale;}
static int flowBody(Line*l,int x0,int top,int width,int paint,int height){
 int lineH=chatSize*3/2,emH=chatSize*7/5,bodyLen=0;while(l->body[bodyLen])bodyLen++;
 int rtl=0;for(int i=0,e=0;i<bodyLen;i++){if(e<l->emotes&&i==l->emote[e][0]){i=l->emote[e][1]-1;e++;continue;}
  int c=l->body[i];if((c>=0x590&&c<0x900)||(c>=0xfb1d&&c<0xff00)){rtl=1;break;}if((c>='a'&&c<='z')||(c>='A'&&c<='Z'))break;}
 int cx=0,line=0,i=0,e=0;W word[130];
 while(i<bodyLen){int s=i,end,emote=-1;
  if(e<l->emotes&&l->emote[e][0]==i){emote=e;end=l->emote[e][1];e++;}
  else{int stop=e<l->emotes?l->emote[e][0]:bodyLen;end=i;while(end<stop&&l->body[end]!=' '&&end-s<120)end++;while(end<stop&&l->body[end]==' '&&end-s<126)end++;}
  if(end<=i)end=i+1;i=end;
  int n=0;for(int k=s;k<end&&n<128;k++)word[n++]=l->body[k];word[n]=0;
  const Emote*pic=emote>=0&&emoteCache[l->emote[emote][2]].state==2?&emoteCache[l->emote[emote][2]]:0;
  int w=pic?emH*pic->w/pic->h+3:textWidth(word);
  if(cx>0&&cx+w>width){line++;cx=0;if(!pic){int blank=1;for(int k=0;k<n;k++)if(word[k]!=' ')blank=0;if(blank)continue;}}
  if(paint){int x=rtl?x0+width-cx-w:x0+cx,y=top+line*lineH;
   if(pic)paintEmote(pic,x+(rtl?2:1),y+(lineH-emH)/2,w-3,emH,height);
   else paintText(word,font,(Rect){x,y,x+w+2,y+lineH},0x20,messageColor,height);}
  cx+=w;}
 return (line+1)*lineH;}
static int counterText(W*out){
 int n=0;
 for(int k=1;k<=6;k++){if(!tally[k])continue;if(n){const W*dot=L" · ";while(*dot)out[n++]=*dot++;}
  const W*label=k==1?tr(L"فولو ",L"Follows "):k==2?tr(L"اشتراكات ",L"Subs "):k==3?tr(L"هدايا ",L"Gifts "):k==4?tr(L"بتس ",L"Bits "):k==5?tr(L"ريد ",L"Raids "):tr(L"تبرعات ",L"Donations ");while(*label)out[n++]=*label++;
  W num[12];int j=11;num[j]=0;int v=tally[k];do{num[--j]='0'+v%10;v/=10;}while(v);while(num[j])out[n++]=num[j++];}
 out[n]=0;return n;}
static I draw(H h){
 Paint ps;BeginPaint(h,&ps);EndPaint(h,&ps);if(!h||!ow||!surface(1)||!maskSpace(1))return 0;
 Rect wr;GetWindowRect(h,&wr);Monitor mon={sizeof(Monitor)};
 if(!GetMonitorInfoW(MonitorFromWindow(h,2),&mon))SystemParametersInfoW(48,0,&mon.work,0);
 int room=maxI(24,mon.work.b-mon.work.y-8),height=editing?85:20;
 if(histOpen)room=minI(room,histHeight);
 int side=(chatSize*20+9)/18,labelX=12+side;
 W summary[160],live[80],title[120],obsLine[160];int lineH=chatSize*3/2+8,show=count||editing||histOpen;
 int hasObs=show&&obsText(obsLine),hasLive=show&&liveText(live),hasSum=show&&counterOn&&counterText(summary),hasTitle=0;
 if(histOpen){int n=0;const W*a=tr(L"سجل الشات · ",L"Chat history · ");while(*a)title[n++]=*a++;
  if(histScroll){W num[12];int j=11,v=histScroll;num[j]=0;do{num[--j]='0'+v%10;v/=10;}while(v);while(num[j])title[n++]=num[j++];a=tr(L" رسالة أحدث تحت",L" newer messages below");}
  else a=tr(L"مرّر بالعجلة أو بالشريط",L"Scroll with the wheel or the bar");
  while(*a)title[n++]=*a++;title[n]=0;hasTitle=1;}
 int header=hasObs||hasLive||hasSum||hasTitle?(hasObs+hasLive+hasSum+hasTitle)*lineH+4:0;
 // newest first; in the history view only as many as fit on the screen
 int n=histOpen?histCount-histScroll:count,shown=0;Line*list[64];
 int total=10+header,widths[64],heights[64],starts_[64],bar=histOpen?18:0;
 for(int i=n-1;i>=0&&shown<64;i--){Line*l=histOpen?histAt(i):rows+i;int pad=l->kind||l->mention?6:0,roleW=roleCount(l->roles)*(side+3),w=nameWidth(l);
  int x=labelX+pad+roleW+w+6,hgt=(l->emotes?flowBody(l,x,0,ow-6-pad-bar-x,0,0):bodyHeight(l,x+bar))+2*pad;
  if(histOpen&&shown&&total+hgt+4>room)break;
  list[shown]=l;widths[shown]=w;starts_[shown]=x;heights[shown]=hgt;total+=hgt+4;shown++;}
 if(histOpen)height=room;
 height=minI(room,maxI(height,total));if(!surface(height))return 0;
 GdiFlush();for(int i=0;i<ow*height;i++)pixels[i]=0;
 int y=height-5;
 for(int i=0;i<shown&&y>header;i++){Line*l=list[i];y-=heights[i];int pad=l->kind||l->mention?6:0,ty=y+pad,th=heights[i]-2*pad;
 int rx=labelX+pad,iconY=ty+maxI(0,(chatSize*5/4-side)/2);
 for(int b=1;b<=8;b<<=1)if(l->roles&b){roleIcon(b,rx,iconY,side,height);rx+=side+3;}
 int x=rx+widths[i];Rect label={rx,ty,x,ty+th};W user[94];int j=0;while(l->name[j]&&j<89){user[j]=l->name[j];j++;}if(!l->kind)user[j++]=':';user[j]=0;
 paintText(user,boldFont,label,0x8020,l->kind?eventColor(l->kind):nameColor,height);
 if(l->emotes)flowBody(l,starts_[i],ty,ow-6-pad-bar-starts_[i],1,height);
 else{Rect body={starts_[i],ty,ow-6-pad-bar,ty+th};paintText(l->body,font,body,0x10,messageColor,height);}
 if(l->platform>=1&&l->platform<=3)for(int sy=0;sy<side;sy++){int yy=iconY+sy;if(yy>=0&&yy<height)for(int sx=0;sx<side;sx++)pixels[yy*ow+6+pad+sx]=badges[l->platform-1][badgeOffset[(chatSize-12)/2]+sy*side+sx];}
 if(l->kind)card(eventColor(l->kind),eventTint(l->kind),3,y,heights[i],height);
 else if(l->mention)card(eventColor(7),eventTint(7),3,y,heights[i],height);
 y-=4;}
 // anything that ran above the header is hidden under it
 for(int i=0;i<ow*minI(header,height);i++)pixels[i]=0;
 // Arabic header lines are laid out right to left, so "2 مشاهد · 0:27:46" keeps the number next to its word.
 if(header){int hy=4;
  if(hasObs){Rect r={12,hy,ow-12,hy+lineH-2};int warn=GetTickCount()-obsWarnAt<15000&&obsLive;paintText(obsLine,font,r,0x25|(lang?0:0x20000),warn?0x6a6aff:0xe1e1e1,height);
   if(obsLive){int d=maxI(3,chatSize/4),cy=hy+(lineH-2)/2,cx=16+d;
    for(int py=-d;py<=d;py++)for(int px=-d;px<=d;px++){int yy=cy+py;if(yy>=0&&yy<height&&px*px+py*py<=d*d)pixels[yy*ow+cx+px]=inkPixel(255,0x3c3ceb);}}
   hy+=lineH;}
  if(hasLive){Rect r={12,hy,ow-12,hy+lineH-2};paintText(live,font,r,0x25|(lang?0:0x20000),0xe1e1e1,height);
   int d=maxI(3,chatSize/4),cy=hy+(lineH-2)/2,cx=16+d;
   for(int py=-d;py<=d;py++)for(int px=-d;px<=d;px++){int yy=cy+py;if(yy>=0&&yy<height&&px*px+py*py<=d*d)pixels[yy*ow+cx+px]=inkPixel(255,0x3c3ceb);}
   hy+=lineH;}
  if(hasSum){Rect r={12,hy,ow-12,hy+lineH-2};paintText(summary,font,r,0x25|(lang?0:0x20000),0xe1e1e1,height);hy+=lineH;}
  if(hasTitle){Rect r={12,hy,ow-12,hy+lineH-2};paintText(title,font,r,0x25|(lang?0:0x20000),0xbdbdbd,height);}
  card(0x3a3a3a,0x202020,0,2,header-2,height);}
 unsigned backgroundAlpha=count||histOpen?backPct*255/100:0;D fill=backgroundColor;
 if(histOpen&&backgroundAlpha<215){fill=backPct?backgroundColor:0x121212;backgroundAlpha=215;}
 if(editing&&!backgroundAlpha){fill=0x34291e;backgroundAlpha=155;}
 if(backgroundAlpha)for(int i=0;i<ow*height;i++)pixels[i]=behind(pixels[i],fill,backgroundAlpha);
 // History view: a scroll bar on the right; top = oldest messages, bottom = newest.
 if(histOpen){histShown=shown;histTrackTop=header+6;histTrackH=maxI(40,height-histTrackTop-8);
  int most=maxI(1,histCount-shown);histThumbH=histCount>shown?maxI(28,histTrackH*shown/maxI(1,histCount)):histTrackH;
  int thumbTop=histTrackTop+(histTrackH-histThumbH)*(most-minI(histScroll,most))/most;
  for(int yy=histTrackTop;yy<histTrackTop+histTrackH&&yy<height;yy++)for(int xx=ow-13;xx<ow-5;xx++){
   int inThumb=yy>=thumbTop&&yy<thumbTop+histThumbH,rr=4,cy=inThumb?(yy<thumbTop+rr?thumbTop+rr-yy:yy>=thumbTop+histThumbH-rr?yy-(thumbTop+histThumbH-rr-1):0):(yy<histTrackTop+rr?histTrackTop+rr-yy:yy>=histTrackTop+histTrackH-rr?yy-(histTrackTop+histTrackH-rr-1):0);
   int cx=xx<ow-13+rr?ow-13+rr-xx:xx>=ow-5-rr?xx-(ow-5-rr-1):0;if(cx&&cy&&cx*cx+cy*cy>rr*rr)continue;
   pixels[yy*ow+xx]=inkPixel(255,inThumb?(histDrag?0xdcdcdc:0xa0a0a0):0x2e2e2e);}}
 int top=corner<2?maxI(mon.work.y,minI(mon.work.b-height,wr.y)):maxI(mon.work.y,minI(mon.work.b-height,wr.b-height));
 Point dest={wr.x,top},size={ow,height},origin={0,0};
 unsigned char blend[4]={0,0,(unsigned char)opacity,1};UpdateLayeredWindow(h,0,&dest,&size,offscreen,&origin,0,blend,2);return 0;
}
static void changeLimit(int v){
 if(v<1||v>20)return;
 limit=v;while(count>limit){for(int i=1;i<count;i++)rows[i-1]=rows[i];count--;}
 W value[4];int i=0;if(v>=10)value[i++]='0'+v/10;value[i++]='0'+v%10;value[i]=0;
 if(ini[0])WritePrivateProfileStringW(L"display",L"messages",value,ini);
 InvalidateRect(overlay,0,0);
}
