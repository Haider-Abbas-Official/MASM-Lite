#include "syntax.h"
#include <stdio.h>
#include <assert.h>
int main(){
 const char *tests[]={"mov","MOVZX","eax","CX",".DATA","INCLUDE","WriteDec","readint","0FFh","101b",";mov eax, 5","\"hi; hi\"","'it''s'","myvar","LOOP","cmp","jGe","DWORD","Irvine32.inc","offset","pushad"};
 int expect[]={INSTR,INSTR,REG,REG,DIR,DIR,FUNC,FUNC,NUM,NUM,NOTE,STR,STR,PLAIN,INSTR,INSTR,INSTR,DIR,FUNC,DIR,INSTR};
 for(int k=0;k<21;k++){int pos=0;int n=strlen(tests[k]);assert(token(tests[k],n,&pos)==expect[k]&&pos==n);}
 char all[]="main: mov eax, 5 ; test\r\n .code\r\ncall WriteInt";
 int pos=0;assert(token(all,strlen(all),&pos)==FUNC);
 while(pos<strlen(all)){int old=pos;token(all,strlen(all),&pos);assert(pos>old&&pos<=strlen(all));}
 puts("22 syntax cases passed");}
