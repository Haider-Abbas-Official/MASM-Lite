#define BG RGB(13,17,26)
#define SURFACE RGB(22,28,41)
#define EDGE RGB(42,52,71)
#define INK RGB(230,236,248)
#define MUTED RGB(152,170,198)
#define ACCENT RGB(92,228,192)
static HFONT small,bold,brand;
static ITextDocument *doc;
static int coloring,split,sw,sh;
static const COLORREF colors[]={INK,RGB(197,157,255),RGB(100,206,255),RGB(255,143,173),RGB(255,192,110),RGB(164,224,141),RGB(130,151,177),ACCENT};
static void tint(int lo,int hi,int col){
 ITextRange *r=NULL;ITextFont *font=NULL;
 if(hi<=lo||FAILED(ITextDocument_Range(doc,lo,hi,&r))||!r)return;
 if(SUCCEEDED(ITextRange_GetFont(r,&font))&&font){ITextFont_SetForeColor(font,colors[col]);ITextFont_Release(font);}
 ITextRange_Release(r);
}
static void highlight(void){
 KillTimer(win,3);if(!doc||coloring)return;
 int cap=2*GetWindowTextLengthW(src)+8;
 char *s=calloc(cap,1);if(!s)return;
 GETTEXTEX request={cap,GT_DEFAULT,CP_ACP,NULL,NULL};
 int n=SendMessage(src,EM_GETTEXTEX,(WPARAM)&request,(LPARAM)s);
 if(n<=0){free(s);return;}
 int first=0,end=n;
 if(n>30000){
 int top=SendMessage(src,EM_GETFIRSTVISIBLELINE,0,0);
 first=SendMessage(src,EM_LINEINDEX,top,0);
 end=SendMessage(src,EM_LINEINDEX,top+130,0);
 if(end<0||end>n)end=n;
 if(first<0||first>end)first=0;
 }
 coloring=1;long dummy=0;int mod=SendMessage(src,EM_GETMODIFY,0,0);
 ITextDocument_Freeze(doc,&dummy);ITextDocument_Undo(doc,tomSuspend,&dummy);
 tint(first,end,PLAIN);
 for(int i=first;i<end;){int start=i;int c=token(s,end,&i);if(c)tint(start,i,c);}
 ITextDocument_Undo(doc,tomResume,&dummy);ITextDocument_Unfreeze(doc,&dummy);
 SendMessage(src,EM_SETMODIFY,mod,0);free(s);coloring=0;
}
static void setupText(void){
 SendMessage(src,EM_SETBKGNDCOLOR,0,SURFACE);
 SendMessage(src,EM_SETTARGETDEVICE,0,1);
 CHARFORMAT2W fmt={0};fmt.cbSize=sizeof fmt;fmt.dwMask=CFM_COLOR|CFM_FACE|CFM_SIZE;fmt.crTextColor=INK;fmt.yHeight=285;
 wcscpy(fmt.szFaceName,L"Consolas");SendMessageW(src,EM_SETCHARFORMAT,SCF_DEFAULT,(LPARAM)&fmt);
 IUnknown *ole=NULL;
 static const IID iid={0x8cc497c0,0xa1df,0x11ce,{0x80,0x98,0,0xaa,0,0x47,0xbe,0x5d}};
 if(SendMessage(src,EM_GETOLEINTERFACE,0,(LPARAM)&ole)&&ole){IUnknown_QueryInterface(ole,&iid,(void**)&doc);IUnknown_Release(ole);}
 SendMessage(src,EM_SETEVENTMASK,0,ENM_CHANGE|ENM_SELCHANGE|ENM_SCROLL);
}
static HFONT face(int px,int weight,const char *name){return CreateFont(-px,0,0,0,weight,0,0,0,DEFAULT_CHARSET,0,0,5,0,name);}
static void tile(HDC dc,int x,int y,int w,int h,int radius,COLORREF color){
 HGDIOBJ old=SelectObject(dc,GetStockObject(DC_BRUSH)),pen=SelectObject(dc,GetStockObject(NULL_PEN));
 SetDCBrushColor(dc,color);RoundRect(dc,x,y,x+w,y+h,radius,radius);SelectObject(dc,old);SelectObject(dc,pen);
}
static void textat(HDC dc,int x,int y,int width,int height,HFONT f,COLORREF c,char *s,int align){
 RECT r={x,y,x+width,y+height};SetTextColor(dc,c);SetBkMode(dc,TRANSPARENT);SelectObject(dc,f);
 DrawText(dc,s,-1,&r,DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX|DT_END_ELLIPSIS|align);
}
static void chrome(HDC dc){
 tile(dc,0,0,sw+1,sh+1,0,BG);
 tile(dc,18,16,34,34,10,ACCENT);textat(dc,18,15,34,34,bold,BG,">_",DT_CENTER);
 textat(dc,63,10,150,46,brand,INK,"MASM Lite",0);
 tile(dc,16,65,sw-32,split-74,16,EDGE);tile(dc,17,66,sw-34,split-76,15,SURFACE);
 tile(dc,34,84,7,7,7,ACCENT);
 char *name=strrchr(file,'\\');char titlebuf[320];
 snprintf(titlebuf,sizeof titlebuf,"%s%s",name?name+1:"Untitled.asm",SendMessage(src,EM_GETMODIFY,0,0)?"  *":"");
 textat(dc,51,68,sw-330,37,bold,INK,titlebuf,0);
 textat(dc,sw-275,68,238,37,small,MUTED,"MASM   /   x86      +      Irvine32",DT_RIGHT);
 tile(dc,18,106,sw-36,1,0,EDGE);
 tile(dc,16,split,sw-32,sh-split-32,16,EDGE);tile(dc,17,split+1,sw-34,sh-split-34,15,SURFACE);
 textat(dc,35,split+1,120,38,bold,ACCENT,"Console",0);
 textat(dc,sw-337,split+1,300,38,small,MUTED,stage==3?"Type here to enter input":stage?"Building...":"F5   Run     /     Ctrl + S   Save",DT_RIGHT);
 tile(dc,18,split+39,sw-36,1,0,EDGE);
 CHARRANGE range={0};SendMessage(src,EM_EXGETSEL,0,(LPARAM)&range);
 int line=SendMessage(src,EM_EXLINEFROMCHAR,0,range.cpMin);
 char pos[80];snprintf(pos,sizeof pos,"Ln %d     Col %ld",line+1,range.cpMin-(int)SendMessage(src,EM_LINEINDEX,line,0)+1);
 textat(dc,23,sh-32,320,30,small,MUTED,pos,0);
 textat(dc,sw-280,sh-32,255,30,small,MUTED,"32-bit assembly     /     Offline",DT_RIGHT);
}
static int hover=-1;
static WNDPROC oldbutton;
static LRESULT CALLBACK hoverProc(HWND h,UINT m,WPARAM a,LPARAM l){
 if(m==WM_MOUSEMOVE&&hover!=GetDlgCtrlID(h)){
 TRACKMOUSEEVENT ev={sizeof ev,TME_LEAVE,h,0};TrackMouseEvent(&ev);hover=GetDlgCtrlID(h);InvalidateRect(h,NULL,FALSE);}
 if(m==WM_MOUSELEAVE){hover=-1;InvalidateRect(h,NULL,FALSE);}
 return CallWindowProc(oldbutton,h,m,a,l);
}
