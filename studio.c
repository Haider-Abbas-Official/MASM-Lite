#define COBJMACROS
#include <windows.h>
#include <commdlg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <richedit.h>
#include <ole2.h>
#include <tom.h>
#include "syntax.h"
static HWND win,src,logbox,b[5];
static char file[MAX_PATH],root[MAX_PATH],self[MAX_PATH];
static HANDLE proc,job;
static int stage;
static HFONT ui,mono;
static HBRUSH panel,base;
static const char sample[]="INCLUDE Irvine32.inc\r\n\r\n.code\r\nmain PROC\r\n    ; Add two numbers and print the result\r\n    mov eax, 10\r\n    add eax, 20\r\n    call WriteDec\r\n    call Crlf\r\n    exit\r\nmain ENDP\r\nEND main\r\n";
#include "paint.h"
#include "rails.h"
static void status(const char *s){SetWindowText(logbox,s);}
static char *content(void){
 int n=4*GetWindowTextLengthW(src)+16;
 char *s=calloc(n,1);
 GETTEXTEX req={n,GT_USECRLF,CP_ACP,NULL,NULL};
 if(s)SendMessage(src,EM_GETTEXTEX,(WPARAM)&req,(LPARAM)s);
 return s;
}
static int writecode(char *path){
 char *s=content(); if(!s)return 0;
 FILE *f=fopen(path,"wb");int ok=0;
 if(f){ok=fputs(s,f)>=0;if(fclose(f))ok=0;}
 free(s);if(!ok)status("Could not write file. Check folder permissions.");return ok;
}
static void title(void){
 char t[400];snprintf(t,sizeof t,"%s%s   |   MASM Lite",SendMessage(src,EM_GETMODIFY,0,0)?"* ":"",file[0]?file:"Untitled.asm");SetWindowText(win,t);InvalidateRect(win,NULL,FALSE);
}
static int choose(int save,int force){
 char p[MAX_PATH]="";if(save)strcpy(p,file);
 OPENFILENAME o={0};o.lStructSize=sizeof o;o.hwndOwner=win;o.lpstrFile=p;o.nMaxFile=MAX_PATH;
 o.lpstrFilter="Assembly (*.asm)\0*.asm\0All files\0*.*\0";o.lpstrDefExt="asm";
 o.Flags=OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST|(save?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST);
 if(save){
 if((force||!*p)&&!GetSaveFileName(&o))return 0;
 if(!writecode(p))return 0;
 }else{
 if(!GetOpenFileName(&o))return 0;
 FILE *f=fopen(p,"rb");if(!f)return 0;
 char *s=malloc(2000004);if(!s){fclose(f);return 0;}
 int n=fread(s,1,1000001,f);int fail=ferror(f);fclose(f);
 if(fail||n>1000000||memchr(s,0,n)){free(s);status("Use a text file under 1 MB.");return 0;}
 s[n]=0;char *d=s+1000002;int j=0;
 for(int i=0;i<n;i++){if(s[i]=='\n'&&(!i||s[i-1]!='\r'))d[j++]='\r';d[j++]=s[i];}
 d[j]=0;SetWindowText(src,!strncmp(d,"\xef\xbb\xbf",3)?d+3:d);highlight();free(s);
 }
 strcpy(file,p);SendMessage(src,EM_SETMODIFY,0,0);title();SetFocus(src);return 1;
}
static int safe(void){
 if(!SendMessage(src,EM_GETMODIFY,0,0))return 1;
 int r=MessageBox(win,"Save changes first?","MASM Lite",MB_YESNOCANCEL|MB_ICONQUESTION);
 return r==IDNO||(r==IDYES&&choose(1,0));
}
static void stop(void){
 KillTimer(win,1);
 if(job){TerminateJobObject(job,1);CloseHandle(job);job=NULL;}
 if(proc){CloseHandle(proc);proc=NULL;}
 stage=0;InvalidateRect(win,NULL,FALSE);SetWindowText(b[3],"Run   F5");
}
static HANDLE screen,keyboard;
static char last[30000];
static int initConsole(void){
 if(!screen){
 FreeConsole();if(!AllocConsole()){return 0;}
 ShowWindow(GetConsoleWindow(),SW_HIDE);SetTimer(win,2,450,NULL);
 SECURITY_ATTRIBUTES sec={sizeof sec,NULL,TRUE};
 screen=CreateFile("CONOUT$",GENERIC_READ|GENERIC_WRITE,3,&sec,OPEN_EXISTING,0,NULL);keyboard=CreateFile("CONIN$",GENERIC_READ|GENERIC_WRITE,3,&sec,OPEN_EXISTING,0,NULL);
 }
 CONSOLE_SCREEN_BUFFER_INFO info;
 if(!GetConsoleScreenBufferInfo(screen,&info)){return 0;}
 COORD origin={0,0};DWORD count;
 FillConsoleOutputCharacterA(screen,' ',info.dwSize.X*info.dwSize.Y,origin,&count);
 SetConsoleCursorPosition(screen,origin);FlushConsoleInputBuffer(keyboard);
 *last=0;SetForegroundWindow(win);SetFocus(logbox);RedrawWindow(win,NULL,NULL,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN|RDW_UPDATENOW);return 1;
}
static void mirror(int done,DWORD code){
 CONSOLE_SCREEN_BUFFER_INFO info;
 if(!GetConsoleScreenBufferInfo(screen,&info))return;
 int width=info.dwSize.X;
 if(width<1||width>4096)return;
 int end=info.dwCursorPosition.Y;
 int start=end-27000/(width+2)+1;if(start<0)start=0;
 char s[30000]={0};int n=0;
 for(int row=start;row<=end;row++){
 DWORD got=0;
 if(!ReadConsoleOutputCharacterA(screen,s+n,width,(COORD){0,row},&got))break;
 n+=got;while(n&&s[n-1]==' ')n--;
 if(row!=end){s[n++]='\r';s[n++]='\n';}
 }
 s[n]=0;
 if(done)snprintf(s+n,sizeof(s)-n,"\r\n[Exit code %lu]",code);
 if(strcmp(s,last)||done){strcpy(last,s);status(s);SendMessage(logbox,EM_SETSEL,strlen(s),strlen(s));SendMessage(logbox,EM_SCROLLCARET,0,0);}
}
static void sendkey(char c){
 INPUT_RECORD r[2]={0};DWORD count;
 r[0].EventType=KEY_EVENT;r[0].Event.KeyEvent.bKeyDown=TRUE;
 r[0].Event.KeyEvent.wRepeatCount=1;r[0].Event.KeyEvent.uChar.AsciiChar=c;
 r[0].Event.KeyEvent.wVirtualKeyCode=LOBYTE(VkKeyScanA(c));
 r[0].Event.KeyEvent.wVirtualScanCode=MapVirtualKey(r[0].Event.KeyEvent.wVirtualKeyCode,0);
 r[1]=r[0];r[1].Event.KeyEvent.bKeyDown=FALSE;
 WriteConsoleInputA(keyboard,r,2,&count);
}
static int spawn(int step){
 char cmd[1024];STARTUPINFO si={0};si.cb=sizeof si;PROCESS_INFORMATION pi;
 SECURITY_ATTRIBUTES sa={sizeof sa,NULL,TRUE};HANDLE out=NULL;
 if(step==3){
 if(!initConsole())return 0;
 strcpy(cmd,"Build\\main.exe");
 si.dwFlags=STARTF_USESTDHANDLES;si.hStdInput=keyboard;si.hStdOutput=si.hStdError=screen;
 }
 else{
 strcpy(cmd,step==1?"tools\\ml.exe /nologo /c /coff /Itools /FoBuild\\main.obj Build\\main.asm":"tools\\link.exe /nologo /subsystem:console /machine:x86 /libpath:tools /out:Build\\main.exe Build\\main.obj Irvine32.lib kernel32.lib user32.lib");
 out=CreateFile("Build\\build.txt",GENERIC_WRITE,FILE_SHARE_READ,&sa,CREATE_ALWAYS,0,NULL);
 if(out==INVALID_HANDLE_VALUE)return 0;
 si.dwFlags=STARTF_USESTDHANDLES;si.hStdOutput=si.hStdError=out;si.hStdInput=CreateFile("NUL",GENERIC_READ,3,&sa,OPEN_EXISTING,0,NULL);
 }
 int ok=CreateProcess(step==1?"tools\\ml.exe":step==2?"tools\\link.exe":"Build\\main.exe",cmd,NULL,NULL,TRUE,CREATE_SUSPENDED|(step==3?0:CREATE_NO_WINDOW),NULL,NULL,&si,&pi);
 if(out){CloseHandle(out);CloseHandle(si.hStdInput);}
 if(!ok){return 0;}
 if(!AssignProcessToJobObject(job,pi.hProcess)){TerminateProcess(pi.hProcess,1);CloseHandle(pi.hThread);CloseHandle(pi.hProcess);return 0;}
 proc=pi.hProcess;ResumeThread(pi.hThread);CloseHandle(pi.hThread);stage=step;InvalidateRect(win,NULL,FALSE);
 SetWindowText(b[3],"Stop");status(step==1?"Assembling...":step==2?"Linking...":"Running... Type here if prompted.");
 SetTimer(win,1,100,NULL);return 1;
}
static void run(void){
 if(stage){stop();status("Stopped.");return;}
 CreateDirectory("Build",NULL);
 highlight();char inc[2*MAX_PATH]="tools";
 if(*file){char folder[MAX_PATH];strcpy(folder,file);char *sep=strrchr(folder,'\\');if(sep){*sep=0;snprintf(inc,sizeof inc,"tools;%s",folder);}}
 SetEnvironmentVariable("INCLUDE",inc);SetEnvironmentVariable("LIB",inc);
 if(!writecode("Build\\main.asm"))return;
 job=CreateJobObject(NULL,NULL);
 if(!job||!spawn(1)){stop();status("Cannot start MASM. Use the supplied launcher to prepare the tools.");}
}
static void tick(void){
 if(!proc)return;
 if(WaitForSingleObject(proc,0)!=WAIT_OBJECT_0){if(stage==3)mirror(0,0);return;}
 DWORD code;GetExitCodeProcess(proc,&code);CloseHandle(proc);proc=NULL;
 if(stage==3){mirror(1,code);stop();SetFocus(src);RedrawWindow(win,NULL,NULL,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN);return;}
 if(code){
 char s[32000]={0};FILE *f=fopen("Build\\build.txt","rb");
 if(f){fread(s,1,sizeof s-1,f);fclose(f);}
 if(!*s)snprintf(s,sizeof s,"Tool failed (0x%08lx). Check the runtime files.",code);
 stop();status(s);
 char *line=strchr(s,'(');if(line){int n=atoi(line+1);if(n>0){int pos=SendMessage(src,EM_LINEINDEX,n-1,0);if(pos>=0){SetFocus(src);SendMessage(src,EM_SETSEL,pos,pos+SendMessage(src,EM_LINELENGTH,pos,0));SendMessage(src,EM_SCROLLCARET,0,0);}}}
 }else if(!spawn(stage+1)){char e[120];snprintf(e,sizeof e,"Step %d failed. Windows error %lu",stage+1,GetLastError());stop();status(strstr(e,"error 731")?"Could not launch x86. Check Wine WoW64 support and the 32-bit runtime.":e);}
}
static HWND control(char *type,char *s,DWORD style,int id,HFONT font){
 HWND h=CreateWindow(type,s,WS_CHILD|WS_VISIBLE|style,0,0,1,1,win,(HMENU)(INT_PTR)id,NULL,NULL);
 SendMessage(h,WM_SETFONT,(WPARAM)font,TRUE);return h;
}
static LRESULT CALLBACK handler(HWND w,UINT m,WPARAM a,LPARAM l){
 switch(m){
 case WM_CREATE:{
 win=w;ui=face(16,500,"Segoe UI");bold=face(16,650,"Segoe UI");small=face(14,450,"Segoe UI");brand=face(21,700,"Segoe UI");mono=face(18,400,"Consolas");
 char *names[]={"New","Open","Save","Run    F5","Save as"};
 for(int i=0;i<5;i++){b[i]=control("BUTTON",names[i],BS_OWNERDRAW,10+i,ui);
 oldbutton=(WNDPROC)SetWindowLongPtr(b[i],GWLP_WNDPROC,(LONG_PTR)hoverProc);}
 src=CreateWindowExW(0,L"RICHEDIT50W",L"",WS_CHILD|WS_VISIBLE|ES_MULTILINE|ES_AUTOHSCROLL|ES_AUTOVSCROLL|WS_VSCROLL|WS_HSCROLL|ES_DISABLENOSCROLL|ES_NOHIDESEL|ES_WANTRETURN,0,0,1,1,w,(HMENU)20,NULL,NULL);
 if(!src)return -1;
 SendMessage(src,EM_EXLIMITTEXT,0,2000000);setupText();
 logbox=control("EDIT","Ready. Press F5 to run the sample.",ES_MULTILINE|ES_READONLY|WS_VSCROLL,21,mono);initRails();
 SetWindowText(src,sample);SendMessage(src,EM_SETMODIFY,0,0);highlight();title();return 0;}
 case WM_GETMINMAXINFO:((MINMAXINFO*)l)->ptMinTrackSize=(POINT){740,530};return 0;
 case WM_SIZE:{
 if(a==SIZE_MINIMIZED)return 0;
 sw=LOWORD(l);sh=HIWORD(l);split=sh-sh/4-35;
 for(int i=0;i<5;i++)MoveWindow(b[i],i==3?sw-140:sw-466+77*(i==4?3:i),15,i==3?122:72,36,TRUE);
 positionRails(src,34,118,sw-61,split-140);
 positionRails(logbox,34,split+51,sw-61,sh-split-94);
 InvalidateRect(w,NULL,FALSE);return 0;}
 case WM_ERASEBKGND:return 1;
 case WM_PAINT:{
 PAINTSTRUCT ps;HDC dc=BeginPaint(w,&ps);chrome(dc);EndPaint(w,&ps);return 0;}
 case WM_NOTIFY:
 if(((NMHDR*)l)->code==EN_SELCHANGE&&!coloring){RECT r={0,sh-32,sw,sh};InvalidateRect(w,&r,FALSE);}return 0;
 case WM_DRAWITEM:{
 DRAWITEMSTRUCT *d=(void*)l;char t[64];GetWindowText(d->hwndItem,t,64);
 int run=d->CtlID==13,hot=hover==(int)d->CtlID,pressed=d->itemState&ODS_SELECTED;
 int width=d->rcItem.right;
 FillRect(d->hDC,&d->rcItem,base);
 COLORREF c=run?(stage?RGB(255,136,146):hot?RGB(131,247,211):ACCENT):hot?RGB(46,59,80):RGB(30,38,54);
 tile(d->hDC,0,0,width,36,11,pressed?MUTED:c);
 textat(d->hDC,0,0,width,36,run?bold:ui,run?BG:INK,t,DT_CENTER);
 return TRUE;}
 case WM_CTLCOLORSTATIC:case WM_CTLCOLOREDIT:
 SetBkColor((HDC)a,SURFACE);SetTextColor((HDC)a,RGB(181,232,220));return (LRESULT)panel;
 case WM_COMMAND:
 switch(LOWORD(a)){
 case 10:if(safe()){*file=0;SetWindowText(src,sample);SendMessage(src,EM_SETMODIFY,0,0);highlight();title();SetFocus(src);}break;
 case 11:if(safe())choose(0,0);break;
 case 12:case 14:choose(1,LOWORD(a)==14);break;
 case 13:run();break;
 case 20:if(!coloring){if(HIWORD(a)==EN_CHANGE){title();SetTimer(win,3,75,NULL);}else if(HIWORD(a)==EN_VSCROLL&&GetWindowTextLengthW(src)>30000)SetTimer(win,3,90,NULL);}break;
 }return 0;
 case WM_TIMER:if(a==7){syncRails();return 0;}if(a==3){highlight();return 0;}if(a==2){KillTimer(win,2);RedrawWindow(win,NULL,NULL,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN|RDW_UPDATENOW);}else tick();return 0;
 case WM_CLOSE:if(safe()){stop();DestroyWindow(w);}return 0;
 case WM_DESTROY:if(doc)ITextDocument_Release(doc);PostQuitMessage(0);return 0;
 }return DefWindowProc(w,m,a,l);
}
int WINAPI WinMain(HINSTANCE h,HINSTANCE prev,LPSTR args,int show){
 GetModuleFileName(NULL,self,sizeof self);strcpy(root,self);*strrchr(root,'\\')=0;SetCurrentDirectory(root);
 SetEnvironmentVariable("ML",NULL);SetEnvironmentVariable("LINK",NULL);SetEnvironmentVariable("_LINK_",NULL);
 SetEnvironmentVariable("LIB","tools");SetEnvironmentVariable("INCLUDE","tools");
 OleInitialize(NULL);if(!LoadLibraryW(L"Msftedit.dll")){MessageBox(win,"Windows Rich Edit is unavailable.","MASM Lite",MB_ICONERROR);return 1;} SetProcessDPIAware();base=CreateSolidBrush(RGB(13,19,30));panel=CreateSolidBrush(RGB(23,32,47));
 WNDCLASS wc={0};wc.hInstance=h;wc.hIcon=LoadIcon(h,MAKEINTRESOURCE(101));wc.lpfnWndProc=handler;wc.lpszClassName="AsmLite";wc.hbrBackground=base;wc.hCursor=LoadCursor(NULL,IDC_ARROW);RegisterClass(&wc);
 win=CreateWindow("AsmLite","MASM Lite",WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,CW_USEDEFAULT,CW_USEDEFAULT,980,760,NULL,NULL,h,NULL);
 if(!win)return 1;
 HMODULE dwm=LoadLibraryW(L"dwmapi.dll");
 if(dwm){typedef HRESULT (WINAPI *SetDwm)(HWND,DWORD,LPCVOID,DWORD);
 SetDwm set=(SetDwm)(void*)GetProcAddress(dwm,"DwmSetWindowAttribute");
 BOOL yes=TRUE;if(set)set(win,20,&yes,sizeof yes);}
 ShowWindow(win,SW_SHOW);SetFocus(src);MSG msg;
 while(GetMessageW(&msg,NULL,0,0)>0){
 if(stage==3&&msg.hwnd==logbox&&msg.message==WM_CHAR){sendkey((char)msg.wParam);continue;}
 if(msg.message==WM_KEYDOWN){
 if(msg.hwnd==src&&msg.wParam==VK_TAB){SendMessageW(src,EM_REPLACESEL,TRUE,(LPARAM)L"    ");continue;}
 if(msg.hwnd==src&&msg.wParam=='V'&&GetKeyState(VK_CONTROL)<0){SendMessage(src,EM_PASTESPECIAL,CF_UNICODETEXT,0);continue;}
 if(msg.wParam==VK_ESCAPE&&stage){run();continue;}
 if(msg.wParam==VK_F5){if(!stage)run();continue;}
 if(GetKeyState(VK_CONTROL)<0){
 if(msg.wParam=='A'){SendMessage(msg.hwnd,EM_SETSEL,0,-1);continue;}
 int id=msg.wParam=='S'?(GetKeyState(VK_SHIFT)<0?14:12):msg.wParam=='O'?11:msg.wParam=='N'?10:0;
 if(id){SendMessage(win,WM_COMMAND,id,0);continue;}
 }}
 TranslateMessage(&msg);DispatchMessageW(&msg);}
 return 0;
}
