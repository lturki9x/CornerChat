// Settings window uses standard input controls and custom-drawn action buttons.
extern H CreatePen(int,int,D);
extern B RoundRect(H,int,int,int,int,int,int),DrawFocusRect(H,const Rect*);
extern int GetDlgCtrlID(H);
extern D SetBkColor(H,D);
typedef struct {D kind,id,item,action,state;H hwnd,dc;Rect box;U data;} DrawItem;
extern H LoadImageW(H,const W*,D,int,int,D);
extern B DrawIconEx(H,int,int,H,int,int,D,H,D);
extern int GetSystemMetrics(int);
static H brandIcon,smallIcon,largeIcon;
static H pageBrush,cardBrush,textBoxBrush,headingFont,sectionFont,smallFont;
static D rgb(int r,int g,int b){return (D)r|((D)g<<8)|((D)b<<16);}
// Settings window themes: 0 dark, 1 pink, 2 blue, 3 black and gold.
static int uiTheme;
enum {C_PAGE,C_RAIL,C_CARD,C_EDGE,C_FIELD,C_FIELDEDGE,C_ACCENT,C_ACCENTPRESS,C_ACCENTTEXT,C_NAVON,C_BTN,C_BTNPRESS,C_BTNEDGE,C_TEXT,C_MUTED,C_TOGGLEOFF,C_HINT,C_TITLEEDGE,C_COUNT};
static D themeColor(int c){
 static const unsigned char palette[4][C_COUNT][3]={
  {{14,14,14},{18,18,18},{25,25,25},{48,48,48},{37,37,37},{58,58,58},{242,242,242},{214,214,214},{22,22,22},{39,39,39},{34,34,34},{52,52,52},{54,54,54},{245,245,245},{170,170,170},{150,150,150},{181,183,201},{52,54,67}},
  {{26,12,21},{20,9,16},{42,20,34},{84,40,66},{56,27,45},{112,56,90},{255,150,200},{235,120,178},{52,10,34},{70,30,55},{54,26,44},{80,38,64},{104,52,84},{255,236,246},{222,164,196},{196,140,172},{236,180,210},{110,50,86}},
  {{9,15,28},{7,11,22},{16,27,48},{36,58,98},{22,38,68},{50,82,138},{110,175,255},{80,150,240},{6,20,46},{28,48,88},{24,42,76},{38,64,110},{50,82,138},{234,242,255},{150,176,218},{130,156,200},{170,196,235},{40,66,112}},
  {{10,9,7},{6,6,5},{20,18,14},{70,58,30},{30,27,20},{96,80,40},{212,175,55},{184,148,40},{20,15,4},{40,34,20},{28,25,19},{44,39,28},{90,75,38},{245,236,210},{190,170,120},{160,142,100},{210,190,140},{90,74,36}}};
 int t=uiTheme>=0&&uiTheme<4?uiTheme:0;return rgb(palette[t][c][0],palette[t][c][1],palette[t][c][2]);}
