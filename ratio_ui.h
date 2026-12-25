/* 轻栏 · 倍率助手  |  Copyright (C) 2026 umln  |  AGPL-3.0
   Native Win32 badge, status card and on-demand checks. Nothing is read from a remote host. */
#pragma once
#include "ratio.h"
#define WM_QDONE (WM_APP+29)
#define WM_QTRAY (WM_APP+30)
#define Q_TICK 61
#define Q_CLOSE 62
#define Q_STALE 63
#define Q_FIRST 64
#define Q_TOOLTIP 65
#define Q_PERIOD 60000u
static QReport q_report, q_pending;
static LONG volatile q_busy;
static int q_quiet, q_atRow, q_cardMode, q_hasTray, q_badgeSize, q_trayState=-1;
static ULONGLONG q_checkedAt,q_born;
static HWND q_card,q_anchor,q_tipAnchor;
static HICON q_trayIcon;
static UINT q_panelMessage;
static int q_dpi=96,q_forceAfterWake;
static void q_refresh(void);
static void q_panel(int mode,HWND anchor);
static void q_hide(void);
static void q_pulse(void);
static void q_menu_items(HMENU h);
static int q_action(int cmd);
static void q_tray(int force);
static void q_tray_remove(void);
static void q_ready(void);
static void q_start(void);
static void q_finish(void);
static void q_init_ui(void);
static void q_hide_hover(void);
static int q_hit(HWND w,int x,int y){
    POINT pt={x,y};
    for(int i=0;i<MAX_BARS;i++)if(g_bars[i].wnd==w)
      for(int j=0;j<g_bars[i].ngrp;j++)if(g_bars[i].gid[j]==G_RATIO&&PtInRect(&g_bars[i].grc[j],pt))return 1;
    return 0;
}
static COLORREF q_color(int kind,int text,int light){
    switch(kind){
    case Q_GREEN:return text?(light?RGB(0,111,71):RGB(78,232,166)):(light?RGB(0,154,94):RGB(11,188,121));
    case Q_OTHER:return text?(light?RGB(181,34,48):RGB(255,133,139)):RGB(221,49,60);
    case Q_UNKNOWN:return text?(light?RGB(152,82,0):RGB(255,192,91)):RGB(211,124,4);
    case Q_IDLE:return text?(light?RGB(45,92,149):RGB(140,196,255)):RGB(61,125,200);
    default:return text?(light?RGB(79,91,107):RGB(184,194,207)):RGB(113,125,142);
    }
}
static double q_seg(double x,double y,double ax,double ay,double bx,double by){
    double vx=bx-ax,vy=by-ay,tx=x-ax,ty=y-ay;
    double u=(tx*vx+ty*vy)/(vx*vx+vy*vy);
    if(u<0)u=0;
    if(u>1)u=1;
    tx-=u*vx;ty-=u*vy;return tx*tx+ty*ty;
}
/* The compact indicator is deliberately binary. Keep the real state for the
   detail card and alerts: an unavailable or outdated check is never green. */
