// Draw glyphs in a separate grayscale mask, then downsample their coverage.
enum { scale=3 };
static H maskDC,maskBitmap,appearanceBox[2];
static D*maskPixels;
static int maskHeight,chatSize=18,backPct;
static const W*uiFamily=L"Segoe UI";
static void updateFont(H*dest,int size,int weight){
 H next=CreateFontW(-size*scale,0,0,0,weight,0,0,0,1,0,0,4,0,uiFamily);
 if(!next)return;
 if(maskDC)SelectObject(maskDC,next);
 if(*dest)DeleteObject(*dest);
 *dest=next;
}
static int maskSpace(int h){
 if(!maskDC)maskDC=CreateCompatibleDC(0);
 if(!maskDC)return 0;
 if(h<=maskHeight)return 1;
 BitmapInfo info={sizeof(BitmapInfo),ow*scale,-h*scale,1,32,0,0,0,0,0,0};
 D*data=0;H next=CreateDIBSection(maskDC,&info,0,(void**)&data,0,0);
 if(!next)return 0;
 SelectObject(maskDC,next);if(maskBitmap)DeleteObject(maskBitmap);
 maskBitmap=next;maskPixels=data;maskHeight=h;SetBkMode(maskDC,1);SetTextColor(maskDC,0xffffff);return 1;
}
static int nameWidth(Line*l){
 SelectObject(maskDC,boldFont);Rect r={0,0,ow*scale,0};DrawTextW(maskDC,l->name,-1,&r,0xc20);
 return minI((r.r+scale-1)/scale+chatSize/3+1,ow/2);
}
static int bodyHeight(Line*l,int x){
 SelectObject(maskDC,font);Rect r={0,0,(ow-6-x)*scale,0};DrawTextW(maskDC,l->body,-1,&r,0xc10);
 return maxI(chatSize*3/2,(r.b+scale-1)/scale);
}
static D inkPixel(unsigned a,D color){
 return (a<<24)|(((color&255)*a/255)<<16)|((((color>>8)&255)*a/255)<<8)|(((color>>16)&255)*a/255);
}
static void paintText(W*str,H face,Rect r,D flags,D color,int height){
 int width=r.r-r.x,top=maxI(0,r.y),bottom=minI(height,r.b),visible=bottom-top;
 if(width<1||visible<1||!maskSpace(visible))return;
 const int stride=ow*scale;GdiFlush();
 for(int y=0;y<visible*scale;y++)for(int x=0;x<width*scale;x++)maskPixels[y*stride+x]=0;
 SelectObject(maskDC,face);Rect bounds={0,(r.y-top)*scale,width*scale,(r.b-top)*scale};
 DrawTextW(maskDC,str,-1,&bounds,flags|0x800);GdiFlush();
 for(int y=0;y<visible;y++)for(int x=0;x<width;x++){
  unsigned sum=0;const D*p=maskPixels+y*scale*stride+x*scale;
  for(int j=0;j<scale;j++)for(int i=0;i<scale;i++)sum+=p[j*stride+i]&255;
  unsigned a=(sum+4)/9;if(a)pixels[(y+top)*ow+r.x+x]=inkPixel(a,color);
 }
}
static D behind(D fg,D color,unsigned alpha){
 unsigned rem=(255-(fg>>24))*alpha/255;
 return fg+inkPixel(rem,color);
}
static void writeNumber(const W*key,int v){
 W num[5];int i=4;num[i]=0;do{num[--i]='0'+v%10;v/=10;}while(v);
 if(ini[0])WritePrivateProfileStringW(L"display",key,num+i,ini);
}
static int settingNumber(const W*key,int def,int low,int high){
 int n=ini[0]?(int)GetPrivateProfileIntW(L"display",key,def,ini):def;
 return n>=low&&n<=high?n:def;
}
static void changeAppearance(int index,int pos){
 if(pos<0||pos>(index==1?10:14))return;
 if(index==1){backPct=pos*10;writeNumber(L"overlayOpacity",backPct);}
 else{chatSize=12+2*pos;updateFont(&font,chatSize,400);updateFont(&boldFont,chatSize,700);writeNumber(L"chatSize",chatSize);}
 if(!count){Line l={L"CornerChat",L"مرحبا  hello",0,0,1};append(&l);}
 InvalidateRect(overlay,0,0);
}

static void revealBackground(void){
 if(backPct)return;
 backPct=50;writeNumber(L"overlayOpacity",backPct);

}
