extern B EnableWindow(H,int),ReleaseCapture(void),IsDialogMessageW(H,Msg*);
extern H SetCapture(H),SetFocus(H);
extern int StretchDIBits(H,int,int,int,int,int,int,int,int,const void*,const BitmapInfo*,D,D);
static H popup,hexEdit,applyBtn,durationBox;
static int popupId,dragPart,formatting,validHex,hue,sat,val;
static D draft;
static const D swatches[]={0xffffff,0xe9b89a,0xffa381,0xff9abc,0xcb97fc,0x8286ff,0x527fff,0x68c2ff,0x89db83,0xcdca54,0x66584e,0x181818};
static const W *popupTitle(int id){
 switch(id){case 111:return tr(L"لون الرسائل",L"Message color");case 112:return tr(L"لون الأسماء",L"Name color");case 144:return tr(L"لون الخلفية",L"Background color");case 140:return tr(L"عدد الرسائل",L"Messages shown");case 145:return tr(L"حجم الشات",L"Chat size");case 147:return tr(L"مدة الرسائل بالثواني",L"Message time in seconds");default:return tr(L"عتامة الخلفية",L"Background opacity");}
}
static int colorMenu(int id){return id==111||id==112||id==144;}
static int currentValue(int id){return id==140?limit:id==145?chatSize:id==147?lifeSec:backPct;}
static void numericLabel(int v,int percent,W*out){
 int n=0;if(v>=100)out[n++]='0'+v/100;if(v>=10)out[n++]='0'+(v/10)%10;out[n++]='0'+v%10;if(percent)out[n++]='%';out[n]=0;
}
static void refreshValues(void){
 W t[8];numericLabel(limit,0,t);SetWindowTextW(limitBox,t);
 numericLabel(chatSize,0,t);SetWindowTextW(appearanceBox[0],t);
 numericLabel(backPct,1,t);SetWindowTextW(appearanceBox[1],t);
 if(durationBox){W d[24];numericLabel(lifeSec,0,d);int n=0;while(d[n])n++;const W*unit=tr(L" ثانية",L" s");while(*unit)d[n++]=*unit++;d[n]=0;SetWindowTextW(durationBox,d);}
}
static D fromHSV(int h,int s,int v){
 int section=(h%360)/60,f=h%60;
 int p=v*(255-s)/255,q=v*(255-s*f/60)/255,t=v*(255-s*(60-f)/60)/255;
 switch(section){case 0:return rgb(v,t,p);case 1:return rgb(q,v,p);case 2:return rgb(p,v,t);case 3:return rgb(p,q,v);case 4:return rgb(t,p,v);default:return rgb(v,p,q);}
}
static void setDraft(D c){
 draft=c;int r=c&255,g=(c>>8)&255,b=c>>16;
 int hi=maxI(r,maxI(g,b)),lo=minI(r,minI(g,b)),d=hi-lo;val=hi;sat=hi?255*d/hi:0;
 if(d){int h=hi==r?60*(g-b)/d:hi==g?120+60*(b-r)/d:240+60*(r-g)/d;hue=(h+360)%360;}
}
static void syncHex(void){
 W t[8]=L"#000000";const W*digits=L"0123456789ABCDEF";
 for(int i=0;i<3;i++){D c=(draft>>(8*i))&255;t[1+2*i]=digits[c/16];t[2+2*i]=digits[c%16];}
 formatting=1;SetWindowTextW(hexEdit,t);formatting=0;validHex=1;EnableWindow(applyBtn,1);
}
static void readHex(void){
 W t[24];int n=GetWindowTextW(hexEdit,t,24),a=t[0]=='#';D c=0;validHex=n-a==6;
 for(int i=a;validHex&&i<n;i++){int k=t[i];if(k>='a'&&k<='f')k-=32;int d=k>='0'&&k<='9'?k-'0':k>='A'&&k<='F'?k-'A'+10:-1;if(d<0)validHex=0;else c=c*16+d;}
 if(validHex)setDraft(rgb(c>>16,(c>>8)&255,c&255));EnableWindow(applyBtn,validHex);InvalidateRect(popup,0,0);
}
enum {fieldX=18,fieldY=20,fieldW=239,fieldH=125,hueX=271,hueW=21};
static void gradient(H dc,int strip){
 static D texture[fieldW*fieldH];int width=strip?hueW:fieldW;
 for(int y=0;y<fieldH;y++)for(int x=0;x<width;x++){
 D c=strip?fromHSV(y*359/(fieldH-1),255,255):fromHSV(hue,x*255/(fieldW-1),255-y*255/(fieldH-1));
 texture[y*width+x]=rgb(c>>16,(c>>8)&255,c&255);}
 BitmapInfo format={sizeof(BitmapInfo),width,-fieldH,1,32,0,0,0,0,0,0};
 StretchDIBits(dc,strip?hueX:fieldX,fieldY,width,fieldH,0,0,width,fieldH,texture,&format,0,0xcc0020);
}
static void setCoordinates(int x,int y){
 int row=maxI(0,minI(fieldH-1,y-fieldY));
 if(dragPart==2)hue=row*359/(fieldH-1);
 else{sat=maxI(0,minI(fieldW-1,x-fieldX))*255/(fieldW-1);val=255-row*255/(fieldH-1);}
 draft=fromHSV(hue,sat,val);syncHex();InvalidateRect(popup,0,0);
}
static void endPopup(void){
 H old=popup;if(!old)return;popup=0;hexEdit=applyBtn=0;dragPart=0;EnableWindow(panel,1);DestroyWindow(old);SetFocus(panel);
}
static H popupControl(const W*cls,const W*text,int x,int y,int width,int height,int id){
 int isButton=equalW(cls,L"BUTTON");
 H c=CreateWindowExW(0,cls,text,0x50010000|(isButton?0xb:0x80),x,y,width,height,popup,(H)(U)id,inst,0);
 SendMessageW(c,0x30,(U)uiFont,1);return c;
}
static int optionValue(int id,int i){return id==140?1+i:id==145?12+2*i:id==147?(i<4?5+5*i:i==4?30:i==5?45:i==6?60:90):i*10;}
static int optionCount(int id){return id==140?20:id==145?15:id==147?8:11;}
static void openPopup(int id){
 if(popup)return;popupId=id;int colors=colorMenu(id),w=328,h=colors?349:94+((optionCount(id)+3)/4)*45;
 Rect r,work={0};GetWindowRect(panel,&r);
 Monitor monitor={sizeof(Monitor)};if(GetMonitorInfoW(MonitorFromWindow(panel,2),&monitor))work=monitor.work;else SystemParametersInfoW(48,0,&work,0);
 int x=maxI(work.x,minI(work.r-w,(r.x+r.r-w)/2)),y=maxI(work.y,minI(work.b-h,(r.y+r.b-h)/2));
 popup=CreateWindowExW(0x80,L"CornerChatPicker",popupTitle(id),0x82c80000,x,y,w,h,panel,0,inst,0);
 if(!popup)return;darkTitle(popup);H focus=0;
 if(colors){
  setDraft(id==111?messageColor:id==112?nameColor:backgroundColor);
  for(int i=0;i<12;i++)popupControl(L"BUTTON",L"",18+i*23,161,21,23,400+i);
  hexEdit=popupControl(L"EDIT",L"",71,204,117,28,415);SendMessageW(hexEdit,0xc5,7,0);
  popupControl(L"BUTTON",tr(L"إلغاء",L"Cancel"),18,255,125,34,418);applyBtn=popupControl(L"BUTTON",tr(L"تطبيق",L"Apply"),154,255,138,34,419);syncHex();focus=applyBtn;
 }else{
  for(int i=0;i<optionCount(id);i++){int v=optionValue(id,i);W t[8];numericLabel(v,id==146,t);
   H b=popupControl(L"BUTTON",t,16+i%4*72,24+i/4*45,65,36,450+i);if(v==currentValue(id))focus=b;}
 }
 EnableWindow(panel,0);ShowWindow(popup,5);SetFocus(focus);
}
static I popupProc(H hwnd,D m,U w,I l){
 if(m==0x10){endPopup();return 0;}
 if(m==0x133){SetBkColor((H)w,themeColor(C_FIELD));SetTextColor((H)w,themeColor(C_TEXT));return (I)textBoxBrush;}
 if(m==15){Paint ps;H dc=BeginPaint(hwnd,&ps);Rect all;GetClientRect(hwnd,&all);FillRect(dc,&all,pageBrush);
 if(colorMenu(popupId)){gradient(dc,0);gradient(dc,1);
 int x=fieldX+sat*(fieldW-1)/255,y=fieldY+(255-val)*(fieldH-1)/255;
 rounded(dc,(Rect){x-5,y-5,x+6,y+6},10,draft,0xffffff);
 y=fieldY+hue*(fieldH-1)/359;rounded(dc,(Rect){hueX-3,y-2,hueX+hueW+3,y+3},4,0xffffff,rgb(40,40,50));
 caption(dc,L"HEX",(Rect){18,203,65,232},sectionFont,rgb(186,183,203),0x24);
 rounded(dc,(Rect){202,200,292,234},10,draft,rgb(105,101,122));}
 EndPaint(hwnd,&ps);return 0;}
 if(m==0x2b){DrawItem*d=(DrawItem*)l;int id=d->id;Rect r=d->box;FillRect(d->dc,&r,pageBrush);
 int sw=id>=400&&id<412,active=id==419||(id>=450&&optionValue(popupId,id-450)==currentValue(popupId));
 D bg=sw?swatches[id-400]:active?themeColor(C_ACCENT):themeColor(C_FIELD);
 rounded(d->dc,r,9,bg,sw&&draft==bg?0xffffff:themeColor(C_FIELDEDGE));
 if(!sw){W t[20];GetWindowTextW(d->hwnd,t,20);caption(d->dc,t,r,uiFont,active?themeColor(C_ACCENTTEXT):themeColor(C_TEXT),0x25);}
 if(d->state&16){r.x+=3;r.y+=3;r.r-=3;r.b-=3;DrawFocusRect(d->dc,&r);}return 1;}
 if(m==0x201&&colorMenu(popupId)){int x=(short)l,y=(short)(l>>16);
 if(y>=fieldY&&y<fieldY+fieldH){dragPart=x>=fieldX&&x<fieldX+fieldW?1:x>=hueX&&x<hueX+hueW?2:0;
 if(dragPart){SetCapture(hwnd);setCoordinates(x,y);}}return 0;}
 if(m==0x200&&dragPart){setCoordinates((short)l,(short)(l>>16));return 0;}
 if(m==0x202&&dragPart){dragPart=0;ReleaseCapture();return 0;}
 if(m==0x215){dragPart=0;return 0;}
 if(m==0x111){int id=w&65535;
 if(id==2||id==418){endPopup();return 0;}
 if(id==415&&(w>>16)==0x300&&!formatting){readHex();return 0;}
 if(w>>16)return 0;
 if(id>=400&&id<412){setDraft(swatches[id-400]);syncHex();InvalidateRect(hwnd,0,0);}
 else if((id==419||id==1)&&colorMenu(popupId)&&validHex){commitColor(popupId==144?2:popupId==112,draft);refreshValues();endPopup();}
 else if(id>=450&&id<450+optionCount(popupId)){int v=optionValue(popupId,id-450);
 if(popupId==140)changeLimit(v);else if(popupId==147){lifeSec=v;iniPut(L"seconds",v);}else changeAppearance(popupId==146,id-450);refreshValues();endPopup();}
 return 0;}
 return DefWindowProcW(hwnd,m,w,l);
}
