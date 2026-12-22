#include <ctype.h>
#include <string.h>
enum {PLAIN,INSTR,REG,DIR,NUM,STR,NOTE,FUNC};
static int wordchar(int c){return isalnum((unsigned char)c)||strchr("._@$?",c)!=NULL;}
static int classify(const char *p,int n,int colon){
 if(n>75||!n)return PLAIN;
 if(isdigit((unsigned char)*p))return NUM;
 char t[80]=" ";
 for(int k=0;k<n;k++)t[k+1]=tolower((unsigned char)p[k]);
 t[n+1]=' ';
 if(colon)return FUNC;
 if(strstr(" eax ebx ecx edx esp ebp esi edi ax bx cx dx sp bp si di ah bh ch dh al bl cl dl cs ds es ss gs fs eip eflags xmm0 xmm1 xmm2 xmm3 xmm4 xmm5 xmm6 xmm7 st ",t))return REG;
 if(strstr(" mov movzx movsx lea xchg push pop pushad popad pusha popa pushfd popfd pushf popf add adc sub sbb inc dec neg mul imul div idiv cbw cwde cwd cdq and or xor not test cmp shl shr sal sar shld shrd rol ror rcl rcr bt btr bts bsf bsr jmp je jz jne jnz jg jge jl jle ja jae jb jbe jc jnc jo jno js jns jp jnp jecxz jcxz jna jnae jnb jnbe jng jnge jnl jnle loop loope loopne loopz loopnz call ret retn enter leave nop int iret clc stc cmc cld std lahf sahf rep repe repne repz repnz movsb movsw movsd stosb stosw stosd lodsb lodsw lodsd scasb scasw scasd cmpsb cmpsw cmpsd xlat xlatb sete setne setg setl bswap cpuid fld fstp fadd fsub fmul fdiv finit ",t))return INSTR;
 if(*p=='.'||strstr(" include includelib invoke proto proc endp end exit exitprocess equ textequ macro endm exitm local uses ptr offset addr lengthof sizeof type length size dup align org byte sbyte word sword dword sdword qword tbyte real4 real8 real10 db dw dd dq dt near far public extern extrn option flat stdcall struct ends union if else endif mod high low highword lowword true false label ",t))return DIR;
 if(strstr(" irvine32.inc writedec writeint writebin writehex writehexb writestring writechar writefloat crlf readchar readstring readint readdec readhex readfloat readkey clrscr waitmsg dumpregs dumpmem randomize randomrange random32 delay gotoxy settextcolor gettextcolor getmseconds openinputfile createoutputfile closefile readfromfile writetofile writeln mwrite mwriteln mreadstring mwritechar mshow ",t))return FUNC;
 return PLAIN;
}
static int token(const char *s,int n,int *pos){
 int i=*pos,b=i,c=s[i++],type=PLAIN;
 if(c==';'){while(i<n&&s[i]!='\r'&&s[i]!='\n')i++;type=NOTE;}
 else if(c==34||c==39){
  while(i<n&&s[i]!='\r'&&s[i]!='\n'){if(s[i++]==c){if(i<n&&s[i]==c)i++;else break;}}
  type=STR;
 }else if(wordchar(c)){
  while(i<n&&wordchar(s[i]))i++;
  type=classify(s+b,i-b,i<n&&s[i]==':');
 }
 *pos=i;return type;
}
