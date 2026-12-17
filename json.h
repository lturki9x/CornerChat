// Read string values from top-level JSON fields. Nested payloads are skipped.
static char *spaces(char *p){while(*p && (unsigned char)*p<=32)p++;return p;}
static int hexVal(char c){if(c>='0'&&c<='9')return c-'0';if(c>='a'&&c<='f')return c-'a'+10;if(c>='A'&&c<='F')return c-'A'+10;return -1;}
static char *jsonString(char*p,W*out,int cap){
 if(*p!='"')return 0;
 int n=0; p++;
 while(*p && *p!='"'){
  unsigned c=(unsigned char)*p++;
  if(c=='\\'){
   c=(unsigned char)*p++; if(!c)return 0;
   if(c=='u'){c=0;for(int i=0;i<4;i++){int v=hexVal(*p++);if(v<0)return 0;c=c*16+v;}}
   else if(c=='n'||c=='r'||c=='t'||c=='b'||c=='f')c=' ';
   else if(c!='"'&&c!='/'&&c!='\\')return 0;
  }else if(c>=128){
   int more=c<224?1:c<240?2:3;if(c<194||c>244)return 0;c &= more==1?31:more==2?15:7;
   while(more--){unsigned b=(unsigned char)*p++;if((b&192)!=128)return 0;c=(c<<6)|(b&63);}
   if(c>0x10ffff)return 0;
  }
  if(c<32)c=' ';
  if(out&&n<cap-1){if(c>65535){if(n+2<cap){c-=65536;out[n++]=0xd800+(c>>10);out[n++]=0xdc00+(c&1023);}}else out[n++]=c;}
 }
 if(out)out[n]=0;
 return *p=='"'?p+1:0;
}
static int equalW(const W*a,const W*b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
