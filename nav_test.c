#include "app.c"
#include <assert.h>
static int state[4];
B ShowWindow(H h,int n){state[(U)h]=n;return 1;}
B InvalidateRect(H h,Rect*r,B b){return 1;}
int main(void){
 pageControls[0][0]=(H)1;pageControls[0][1]=(H)2;pageCount[0]=2;
 pageControls[1][0]=(H)3;pageCount[1]=1;
 showPage(1);assert(currentPage==1&&!state[1]&&!state[2]&&state[3]);
 showPage(0);assert(!currentPage&&state[1]&&state[2]&&!state[3]);
}
