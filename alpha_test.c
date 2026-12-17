#include "app.c"
#include <assert.h>
int main(void){
 assert(inkPixel(128,0xffffff)==0x80808080);
 assert(behind(0,0x0000ff,128)==0x80800000);
 assert(behind(0xffffffff,0x0000ff,128)==0xffffffff);
 assert(behind(0x80808080,0x0000ff,0)==0x80808080);
 assert(behind(0x80808080,0x0000ff,255)==0xffff8080);
 for(int a=0;a<256;a++){D p=behind(inkPixel(a,0xffffff),0x101010,127);
 assert((p>>24)>=(p&255));}
}
