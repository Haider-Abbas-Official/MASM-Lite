#include "railmath.h"
typedef struct {HWND h,target;int horiz,hot,grab,drag;Geometry g;int lower;} Rail;
static Rail bars[3];
static void refreshRail(Rail *r){
 RECT c;GetClientRect(r->h,&c);
 SCROLLINFO si={0};si.cbSize=sizeof si;si.fMask=SIF_RANGE|SIF_PAGE|SIF_POS;
 GetScrollInfo(r->target,r->horiz?SB_HORZ:SB_VERT,&si);
 int length=(r->horiz?c.right:c.bottom)-4;
 Geometry g=layoutRail(length,si.nMax-si.nMin+1,si.nPage?si.nPage:1,si.nPos-si.nMin);
 r->lower=si.nMin;
 if(memcmp(&g,&r->g,sizeof g)){r->g=g;InvalidateRect(r->h,NULL,FALSE);}
}
static void syncRails(void){
 for(int i=0;i<3;i++)if(bars[i].h)refreshRail(&bars[i]);
}
static LRESULT CALLBACK railProc(HWND h,UINT m,WPARAM a,LPARAM l){
 if(m==WM_NCCREATE)SetWindowLongPtr(h,GWLP_USERDATA,(LONG_PTR)((CREATESTRUCT*)l)->lpCreateParams);
 Rail *r=(Rail*)GetWindowLongPtr(h,GWLP_USERDATA);
 if(!r)return DefWindowProc(h,m,a,l);
 int coord=(short)(r->horiz?LOWORD(l):HIWORD(l))-2;
 UINT scroll=r->horiz?WM_HSCROLL:WM_VSCROLL;
 switch(m){
 case WM_ERASEBKGND:return 1;
 case WM_PAINT:{
  PAINTSTRUCT ps;HDC dc=BeginPaint(h,&ps);RECT c;GetClientRect(h,&c);
  FillRect(dc,&c,panel);
  if(r->g.size){
   int width=r->hot||r->drag?9:7;
   int side=((r->horiz?c.bottom:c.right)-width)/2;
   int offset=2+r->g.start;
   COLORREF color=r->drag?ACCENT:r->hot?RGB(114,143,173):RGB(68,84,111);
   if(r->horiz)tile(dc,offset,side,r->g.size,width,width,color);
   else tile(dc,side,offset,width,r->g.size,width,color);
  }
  EndPaint(h,&ps);return 0;}
 case WM_LBUTTONDOWN:
  refreshRail(r);
  if(!r->g.size)return 0;
  if(coord>=r->g.start&&coord<r->g.start+r->g.size){
   r->drag=1;r->grab=coord-r->g.start;SetCapture(h);InvalidateRect(h,NULL,FALSE);
  }else SendMessage(r->target,scroll,coord<r->g.start?SB_PAGEUP:SB_PAGEDOWN,0);
  refreshRail(r);return 0;
 case WM_MOUSEMOVE:
  if(!r->hot){TRACKMOUSEEVENT t={sizeof t,TME_LEAVE,h,0};TrackMouseEvent(&t);r->hot=1;InvalidateRect(h,NULL,FALSE);}
  if(r->drag){
   int dest=r->lower+dragPosition(r->g,coord-r->grab);
   if(r->target==logbox)SendMessage(logbox,EM_LINESCROLL,0,dest-SendMessage(logbox,EM_GETFIRSTVISIBLELINE,0,0));
   else if(r->g.range<=65535)SendMessage(src,scroll,MAKEWPARAM(SB_THUMBPOSITION,dest),0);
   else{
    POINT p={0};SendMessage(src,EM_GETSCROLLPOS,0,(LPARAM)&p);
    if(r->horiz)p.x=dest;else p.y=dest;
    SendMessage(src,EM_SETSCROLLPOS,0,(LPARAM)&p);
   }
   refreshRail(r);
  }return 0;
 case WM_MOUSELEAVE:r->hot=0;InvalidateRect(h,NULL,FALSE);return 0;
 case WM_LBUTTONUP:if(r->drag)ReleaseCapture();return 0;
 case WM_CAPTURECHANGED:r->drag=0;SendMessage(r->target,scroll,SB_ENDSCROLL,0);InvalidateRect(h,NULL,FALSE);return 0;
 case WM_MOUSEWHEEL:case WM_MOUSEHWHEEL:return SendMessage(r->target,m,a,l);
 }
 return DefWindowProc(h,m,a,l);
}
static void initRails(void){
 WNDCLASS wc={0};wc.hInstance=GetModuleHandle(NULL);wc.lpszClassName="LiteRail";wc.lpfnWndProc=railProc;wc.hCursor=LoadCursor(NULL,IDC_ARROW);RegisterClass(&wc);
 for(int i=0;i<3;i++){
  Rail *r=bars+i;r->horiz=i==1;r->target=i==2?logbox:src;
  r->h=CreateWindow("LiteRail","",WS_CHILD|WS_VISIBLE,0,0,0,0,win,NULL,wc.hInstance,r);
 }
 SetTimer(win,7,65,NULL);
}
static void positionRails(HWND target,int x,int y,int width,int height){
 int vertical=GetSystemMetrics(SM_CXVSCROLL);
 int horizontal=target==src?GetSystemMetrics(SM_CYHSCROLL):0;
 int cw=width-vertical,ch=height-horizontal;
 if(cw<1||ch<1)return;
 MoveWindow(target,x,y,width,height,FALSE);
 HRGN clip=CreateRectRgn(0,0,cw,ch);
 if(!SetWindowRgn(target,clip,TRUE))DeleteObject(clip);
 if(target==logbox){RECT fmt={0,0,cw,ch};SendMessage(target,EM_SETRECT,0,(LPARAM)&fmt);}
 MoveWindow(bars[target==src?0:2].h,x+cw,y,vertical,ch,TRUE);
 if(horizontal)MoveWindow(bars[1].h,x,y+ch,cw,horizontal,TRUE);
 syncRails();
}
