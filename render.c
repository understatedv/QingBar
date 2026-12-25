#define QB_TEST 1
#define WinMain TestAppEntry
static int q_testFrame=1,q_testDpi=144;
static void q_capture_frame(unsigned long *px, int w,int h);
#include "qingbar.c"
#undef WinMain
static char target[72];
static DWORD success[1024*200],unknown[1024*200];
static int refW, refH, frames,firstPass;
static void write_frame(DWORD *px,int w,int h,const char *stem){
    char nm[148];snprintf(nm,sizeof nm,"build/qa/%s.bmp",stem);
    BITMAPFILEHEADER bf={0};BITMAPINFOHEADER bi={0};
    bf.bfType=0x4D42;bf.bfOffBits=sizeof bf+sizeof bi;bf.bfSize=bf.bfOffBits+w*h*4;
    bi.biSize=sizeof bi;bi.biWidth=w;bi.biHeight=-h;bi.biPlanes=1;bi.biBitCount=32;
    FILE *f=fopen(nm,"wb");if(!f)exit(10);
    fwrite(&bf,sizeof bf,1,f);fwrite(&bi,sizeof bi,1,f);fwrite(px,4,w*h,f);fclose(f);
}
static void q_capture_frame(DWORD *px,int w,int h){
    DWORD bg=g_light?0xdde1d6:0x1c2026;
    DWORD *img=calloc(w*h,sizeof(DWORD));if(!img)exit(11);
    for(int i=0;i<w*h;i++){
        DWORD p=px[i],t=255-(p>>24);
        DWORD c=p&0xffffff;
        for(int sh=0;sh<=16;sh+=8)c+=(((bg>>sh)&255)*t/255)<<sh;
        img[i]=c|0xff000000;
    }
    int gx=SC(4)+SC(16)/2;
    if(bar->ngrp<1||bar->gid[0]!=G_RATIO||!q_hit(bar->wnd,gx,h/2))exit(8);
    if(bar->ngrp>1){
        if(q_hit(bar->wnd,w-8,h/2)||bar->grc[0].right>bar->grc[1].left)exit(9);
        for(int j=1;j<bar->ngrp;j++){
            if(bar->grc[j-1].right>bar->grc[j].left)exit(19);
            if(j==1 && q_hit(bar->wnd,SC(4)+SC(16)+SC(8),h/2))exit(20);
            RECT r=bar->grc[j];if(q_hit(bar->wnd,(r.left+r.right)/2,h/2))exit(12);
        }
    } else if(w!=SC(4)*2+SC(16))exit(13);
    if(w>1024||h>200)exit(14);
    if(target[0])write_frame(img,w,h,target);
    if(firstPass){
        firstPass=0;refW=w;refH=h;memcpy(success,px,w*h*4);
    } else if(w!=refW||h!=refH)exit(15);
    int colors=0,white=0;
    for(int y=0;y<h;y++)for(int x=0;x<w;x++){
        int i=y*w+x;
        if(x>=SC(4)+SC(16)||x<SC(4)){
            if(px[i]!=success[i])exit(16);
            continue;
        }
        DWORD p=px[i];
        if((p>>24)<225)continue;
        int r=(p>>16)&255,g=(p>>8)&255,b=p&255;
        if(r>242&&g>242&&b>242)white++;
        if(q_report.state==Q_GREEN ? (g>r+50&&g>b+35) : (r>175&&g>105&&b<110))colors++;
    }
    if(colors<SC(50)||white<SC(5))exit(17);
    if(q_report.state==Q_UNKNOWN)memcpy(unknown,px,w*h*4);
    if(q_report.state!=Q_GREEN && memcmp(unknown,px,w*h*4))exit(18);
    free(img);frames++;
}
static void card(const char *name){
    q_dpi=q_testDpi;
    HDC dc=CreateCompatibleDC(NULL);int w=q_s(376),h=q_s(q_card_height());
    BITMAPINFO bi={0};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bi.bmiHeader.biWidth=w;bi.bmiHeader.biHeight=-h;
    bi.bmiHeader.biBitCount=32;bi.bmiHeader.biPlanes=1;
    DWORD *px=NULL;HBITMAP bmp=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,(void**)&px,NULL,0);
    HGDIOBJ old=SelectObject(dc,bmp);q_paint(dc,w,h);GdiFlush();
    write_frame(px,w,h,name);SelectObject(dc,old);DeleteObject(bmp);DeleteDC(dc);
}
static void draw(const char *s){lstrcpynA(target,s,sizeof target);bar_draw(1);}
int main(void){
    SetProcessDPIAware();
    bar->wnd=(HWND)(UINT_PTR)1;
    g_mask=7;g_val[M_CPU]=6;g_val[M_CPUT]=59;g_val[M_RAM]=33;g_ok[0]=g_ok[1]=g_ok[2]=1;
    q_report.state=Q_GREEN;q_report.n=0;q_report.active=19;q_report.all=q_report.low=4;g_light=1;
    lstrcpyW(q_report.title,L"当前代理均为 0.3x");lstrcpyW(q_report.mode,L"规则");
    q_report.n=0;q_record(&q_report,"节点 A [0.3X]","默认",0,1);
    q_report.rows[0].count=17;
    q_record(&q_report,"节点 B [0.3X]","视频",0,1);q_report.rows[1].count=2;q_report.at=(SYSTEMTIME){2026,1,4,1,9,30,0,0};
    card("safe-card");
    const int state[]={Q_GREEN,Q_UNKNOWN,Q_OTHER,Q_OFF,Q_IDLE,Q_WAIT};
    const int dpi[]={96,120,144,168,192,216,240,288};
    for(unsigned int d=0;d<sizeof dpi/sizeof *dpi;d++)for(int light=0;light<=1;light++)
    for(int tiny=0;tiny<=1;tiny++)for(int mask=0;mask<3;mask++){
        q_testDpi=dpi[d];bar->compact=tiny;g_light=light;
        g_mask=mask==0?7u:mask==1?0u:1u<<M_RAM;firstPass=1;
        for(int i=0;i<6;i++){
            q_report.state=state[i];
            const char *label="";
            if(mask==0&&q_testDpi==144&&i<2){
                if(!tiny)label=i?(light?"question":"question-dark"):(light?"safe":"safe-dark");
                else if(light)label=i?"small-question":"small-safe";
            }
            if(mask==0&&!tiny&&q_testDpi==96&&light&&i<2)label=i?"question96":"safe96";
            draw(label);
        }
    }
    printf("%d taskbar frames passed. Symbol on left, click area, hardware pixels, widths and colors verified.\n",frames);
    q_testDpi=144;g_light=1;q_report.state=Q_OTHER;
    q_report.low=3; q_report.risk=17; q_report.rows[0].kind=Q_OTHER;lstrcpyW(q_report.rows[0].rate,L"1x");
    lstrcpyW(q_report.rows[0].name,L"节点 C [1X]");lstrcpyW(q_report.title,L"发现非 0.3x 连接");
    card("danger-card");
    return 0;
}
