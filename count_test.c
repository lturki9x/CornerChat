#include "app.c"
#include <assert.h>
B InvalidateRect(H w,Rect*r,B b){return 1;}
D GetTickCount(void){return 100;}
static int choice;
I SendMessageW(H h,D msg,U w,I l){return choice-1;}
B PlaySoundW(const void*s,H h,D f){return 1;}
H GetProcessHeap(void){return 0;}
#include <stdlib.h>
void*HeapAlloc(H h,D f,U n){return calloc(1,n);}
const unsigned char inter_chime[4];
B WritePrivateProfileStringW(const W*a,const W*b,const W*c,const W*d){return 1;}
int main(void){
 for(int n=1;n<=20;n++){choice=n;changeLimit(choice);for(int i=0;i<48;i++){Line line={0};line.gen=i;append(&line);}assert(count==n&&rows[0].gen==48-n&&rows[n-1].gen==47);}
 choice=4;changeLimit(choice);assert(count==4&&rows[0].gen==44);return 0;}