static int q_symbol(int st){return st==Q_GREEN?Q_GREEN:Q_UNKNOWN;}
static int q_mark(int st,double x,double y){
    if(st==Q_GREEN)return q_seg(x,y,4.5,8.3,7.0,10.7)<0.91||q_seg(x,y,7.0,10.7,11.8,5.45)<0.91;
    if(st==Q_OTHER)return q_seg(x,y,8,4.15,8,8.40)<1.16||q_seg(x,y,8,11.43,8.01,11.43)<1.22;
    if(st==Q_UNKNOWN)return q_seg(x,y,5.74,5.82,6.69,4.64)<0.66||q_seg(x,y,6.69,4.64,9.15,4.64)<0.66||
      q_seg(x,y,9.15,4.64,10.27,5.75)<0.66||q_seg(x,y,10.27,5.75,10.09,7.24)<0.66||
      q_seg(x,y,10.09,7.24,8,8.68)<0.66||q_seg(x,y,8,8.68,8,9.11)<0.66||q_seg(x,y,8,11.70,8.01,11.70)<0.90;
    if(st==Q_WAIT)return q_seg(x,y,4.5,8,4.58,8)<0.9||q_seg(x,y,8,8,8.08,8)<0.9||q_seg(x,y,11.5,8,11.58,8)<0.9;
    if(st==Q_IDLE)return q_seg(x,y,8,8,8.02,8)<3.2;
    return q_seg(x,y,4.45,8,11.55,8)<0.89;
}
static void q_badge(DWORD *buf,int w,int h,int left,int top,int n,int st,COLORREF bg,int opaque){
    if(!buf||n<3||n>192)return;
    COLORREF c=q_color(st,0,g_light);
    for(int yy=0;yy<n;yy++)for(int xx=0;xx<n;xx++){
        int x=left+xx,y=top+yy;
        if(x<0||x>=w||y<0||y>=h)continue;
        int fill=0,white=0;
        for(int j=0;j<4;j++)for(int k=0;k<4;k++){
            double a=(xx+(.5+k)/4)*16/n,b=(yy+(.5+j)/4)*16/n;
            if((a-8)*(a-8)+(b-8)*(b-8)>61.3)continue;
            if(q_mark(st,a,b))white++;
            else fill++;
        }
        int alpha=opaque?255:((fill+white)*255+8)/16,back=opaque?16-fill-white:0;
        DWORD r=(GetRValue(c)*fill+255*white+GetRValue(bg)*back+8)/16;
        DWORD g=(GetGValue(c)*fill+255*white+GetGValue(bg)*back+8)/16;
        DWORD b=(GetBValue(c)*fill+255*white+GetBValue(bg)*back+8)/16;
        buf[y*w+x]=alpha?((DWORD)alpha<<24)|(r<<16)|(g<<8)|b:0x01000000;
    }
}
static void q_append(SEG *sg,int *n){
    SEG *s=&sg[(*n)++];s->glyph=1;s->sh=G_RATIO;s->al=255;
}
static void q_pixels(DWORD *px,int w,int h,SEG *sg,int n){
    for(int k=0;k<n;k++)if(sg[k].glyph&&sg[k].sh==G_RATIO)
        q_badge(px,w,h,sg[k].x/SS,sg[k].y/SS,sg[k].w/SS,q_symbol(q_report.state),0,0);
}
static HICON q_icon(int n,int st){
    BITMAPINFO b={0};b.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    b.bmiHeader.biWidth=n;b.bmiHeader.biHeight=-n;b.bmiHeader.biPlanes=1;b.bmiHeader.biBitCount=32;
    DWORD *pixels=NULL;
    HBITMAP bmp=CreateDIBSection(NULL,&b,DIB_RGB_COLORS,(void**)&pixels,NULL,0);
    if(!bmp)return NULL;
    q_badge(pixels,n,n,0,0,n,q_symbol(st),0,0);
    BYTE maskbuf[1024]={0};
    HBITMAP mask=CreateBitmap(n,n,1,1,maskbuf);
    ICONINFO ii={TRUE,0,0,mask,bmp};
    HICON icon=mask?CreateIconIndirect(&ii):NULL;
    if(mask)DeleteObject(mask);
    DeleteObject(bmp);
    return icon;
}
static void q_tray_remove(void){
    if(q_hasTray){
        NOTIFYICONDATAW ni={0};ni.cbSize=sizeof ni;ni.hWnd=g_wnd;ni.uID=88;
        Shell_NotifyIconW(NIM_DELETE,&ni);q_hasTray=0;
    }
    if(q_trayIcon){DestroyIcon(q_trayIcon);q_trayIcon=NULL;}
    q_trayState=-1;
}
static void q_tray(int force){
    if(g_mode!=MODE_TRAY){if(q_hasTray||q_trayIcon)q_tray_remove();return;}
    int n=g_size<16?16:g_size>64?64:g_size;
    if(!force&&q_hasTray&&q_trayState==q_report.state&&q_badgeSize==n)return;
    NOTIFYICONDATAW ni={0};ni.cbSize=sizeof ni;ni.hWnd=g_wnd;
    ni.uID=88;ni.uFlags=NIF_ICON|NIF_TIP|NIF_MESSAGE;ni.uCallbackMessage=WM_QTRAY;
    ni.hIcon=q_icon(n,q_report.state);if(!ni.hIcon)return;
    lstrcpynW(ni.szTip,q_report.title,QLEN(ni.szTip));
    if(!Shell_NotifyIconW(q_hasTray?NIM_MODIFY:NIM_ADD,&ni)){DestroyIcon(ni.hIcon);return;}
    if(q_trayIcon)DestroyIcon(q_trayIcon);
    q_trayIcon=ni.hIcon;q_hasTray=1;q_trayState=q_report.state;q_badgeSize=n;
}
/* 状态窗直接绘制在内存位图上。悬停不激活，单击展开。 */
static int q_s(int x){return MulDiv(x,q_dpi,96);}
static int q_card_rows(void){return q_report.n>4?4:q_report.n;}
static int q_card_height(void){return 164+q_card_rows()*39+(q_report.n>4?22:0);}
static RECT q_rc(int x,int y,int w,int h){
    RECT r={q_s(x),q_s(y),q_s(x+w),q_s(y+h)};return r;
}
static void q_text(HDC dc,LPCWSTR text,int x,int y,int w,int h,int px,COLORREF color,int bold,int right){
    HFONT f=CreateFontW(-q_s(px),0,0,0,bold?FW_SEMIBOLD:FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Microsoft YaHei UI");
    if(!f)return;
    HGDIOBJ old=SelectObject(dc,f);
    RECT r=q_rc(x,y,w,h);SetTextColor(dc,color);
    DrawTextW(dc,text,-1,&r,DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS|DT_NOPREFIX|(right?DT_RIGHT:DT_LEFT));
    SelectObject(dc,old);DeleteObject(f);
}
static void q_rect(HDC dc,RECT r,COLORREF color,int radius){
    HBRUSH br=CreateSolidBrush(color);
    if(!radius)FillRect(dc,&r,br);
    else{
        HGDIOBJ b=SelectObject(dc,br),p=SelectObject(dc,GetStockObject(NULL_PEN));
        RoundRect(dc,r.left,r.top,r.right+1,r.bottom+1,q_s(2*radius),q_s(2*radius));
        SelectObject(dc,p);SelectObject(dc,b);
    }
    DeleteObject(br);
}
static void q_paint(HDC target,int W,int H){
    HDC dc=CreateCompatibleDC(target);
    BITMAPINFO bi={0};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bi.bmiHeader.biWidth=W;
    bi.bmiHeader.biHeight=-H;bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;
    DWORD *pix=NULL;
    HBITMAP bmp=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,(void**)&pix,NULL,0);
    if(!bmp){DeleteDC(dc);return;}
    HGDIOBJ ob=SelectObject(dc,bmp);SetBkMode(dc,TRANSPARENT);
    int light=g_light,kind=q_report.state,ch=q_card_height(),base=104;
    COLORREF bg=light?RGB(251,252,253):RGB(30,34,39);
    COLORREF top=light?RGB(22,34,49):RGB(243,247,250);
    COLORREF sub=light?RGB(83,99,116):RGB(181,193,204);
    COLORREF line=light?RGB(226,232,238):RGB(58,66,76);
    COLORREF accent=q_color(kind,1,light);
    COLORREF button=light?RGB(230,238,246):RGB(54,66,81);
    wchar_t s[180];
    q_rect(dc,(RECT){0,0,W,H},bg,0);
    q_text(dc,L"Clash 倍率助手",19,13,185,20,12,sub,1,0);
    if(q_report.at.wYear)
        _snwprintf(s,QLEN(s),L"%02d:%02d:%02d  检查",q_report.at.wHour,q_report.at.wMinute,q_report.at.wSecond);
    else lstrcpyW(s,L"正在读取");
    q_text(dc,s,213,13,125,20,12,sub,0,1);
    q_text(dc,L"×",345,7,27,29,20,sub,0,0);
    q_text(dc,q_report.title,50,39,312,31,18,top,1,0);
    if(kind==Q_OFF||kind==Q_WAIT)lstrcpynW(s,q_report.reason,QLEN(s));
    else _snwprintf(s,QLEN(s),L"%ls模式    ·    %d 条代理连接    ·    %d / %d 个节点标注 0.3x",q_report.mode,q_report.active,q_report.low,q_report.all);
    q_text(dc,s,19,73,341,21,12,sub,0,0);
    q_rect(dc,q_rc(19,103,338,1),line,0);
    for(int j=0;j<q_card_rows()&&q_atRow+j<q_report.n;j++){
        const QRow *r=&q_report.rows[q_atRow+j];int y=base+j*39;
        q_text(dc,r->rate,19,y+1,57,36,13,q_color(r->kind,1,light),1,0);
        q_text(dc,r->name,79,y+1,167,36,13,top,0,0);
        q_text(dc,r->via[0]?r->via:L"—",250,y+1,52,36,12,sub,0,0);
        if(r->count)_snwprintf(s,QLEN(s),L"%d 条",r->count);
        else lstrcpyW(s,L"已选");
        q_text(dc,s,302,y+1,55,36,12,sub,0,1);
        q_rect(dc,q_rc(19,y+38,338,1),line,0);
    }
    if(q_report.n>4){
        _snwprintf(s,QLEN(s),L"滚轮查看更多     %d – %d / %d%ls",q_atRow+1,q_atRow+4,q_report.n,q_report.extra?L"+":L"");
        q_text(dc,s,18,ch-60-22,338,22,11,sub,0,1);
    }
    q_text(dc,q_cardMode==1?L"每分钟检查一次  ·  点击图标查看":L"每分钟检查一次  ·  按节点名称判断",19,ch-47,241,33,12,sub,0,0);
    q_rect(dc,q_rc(267,ch-46,90,31),button,7);
    q_text(dc,q_busy?L"检查中…":L"立即检查",285,ch-46,70,31,13,accent,1,0);
    GdiFlush();q_badge(pix,W,H,q_s(19),q_s(44),q_s(21),kind,bg,1);
    BitBlt(target,0,0,W,H,dc,0,0,SRCCOPY);
    SelectObject(dc,ob);DeleteObject(bmp);DeleteDC(dc);
}
static void q_hide(void){
    if(q_card&&q_cardMode){q_cardMode=0;ShowWindow(q_card,SW_HIDE);}
    if(g_wnd)KillTimer(g_wnd,Q_CLOSE);
}
static void q_hide_hover(void){
    if(q_tipAnchor){q_tipAnchor=NULL;KillTimer(g_wnd,Q_TOOLTIP);}
    if(q_cardMode==1)q_hide();
}
static void q_hover(HWND w){
    if(q_cardMode>=2||q_tipAnchor==w||(q_cardMode==1&&q_anchor==w))return;
    q_tipAnchor=w;SetTimer(g_wnd,Q_TOOLTIP,220,NULL);
}
static void q_place(void){
    if(!q_cardMode||!q_card)return;
    RECT r={0};HWND ref=q_anchor;
    if(!ref||!IsWindow(ref))ref=FindWindowW(L"Shell_TrayWnd",NULL);
    GetWindowRect(ref,&r);
    MONITORINFO mi={sizeof mi};
    GetMonitorInfoW(MonitorFromWindow(ref,MONITOR_DEFAULTTOPRIMARY),&mi);
    int dpi=(int)GetDpiForWindow(ref);
    q_dpi=dpi>0?dpi:96;
    int w=q_s(376),h=q_s(q_card_height()),gap=q_s(9);
    RECT a=mi.rcWork;
    int x=(r.left+r.right-w)/2, y=r.top-h-gap;
    if(!q_anchor)x=a.right-w-gap;
    if(r.right-r.left<r.bottom-r.top){
        x=r.left<=a.left?a.left+gap:a.right-w-gap;
        y=(r.top+r.bottom-h)/2;
    }else if(r.top<=a.top)y=a.top+gap;
    if(x+w>a.right-gap)x=a.right-gap-w;
    if(x<a.left+gap)x=a.left+gap;
    if(y+h>a.bottom-gap)y=a.bottom-gap-h;
    if(y<a.top+gap)y=a.top+gap;
    SetWindowPos(q_card,HWND_TOPMOST,x,y,w,h,SWP_SHOWWINDOW|SWP_NOACTIVATE);
    InvalidateRect(q_card,NULL,FALSE);
}
static void q_panel(int mode,HWND anchor){
    if(!q_card||(mode!=2&&q_cardMode==2))return;
    if(q_tipAnchor){KillTimer(g_wnd,Q_TOOLTIP);q_tipAnchor=NULL;}
    if(mode!=1&&!anchor)
      for(int j=0;j<MAX_BARS;j++)if(g_bars[j].wnd){anchor=g_bars[j].wnd;break;}
    q_anchor=anchor;q_atRow=0;q_cardMode=mode;
    KillTimer(g_wnd,Q_CLOSE);
    LONG_PTR ex=GetWindowLongPtrW(q_card,GWL_EXSTYLE);
    SetWindowLongPtrW(q_card,GWL_EXSTYLE,mode==2?ex&~(WS_EX_NOACTIVATE|WS_EX_TRANSPARENT):
        ((ex&~WS_EX_TRANSPARENT)|WS_EX_NOACTIVATE|(mode==1?WS_EX_TRANSPARENT:0)));
    q_place();
    if(mode==2){SetForegroundWindow(q_card);SetFocus(q_card);}
    if(mode==3)SetTimer(g_wnd,Q_CLOSE,12000,NULL);
}
static LRESULT CALLBACK q_cardProc(HWND w,UINT m,WPARAM wp,LPARAM lp){
    switch(m){
    case WM_NCHITTEST:if(q_cardMode==1)return HTTRANSPARENT;break;
    case WM_MOUSEACTIVATE:if(q_cardMode!=2)return MA_NOACTIVATE;break;
    case WM_ERASEBKGND:return 1;
    case WM_PAINT:{
        PAINTSTRUCT ps;HDC dc=BeginPaint(w,&ps);RECT r;GetClientRect(w,&r);
        if(r.right&&r.bottom)q_paint(dc,r.right,r.bottom);
        EndPaint(w,&ps);return 0;
    }
    case WM_MOUSEWHEEL:
        if(q_report.n>4){
            q_atRow+=GET_WHEEL_DELTA_WPARAM(wp)>0?-1:1;
            if(q_atRow<0)q_atRow=0;
            if(q_atRow>q_report.n-4)q_atRow=q_report.n-4;
            InvalidateRect(w,NULL,FALSE);
        }
        return 0;
    case WM_KEYDOWN:
        if(wp==VK_ESCAPE)q_hide();
        if(wp==VK_F5||wp==VK_RETURN)q_refresh();
        return 0;
    case WM_CLOSE:q_hide();return 0;
    case WM_ACTIVATE:if(LOWORD(wp)==WA_INACTIVE&&q_cardMode==2)q_hide();return 0;
    case WM_LBUTTONUP:{
        POINT pt={(short)LOWORD(lp),(short)HIWORD(lp)};
        RECT rc=q_rc(267,q_card_height()-46,90,31);
        if(pt.x>q_s(330)&&pt.y<q_s(43)){q_hide();return 0;}
        if(q_cardMode==3)q_panel(2,q_anchor);
        if(PtInRect(&rc,pt))q_refresh();
        return 0;
    }
    case WM_DPICHANGED: if(q_cardMode)PostMessageW(g_wnd,WM_APP+33,0,0);return 0;
    }
    return DefWindowProcW(w,m,wp,lp);
}
static void q_init_ui(void){
    WNDCLASSW wc={0};wc.lpfnWndProc=q_cardProc;wc.hInstance=GetModuleHandleW(NULL);
    wc.hCursor=LoadCursorW(NULL,(LPCWSTR)IDC_ARROW);
    wc.hIcon=LoadIconW(wc.hInstance,MAKEINTRESOURCEW(1));wc.lpszClassName=L"QingBarStatus";
    wc.style=CS_DROPSHADOW;RegisterClassW(&wc);
    q_card=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_TOPMOST|WS_EX_NOACTIVATE,wc.lpszClassName,L"轻栏 · Clash 倍率助手",
            WS_POPUP,0,0,1,1,NULL,NULL,wc.hInstance,NULL);
    HMODULE dwm=sysdll(L"dwmapi.dll");
    if(dwm){
        typedef HRESULT (WINAPI *DWA)(HWND,DWORD,LPCVOID,DWORD);
        DWA set=(DWA)(void*)GetProcAddress(dwm,"DwmSetWindowAttribute");int round=2;
        if(set)set(q_card,33,&round,sizeof round);
        FreeLibrary(dwm);
    }
}
static void q_tooltip(void){
    KillTimer(g_wnd,Q_TOOLTIP);
    HWND w=q_tipAnchor;q_tipAnchor=NULL;
    RECT r;POINT pt;
    if(w&&GetWindowRect(w,&r)&&GetCursorPos(&pt)&&q_hit(w,pt.x-r.left,pt.y-r.top))q_panel(1,w);
}
static DWORD WINAPI q_worker(void *arg){
    HWND w=(HWND)arg;
    SetThreadPriority(GetCurrentThread(),THREAD_PRIORITY_BELOW_NORMAL);
    q_inspect(&q_pending);
    MemoryBarrier();
    PostMessageW(w,WM_QDONE,0,0);return 0;
}
static void q_caption(void){
    wchar_t s[130];
    _snwprintf(s,QLEN(s),L"轻栏  ·  %ls  ·  %d/%d  ·  %02d:%02d:%02d",q_report.title,q_report.low,q_report.all,
        q_report.at.wHour,q_report.at.wMinute,q_report.at.wSecond);s[QLEN(s)-1]=0;
    if(q_card)SetWindowTextW(q_card,s);
    for(int i=0;i<MAX_BARS;i++)if(g_bars[i].wnd)SetWindowTextW(g_bars[i].wnd,s);
}
static void q_refresh(void){
    if(InterlockedCompareExchange(&q_busy,1,0))return;
    if(q_cardMode)InvalidateRect(q_card,NULL,FALSE);
    HANDLE thread=CreateThread(NULL,768*1024,q_worker,g_wnd,STACK_SIZE_PARAM_IS_A_RESERVATION,NULL);
    if(thread)CloseHandle(thread);
    else {q_off(&q_pending,L"无法启动检测，请稍后重试。");q_ready();}
}
static void q_waiting(void){
    ZeroMemory(&q_report,sizeof q_report);q_report.state=Q_WAIT;
    lstrcpyW(q_report.title,L"正在检查倍率");
    lstrcpyW(q_report.reason,L"正在读取本机 Clash 控制器。");
}
static void q_pulse(void){
    if(q_report.state!=Q_WAIT&&q_checkedAt&&GetTickCount64()-q_checkedAt>74000){
        q_off(&q_report,L"上次检查已过期，等待控制器响应。");q_atRow=0;
        q_caption();refresh(1);q_place();
    }
}
static void q_ready(void){
    if(!q_busy)return;
    MemoryBarrier();
    int previous=q_report.state,previousRisk=q_report.risk;
    int changed=previous!=q_pending.state||
        (q_pending.n&&q_report.n&&wcscmp(q_report.rows[0].name,q_pending.rows[0].name))||
        (!previousRisk&&q_pending.risk);
    InterlockedExchange(&q_busy,0);
    if(q_forceAfterWake){q_forceAfterWake=0;q_refresh();return;}
    q_report=q_pending;
    q_checkedAt=GetTickCount64();
    if(changed||q_atRow+4>q_report.n)q_atRow=0;
    SetTimer(g_wnd,Q_STALE,75000,NULL);
    refresh(1);q_caption();
    if(q_cardMode)q_place();
    int bad=q_report.state==Q_OTHER||q_report.state==Q_UNKNOWN;
    if(q_cardMode==3&&!bad&&q_report.state!=Q_OFF)q_hide();
    if(!q_quiet&&q_cardMode!=2&&((bad&&changed)||(q_report.state==Q_OFF&&previous!=Q_OFF&&GetTickCount64()-q_born>40000)))
        q_panel(3,NULL);
}
static void q_start(void){
    q_born=GetTickCount64();q_waiting();
    q_quiet=reg_dword(L"RatioQuiet")!=0;
    q_init_ui();
    load_net();
    SetTimer(g_wnd,Q_TICK,Q_PERIOD,NULL);
    q_refresh();
}
static void q_resume(void){
    q_waiting();q_caption();refresh(1);
    if(q_cardMode)q_place();
    if(q_busy)q_forceAfterWake=1;
    else q_refresh();
    SetTimer(g_wnd,Q_TICK,Q_PERIOD,NULL);
}
static void q_finish(void){
    q_tray_remove();q_hide();
    if(q_card){DestroyWindow(q_card);q_card=NULL;}
}
static int q_clipboard(void){
    HRSRC res=FindResourceW(NULL,MAKEINTRESOURCEW(103),RT_RCDATA);
    HGLOBAL raw=res?LoadResource(NULL,res):NULL;
    const char *bytes=raw?(const char*)LockResource(raw):NULL;
    int n=res?(int)SizeofResource(NULL,res):0;
    if(!bytes||n<=0||n>65536)return 0;
    if(n>=3&&!memcmp(bytes,"\xef\xbb\xbf",3)){bytes+=3;n-=3;}
    int w=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,bytes,n,NULL,0);
    if(!w)return 0;
    HGLOBAL buf=GlobalAlloc(GMEM_MOVEABLE|GMEM_ZEROINIT,(w+1)*sizeof(wchar_t));
    if(!buf)return 0;
    wchar_t *p=GlobalLock(buf);
    if(!p){GlobalFree(buf);return 0;}
    int ok=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,bytes,n,p,w);
    GlobalUnlock(buf);
    if(!ok||!OpenClipboard(g_wnd)){GlobalFree(buf);return 0;}
    ok=EmptyClipboard()&&SetClipboardData(CF_UNICODETEXT,buf);
    CloseClipboard();
    if(!ok)GlobalFree(buf);
    return ok;
}
static void q_menu_items(HMENU h){
    HMENU sub=CreatePopupMenu();
    wchar_t header[120];
    _snwprintf(header,QLEN(header),L"倍率助手    %ls",q_report.title);
    AppendMenuW(sub,MF_STRING,511,L"查看节点与连接");
    AppendMenuW(sub,MF_STRING|(q_busy?MF_GRAYED:0),512,L"立即检查");
    AppendMenuW(sub,MF_STRING|MF_GRAYED,0,L"自动检查间隔    1 分钟");
    AppendMenuW(sub,MF_SEPARATOR,0,NULL);
    AppendMenuW(sub,MF_STRING|(!q_quiet?MF_CHECKED:0),514,L"异常时弹出提醒");
    AppendMenuW(sub,MF_SEPARATOR,0,NULL);
    AppendMenuW(sub,MF_STRING,515,L"复制 0.3x 限制脚本");
    AppendMenuW(h,MF_POPUP,(UINT_PTR)sub,header);
    AppendMenuW(h,MF_SEPARATOR,0,NULL);
}
static int q_action(int cmd){
    switch(cmd){
        case 511:q_panel(2,NULL);q_refresh();return 1;
        case 512:q_refresh();return 1;
        case 514:q_quiet=!q_quiet;reg_set(L"RatioQuiet",q_quiet);return 1;
        case 515:MessageBoxW(g_wnd,q_clipboard()?L"已复制。先在脚本开头填写目标订阅名称，留空不生效。仅适用于静态节点，使用前请备份已有脚本。":L"剪贴板暂时不可用，请稍后重试。",L"倍率助手",MB_OK|MB_ICONINFORMATION);return 1;
        case 516:MessageBoxW(g_wnd,L"轻栏  1.0.4    ·    开源版\n\nClash 0.3x 倍率助手与中文整合 © 2026 umln。\n硬件监控基于 TraySense 1.3，© 2026 DMTWEAKS。\n倍率按本机 Clash 的节点标签和活动连接判断，每分钟检查一次。实际计费以服务商为准。\n\n本程序按 GNU AGPL-3.0 分发，不提供担保。\n右键选择「轻栏源码与许可」查看完整源码及第三方声明。",L"关于轻栏",MB_ICONINFORMATION);return 1;
    }
    return 0;
}