static void rounded(H dc,Rect r,int radius,D bg,D border){
 H brush=CreateSolidBrush(bg),pen=CreatePen(0,1,border);
 H oldBrush=SelectObject(dc,brush),oldPen=SelectObject(dc,pen);
 RoundRect(dc,r.x,r.y,r.r,r.b,radius,radius);
 SelectObject(dc,oldPen);SelectObject(dc,oldBrush);DeleteObject(pen);DeleteObject(brush);
}
static void caption(H dc,const W*str,Rect r,H face,D color,D flags){
 if(lang&&(flags&2))flags&=~2u;H old=SelectObject(dc,face);SetBkMode(dc,1);SetTextColor(dc,color);
 DrawTextW(dc,(W*)str,-1,&r,flags|0x800);SelectObject(dc,old);
}
extern int DwmSetWindowAttribute(H,D,const void*,D),SetWindowTheme(H,const W*,const W*);
static void darkTitle(H hwnd){
 int on=1,round=2;D base=themeColor(C_PAGE),text=themeColor(C_TEXT),edge=themeColor(C_TITLEEDGE);
 if(DwmSetWindowAttribute(hwnd,20,&on,4)<0)DwmSetWindowAttribute(hwnd,19,&on,4);
 DwmSetWindowAttribute(hwnd,35,&base,4);DwmSetWindowAttribute(hwnd,36,&text,4);
 DwmSetWindowAttribute(hwnd,34,&edge,4);DwmSetWindowAttribute(hwnd,33,&round,4);
}
extern int StretchDIBits(H,int,int,int,int,int,int,int,int,const void*,const BitmapInfo*,D,D);
static H pageControls[6][24],railBrush,heroFont;
static int pageCount[6],currentPage,buildingPage=-1;
static void showPage(int page){
 currentPage=page;
 for(int group=0;group<6;group++)for(int i=0;i<pageCount[group];i++)
 ShowWindow(pageControls[group][i],group==page?4:0);
 InvalidateRect(panel,0,1);
}
static I panelPaint(H hwnd){
 Paint ps;H dc=BeginPaint(hwnd,&ps);Rect all;GetClientRect(hwnd,&all);FillRect(dc,&all,pageBrush);
 Rect rail={0,0,185,all.b};FillRect(dc,&rail,railBrush);
 Rect line={184,0,185,all.b};FillRect(dc,&line,textBoxBrush);
 if(brandIcon)DrawIconEx(dc,21,34,brandIcon,39,39,0,0,3);
 caption(dc,L"CornerChat",(Rect){68,30,180,58},sectionFont,themeColor(C_TEXT),0x24);
 caption(dc,L"discord: tu8",(Rect){68,56,180,80},smallFont,themeColor(C_MUTED),0x24);
 D white=themeColor(C_TEXT),muted=themeColor(C_MUTED),card=themeColor(C_CARD),edge=themeColor(C_EDGE),field=themeColor(C_FIELD),fieldEdge=themeColor(C_FIELDEDGE);
 caption(dc,currentPage==5?L"OBS":currentPage==4?tr(L"المظهر واللغة",L"Theme & language"):currentPage==3?tr(L"الاختصارات",L"Shortcuts"):currentPage==2?tr(L"التنبيهات والفلاتر",L"Alerts & filters"):currentPage?tr(L"مظهر الشات",L"Chat look"):tr(L"قنوات البث",L"Channels"),(Rect){218,65,520,126},heroFont,white,0x24);
 caption(dc,currentPage==5?tr(L"تحكم في البث والتسجيل والمشاهد بدون ما تطلع من اللعبة",L"Control streaming, recording and scenes without leaving your game"):currentPage==4?tr(L"ألوان البرنامج ولغته",L"App colors and language"):currentPage==3?tr(L"اضغط على اختصار، وبعدها اضغط الأزرار الجديدة",L"Click a shortcut, then press the new keys"):currentPage==2?tr(L"وش يطلع في الشات ووين يطلع",L"What shows in chat and where"):currentPage?tr(L"الألوان والحجم والشفافية",L"Colors, size and opacity"):tr(L"اختر المنصة واكتب اسم قناتك",L"Pick a platform and type your channel"),(Rect){220,128,520,162},uiFont,muted,0x24);
 if(currentPage==5){
 rounded(dc,(Rect){212,186,865,322},18,card,edge);
 caption(dc,tr(L"الاتصال بـ OBS",L"OBS connection"),(Rect){235,196,839,226},sectionFont,white,0x26);
 rounded(dc,(Rect){231,236,585,270},14,field,fieldEdge);
 caption(dc,tr(L"في OBS: Tools ← WebSocket Server Settings ← فعّل Enable WebSocket server وEnable Authentication ← Generate Password ← انسخه هنا",L"In OBS: Tools → WebSocket Server Settings → turn on Enable WebSocket server and Enable Authentication → Generate Password → paste it here"),(Rect){231,276,850,316},smallFont,muted,0x12);
 rounded(dc,(Rect){212,332,865,430},18,card,edge);
 caption(dc,tr(L"البث والتسجيل والمايك",L"Stream, recording and mic"),(Rect){235,338,839,366},sectionFont,white,0x26);
 rounded(dc,(Rect){212,440,598,546},18,card,edge);
 caption(dc,tr(L"المشهد",L"Scene"),(Rect){235,446,575,476},sectionFont,white,0x26);
 }else if(currentPage==4){
 rounded(dc,(Rect){212,186,865,290},18,card,edge);
 caption(dc,tr(L"الثيم",L"Theme"),(Rect){235,194,839,224},sectionFont,white,0x26);
 rounded(dc,(Rect){212,300,865,396},18,card,edge);
 caption(dc,tr(L"اللغة",L"Language"),(Rect){235,306,839,336},sectionFont,white,0x26);
 caption(dc,tr(L"تغيير اللغة يعيد تشغيل البرنامج، والاتصالات ترجع لحالها",L"Changing the language restarts the app; connections come back on their own"),(Rect){220,400,860,424},smallFont,muted,0x24);
 rounded(dc,(Rect){212,430,865,500},18,card,edge);
 caption(dc,tr(L"وضع الأداء",L"Performance mode"),lang?(Rect){235,448,424,482}:(Rect){600,448,839,482},sectionFont,white,0x26);
 }else if(currentPage==3){
 rounded(dc,(Rect){212,186,865,504},18,card,edge);
 caption(dc,tr(L"Esc يلغي التغيير · Backspace يشيل الاختصار",L"Esc cancels · Backspace removes the shortcut"),(Rect){220,512,590,540},smallFont,muted,0x24);
 }else if(currentPage==2){
 rounded(dc,(Rect){212,186,865,292},18,card,edge);
 caption(dc,tr(L"التنبيهات",L"Alerts"),(Rect){235,194,839,224},sectionFont,white,0x26);
 rounded(dc,(Rect){212,302,865,430},18,card,edge);
 caption(dc,tr(L"الفلاتر",L"Filters"),(Rect){235,308,839,338},sectionFont,white,0x26);
 rounded(dc,(Rect){231,346,690,380},14,field,fieldEdge);
 rounded(dc,(Rect){231,388,690,422},14,field,fieldEdge);
 rounded(dc,(Rect){212,440,590,574},18,card,edge);
 caption(dc,tr(L"مكان الشات ومدة الرسائل",L"Chat position and message time"),(Rect){235,446,570,476},sectionFont,white,0x26);
 }else if(!currentPage){
 for(int i=0;i<3;i++){int y=196+i*100;rounded(dc,(Rect){212,y,865,y+91},18,card,edge);
 rounded(dc,(Rect){231,y+41,585,y+75},14,field,fieldEdge);}
 rounded(dc,(Rect){212,496,590,584},18,card,edge);
 rounded(dc,(Rect){231,534,470,568},14,field,fieldEdge);
 }else{
 rounded(dc,(Rect){212,196,865,322},18,card,edge);
 caption(dc,tr(L"ألوان الشات",L"Chat colors"),(Rect){235,209,839,241},sectionFont,white,0x26);
 rounded(dc,(Rect){212,337,865,487},18,card,edge);
 caption(dc,tr(L"عرض الرسائل",L"Messages"),(Rect){235,350,839,381},sectionFont,white,0x26);
}
 EndPaint(hwnd,&ps);return 0;
}
// Re-colors the settings window after the theme changes.
extern B RedrawWindow(H,const Rect*,H,D);
static void applyTheme(void){
 if(pageBrush)DeleteObject(pageBrush);if(cardBrush)DeleteObject(cardBrush);if(textBoxBrush)DeleteObject(textBoxBrush);if(railBrush)DeleteObject(railBrush);
 pageBrush=CreateSolidBrush(themeColor(C_PAGE));cardBrush=CreateSolidBrush(themeColor(C_CARD));textBoxBrush=CreateSolidBrush(themeColor(C_FIELD));railBrush=CreateSolidBrush(themeColor(C_RAIL));
 if(panel){darkTitle(panel);RedrawWindow(panel,0,0,0x485);}}
