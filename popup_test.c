#include "app.c"
#include <assert.h>
int main(void){
 assert(fromHSV(0,255,255)==rgb(255,0,0));
 assert(fromHSV(120,255,255)==rgb(0,255,0));
 assert(fromHSV(240,255,255)==rgb(0,0,255));
 assert(fromHSV(275,0,255)==0xffffff);
 assert(fromHSV(0,255,0)==0);
 for(int id=140;id<=146;id++){
 if(id!=140&&id!=145&&id!=146)continue;
 int n=optionCount(id);
 assert(optionValue(id,n-1)==(id==140?20:id==145?40:100));}
 W s[8];numericLabel(100,1,s);assert(equalW(s,L"100%"));
 numericLabel(0,1,s);assert(equalW(s,L"0%"));
}