static int toggleState(int id){return id==180?soundOn:id==187?counterOn:id==188?viewersOn:alertOn[id-180];}
static void flipToggle(int id){
 if(id==180){soundOn=!soundOn;iniPut(L"sound",soundOn);}
 else if(id==188){viewersOn=!viewersOn;iniPut(L"viewers",viewersOn);InvalidateRect(overlay,0,0);}
 else if(id==187){counterOn=!counterOn;iniPut(L"counter",counterOn);InvalidateRect(overlay,0,0);}
 else{W key[16];keyName(key,L"alert",id-180);alertOn[id-180]=!alertOn[id-180];iniPut(key,alertOn[id-180]);}
}
static I panelButton(DrawItem*d){
 if(d->kind==3){
  Rect r=d->box;int selected=(d->state&1)&&!(d->state&0x1000);
  H brush=selected?CreateSolidBrush(themeColor(C_NAVON)):textBoxBrush;
  FillRect(d->dc,&r,brush);if(selected)DeleteObject(brush);
  if(d->item!=(D)-1){W label[16]={0};SendMessageW(d->hwnd,0x148,d->item,(I)label);
   r.x+=6;caption(d->dc,label,r,uiFont,themeColor(C_TEXT),0x24);}
  return 1;
 }
 if(d->kind!=4)return 0;
 int id=d->id,main=id==104,connect=id==101||id==121||id==122||id==124||id==127;
 int nav=id>=170&&id<=175,active=nav&&id==170+currentPage,pressed=d->state&1;
 int capturing=id==600+captureIndex,pick=id==125||id==126,toggle=(id>=180&&id<=188)||pick,on=pick?id-125==slService:toggle&&toggleState(id),cornerBtn=(id>=190&&id<=193&&id-190==corner)||(id>=240&&id<=243&&id-240==uiTheme)||(id==245&&lang)||(id==246&&!lang)||(id==247&&saverMode)||(id==248&&!saverMode)||(id==263&&(obsLive||obsArmed))||(id==264&&obsRec)||(id==265&&obsMuted==1);
 D white=themeColor(C_ACCENT),border=themeColor(C_BTNEDGE);
 int light=main||connect||on||cornerBtn||capturing;
 D bg=light?(pressed?themeColor(C_ACCENTPRESS):white):nav?(active?themeColor(C_NAVON):themeColor(C_RAIL)):(pressed?themeColor(C_BTNPRESS):themeColor(C_BTN));
 Rect r=d->box;FillRect(d->dc,&r,nav||id==102||id==103||(id>=160&&id<=162)?railBrush:main?pageBrush:cardBrush);
 rounded(d->dc,r,14,bg,nav?bg:light?white:border);
 W label[80]={0};GetWindowTextW(d->hwnd,label,80);
 if(id==111||id==112||id==144){
 Rect dot={r.x+13,(r.b+r.y)/2-6,r.x+26,(r.b+r.y)/2+7};
 rounded(d->dc,dot,9,id==111?messageColor:id==112?nameColor:backgroundColor,rgb(150,165,174));r.x+=17;}
 caption(d->dc,label,r,connect||main?sectionFont:toggle?smallFont:uiFont,light?themeColor(C_ACCENTTEXT):toggle?themeColor(C_TOGGLEOFF):themeColor(C_TEXT),0x25);
 if(d->state&0x10){r.x+=4;r.y+=4;r.r-=4;r.b-=4;DrawFocusRect(d->dc,&r);}return 1;
}
// The "!" next to the performance mode: a small themed card that explains both modes. Any click or key closes it.
static H infoWin;
static I infoProc(H h,D m,U w,I l){
 if(m==15){Paint ps;H dc=BeginPaint(h,&ps);Rect all;GetClientRect(h,&all);H b=CreateSolidBrush(themeColor(C_PAGE));FillRect(dc,&all,b);DeleteObject(b);
  rounded(dc,(Rect){0,0,all.r,all.b},18,themeColor(C_CARD),themeColor(C_ACCENT));
  D white=themeColor(C_TEXT),muted=themeColor(C_MUTED),accent=themeColor(C_ACCENT);
  caption(dc,tr(L"وضع توفير الموارد",L"Resource saver"),(Rect){22,14,all.r-22,44},sectionFont,accent,0x26);
  caption(dc,tr(L"لما تخفي نافذة إدارة البث أو شات Twitch، تتقفل تماماً وترجّع الرام اللي كانت ماخذتها، ومحرّك المتصفح يتقفل بعد إذا ما فيه شي ثاني يحتاجه. فتحها مرة ثانية ياخذ ثانية أو ثانيتين زيادة. والإيموتات المتحركة تثبت على أول صورة.",
   L"When you hide the Stream Manager or Twitch chat window, it closes completely and gives back the RAM it was using. The browser engine closes too when nothing else needs it. Opening the window again takes a second or two longer. Animated emotes stay still."),(Rect){22,48,all.r-22,172},smallFont,white,0x12);
  caption(dc,tr(L"الوضع العادي",L"Normal"),(Rect){22,180,all.r-22,210},sectionFont,accent,0x26);
  caption(dc,tr(L"النوافذ تظل شغالة بالخلفية لما تخفيها، عشان تفتح على طول وتلقاها زي ما تركتها. كل نافذة مفتوحة تاخذ تقريباً 100 إلى 300 ميقا رام. مناسب للأجهزة اللي فيها 16 قيقا رام أو أكثر.",
   L"Windows keep running in the background when you hide them, so they open instantly, just as you left them. Each open window uses about 100 to 300 MB of RAM. Good for PCs with 16 GB of RAM or more."),(Rect){22,214,all.r-22,314},smallFont,white,0x12);
  caption(dc,tr(L"شات Kick وTikTok يشتغل بنفس الطريقة في الوضعين، لأن البرنامج يقرأ منه الرسائل.",L"Kick and TikTok chat work the same in both modes, because CornerChat reads messages from them."),(Rect){22,324,all.r-22,374},smallFont,muted,0x12);
  caption(dc,tr(L"اضغط في أي مكان للإغلاق",L"Click anywhere to close"),(Rect){22,378,all.r-22,404},smallFont,muted,0x26);
  EndPaint(h,&ps);return 0;}
 if((m==6&&!(w&65535))||m==0x201||m==0x204||m==0x100){ShowWindow(h,0);return 0;}
 return DefWindowProcW(h,m,w,l);}
static void showInfo(H anchor){Rect r,area={0,0,1280,720};GetWindowRect(anchor,&r);SystemParametersInfoW(48,0,&area,0);
 int wd=480,ht=416,x=lang?r.r-wd:r.x,y=r.b+8;if(x<area.x+8)x=area.x+8;if(x+wd>area.r-8)x=area.r-8-wd;if(y+ht>area.b-8)y=r.y-8-ht;
 SetWindowPos(infoWin,(H)0,x,y,wd,ht,0x40);InvalidateRect(infoWin,0,1);SetForegroundWindow(infoWin);}
