/* Actual Win32 host and release-process tests. Never switch the input desktop. */
#define WinMain host_entry
#include "../../examples/windows.c"
#undef WinMain
#include <math.h>
#define CHECK(v) do{if(!(v)){fprintf(stderr,"Failed line %d: %s, last=%lu\n",__LINE__,#v,GetLastError());return __LINE__;}}while(0)
static void pump(HWND win) {
    MSG msg;
    InvalidateRect(win,NULL,FALSE);UpdateWindow(win);
    while(PeekMessageW(&msg,NULL,0,0,PM_REMOVE)){TranslateMessage(&msg);DispatchMessageW(&msg);}
}
static int valid(HWND win) {
    RECT area;
    GetClientRect(win,&area);
    BITMAP bmp;
    if(!GetObjectW(bitmap,sizeof bmp,&bmp))return 0;
    printf("client %ld x %ld, bitmap %d x %d, dpi %d, fonts %d, native %d, status %d\n",area.right,area.bottom,canvas_w,canvas_h,bitmap_dpi,font_count,native_glass,failed);
    return canvas_w==area.right&&canvas_h==area.bottom&&bmp.bmWidth==canvas_w&&bmp.bmHeight==canvas_h&&bitmap_dpi==dpi&&font_count>0&&!failed;
}

static LPARAM pt(HWND win,int x,int y){
    POINT p={x,y};ClientToScreen(win,&p);return MAKELPARAM(p.x,p.y);
}
static int press_cap(HWND win,int id,int action) {
    int x=canvas_w-MulDiv(27+40*(id-1),dpi,96),y=MulDiv(22,dpi,96);
    int ht=id==1?HTCLOSE:id==2?HTMAXBUTTON:HTMINBUTTON;
    LPARAM p=pt(win,x,y), click=MAKELPARAM(x,y);
    CHECK(SendMessageW(win,WM_NCHITTEST,0,p)==ht);
    SendMessageW(win,WM_NCMOUSEMOVE,ht,p);
    SendMessageW(win,WM_NCLBUTTONDOWN,ht,p);
    CHECK(caption_down==id&&GetCapture()==win);
    SendMessageW(win,WM_MOUSEMOVE,MK_LBUTTON,MAKELPARAM(125,215));
    if(action==1)SendMessageW(win,WM_LBUTTONUP,0,MAKELPARAM(125,215));
    if(action==2)SendMessageW(win,WM_CANCELMODE,0,0);
    if(action==3)ReleaseCapture();
    if(action==4)SendMessageW(win,WM_KILLFOCUS,0,0);
    if(!action){
        SendMessageW(win,WM_MOUSEMOVE,MK_LBUTTON,click);
        SendMessageW(win,WM_LBUTTONUP,0,click);
    }
    CHECK(!caption_down&&GetCapture()!=win);
    return 0;
}

static HWND release_window;
static BOOL CALLBACK find_release(HWND window, LPARAM pid) {
    DWORD owner=0;
    WCHAR cls[80];
    GetWindowThreadProcessId(window,&owner);
    if(owner==(DWORD)pid && GetClassNameW(window,cls,80) &&
       !lstrcmpW(cls,L"aUILib.MaterialStudio")) release_window=window;
    return TRUE;
}
/* Exercise the shipped EXE from a Unicode path on an inactive desktop. */
static int launch_release(const WCHAR *path, WCHAR *desktop) {
    STARTUPINFOW startup={0};
    PROCESS_INFORMATION process={0};
    startup.cb=sizeof startup;
    startup.lpDesktop=desktop;
    CHECK(CreateProcessW(path,NULL,NULL,NULL,FALSE,0,NULL,NULL,&startup,&process));
    CloseHandle(process.hThread);
    int rc=1;
    for(int i=0;i<150 && !release_window;i++) {
        EnumWindows(find_release,(LPARAM)process.dwProcessId);
        if(WaitForSingleObject(process.hProcess,20)==WAIT_OBJECT_0) break;
    }
    if(release_window) {
        DWORD_PTR reply=0;
        if(SendMessageTimeoutW(release_window,WM_CLOSE,0,0,SMTO_ABORTIFHUNG,2000,&reply) &&
           WaitForSingleObject(process.hProcess,3000)==WAIT_OBJECT_0) {
            DWORD code=1;
            if(GetExitCodeProcess(process.hProcess,&code)) rc=(int)code;
        }
    }
    if(WaitForSingleObject(process.hProcess,0)!=WAIT_OBJECT_0) {
        TerminateProcess(process.hProcess,250);
        WaitForSingleObject(process.hProcess,1000);
    }
    CloseHandle(process.hProcess);
    CHECK(!rc && release_window);
    puts("PASS shipped EXE from Unicode path, created real HWND and exited normally");
    return 0;
}
static BOOL reference_can_blur(void) {
    BOOL composition=FALSE;
    HIGHCONTRASTW contrast={sizeof contrast,0,NULL};
    if(FAILED(DwmIsCompositionEnabled(&composition)) || !composition) return FALSE;
    if(SystemParametersInfoW(SPI_GETHIGHCONTRAST,sizeof contrast,&contrast,0) &&
       (contrast.dwFlags&HCF_HIGHCONTRASTON)) return FALSE;
    DWORD transparency=1,size=sizeof transparency;
    if(RegGetValueW(HKEY_CURRENT_USER,
       L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
       L"EnableTransparency",RRF_RT_REG_DWORD,NULL,&transparency,&size)==ERROR_SUCCESS &&
       !transparency) return FALSE;
    return TRUE;
}
static int backdrop_check(HWND win) {
    CHECK(!!aui_win32_can_blur()==!!reference_can_blur());
    CHECK(!aui_win32_backdrop(NULL,TRUE));
    DWORD type=0;
    if(native_glass) {
        CHECK(SUCCEEDED(DwmGetWindowAttribute(win,38,&type,sizeof type)) && type==3);
        unsigned translucent=0;
        for(int i=0;i<canvas_w*canvas_h;i++) {
            unsigned a=pixels[i]>>24;
            translucent+=a<255;
            CHECK((pixels[i]&255)<=a && ((pixels[i]>>8)&255)<=a && ((pixels[i]>>16)&255)<=a);
        }
        CHECK(translucent>1000);
        configure_backdrop(win,0);refresh(win,1);pump(win);
        CHECK(SUCCEEDED(DwmGetWindowAttribute(win,38,&type,sizeof type)) && type==1);
        for(int i=0;i<canvas_w*canvas_h;i++) CHECK((pixels[i]>>24)==255);
        configure_backdrop(win,1);refresh(win,1);pump(win);
        CHECK(native_glass);
        SendMessageW(win,WM_KEYDOWN,VK_TAB,0);
        SendMessageW(win,WM_KEYDOWN,VK_SPACE,0);
        demo_tick(1000);refresh(win,1);pump(win);
        CHECK(!native_glass);
        SendMessageW(win,WM_KEYDOWN,VK_SPACE,0);
        demo_tick(1000);refresh(win,1);pump(win);
        CHECK(native_glass);
        puts("PASS keyboard focus and toggle through the actual window procedure");
        puts("PASS real DWM Acrylic property, disable/enable, premultiplied alpha, opaque local fallback");
    } else {
        puts("SKIP DWM Acrylic visual mode: unavailable under current OS/settings");
    }
    return 0;
}

int wmain(int argc, WCHAR **argv) {
    CHECK(argc==2);
    WCHAR name[64];wsprintfW(name,L"AUILibTest-%lu",GetCurrentProcessId());
    HDESK orig=GetThreadDesktop(GetCurrentThreadId());
    HDESK desk=CreateDesktopW(name,NULL,NULL,0,GENERIC_ALL,NULL);
    CHECK(desk && SetThreadDesktop(desk));
    HINSTANCE mod=GetModuleHandleW(NULL);
    CHECK(!launch_release(argv[1], name));
    init_dpi();
    CHECK(init_surface());demo_init();
    WNDCLASSW wc={0};wc.style=CS_DBLCLKS;wc.hInstance=mod;wc.lpfnWndProc=window_proc;wc.lpszClassName=L"aUILib.Private";
    CHECK(RegisterClassW(&wc));
    DWORD style=WS_OVERLAPPEDWINDOW;
    RECT box={0,0,MulDiv(880,dpi,96),MulDiv(560,dpi,96)};
    HWND win=CreateWindowExW(0,wc.lpszClassName,L"Isolated test",style,100,100,box.right-box.left,box.bottom-box.top,NULL,NULL,mod,NULL);
    CHECK(win);
    if(window_dpi)dpi=(int)window_dpi(win);
    CHECK(resize_client(win));
    configure_backdrop(win,1);ready=1;
    ShowWindow(win,SW_SHOWNORMAL);pump(win);
    CHECK(valid(win));
    CHECK(!backdrop_check(win));
    RECT outer;
    GetWindowRect(win,&outer);
    LRESULT edge=SendMessageW(win,WM_NCHITTEST,0,MAKELPARAM(outer.right-3,outer.bottom-3));
    printf("native border hit %lld (expected %d)\n",(long long)edge,HTBOTTOMRIGHT);
    CHECK(edge==HTBOTTOMRIGHT);

    CHECK(canvas_w==MulDiv(880,dpi,96)&&canvas_h==MulDiv(560,dpi,96));
    for(int i=1;i<=4;i++)CHECK(!press_cap(win,1,i)&&IsWindow(win));
    CHECK(!press_cap(win,2,0));pump(win);CHECK(IsZoomed(win)&&valid(win));
    RECT work;SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0);
    printf("work area=%ld,%ld-%ld,%ld\n",work.left,work.top,work.right,work.bottom);
    CHECK(work.right-work.left==canvas_w&&work.bottom-work.top==canvas_h);
    CHECK(!press_cap(win,2,0));pump(win);CHECK(!IsZoomed(win)&&valid(win));
    CHECK(!press_cap(win,3,0)&&IsIconic(win));ShowWindow(win,SW_RESTORE);pump(win);
    CHECK(!IsIconic(win)&&valid(win));
    int edges[3][3]={{HTTOPLEFT,HTTOP,HTTOPRIGHT},{HTLEFT,HTCLIENT,HTRIGHT},{HTBOTTOMLEFT,HTBOTTOM,HTBOTTOMRIGHT}};
    for(int i=0;i<3;i++)for(int j=0;j<3;j++){
        int x=j==0?1:j==1?canvas_w/2:canvas_w-1;
        int y=i==0?1:i==1?canvas_h/2:canvas_h-1;
        CHECK(SendMessageW(win,WM_NCHITTEST,0,pt(win,x,y))==edges[i][j]);
    }
    for(int k=0;k<2;k++){
        LPARAM cap=pt(win,canvas_w/2,MulDiv(22,dpi,96));
        CHECK(SendMessageW(win,WM_NCHITTEST,0,cap)==HTCAPTION);
        SendMessageW(win,WM_NCLBUTTONDBLCLK,HTCAPTION,cap);
        pump(win);CHECK(!!IsZoomed(win)==!k);
    }
    puts("PASS frame geometry, all three buttons, drag-out cancellation, focus loss, capture loss, caption double-click, maximize work area");
    int initial_dpi=dpi;
    configure_backdrop(win,0);refresh(win,1);pump(win);
    configure_backdrop(win,1);refresh(win,1);pump(win);
    MINMAXINFO mm={0};
    SendMessageW(win,WM_GETMINMAXINFO,0,(LPARAM)&mm);
    CHECK(mm.ptMinTrackSize.x>=MulDiv(DEMO_MIN_WIDTH,dpi,96));
    CHECK(mm.ptMinTrackSize.y>=MulDiv(DEMO_MIN_HEIGHT,dpi,96));
    printf("min %ldx%ld\n",mm.ptMinTrackSize.x,mm.ptMinTrackSize.y);
    CHECK(SetWindowPos(win,NULL,0,0,mm.ptMinTrackSize.x,mm.ptMinTrackSize.y,SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE));
    pump(win);CHECK(valid(win));
    int was_native=native_glass;
    double scale=fmin(dpi/96.,fmin((canvas_w-24.*dpi/96)/374.,(canvas_h-68.*dpi/96)/484.));
    int tx=canvas_w/2+(int)(130.*scale),ty=MulDiv(52,dpi,96)+(int)(122.*scale);
    SendMessageW(win,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(tx,ty));
    SendMessageW(win,WM_LBUTTONUP,0,MAKELPARAM(tx,ty));
    pump(win);
    CHECK(!was_native||!native_glass);
    demo_tick(1000);refresh(win,1);pump(win);
    CHECK(SetWindowPos(win,NULL,0,0,1060,730,SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE));
    pump(win);CHECK(valid(win));
    int ww=canvas_w,hh=canvas_h;
    ShowWindow(win,SW_MAXIMIZE);pump(win);
    CHECK(IsZoomed(win)&&valid(win));
    ShowWindow(win,SW_RESTORE);pump(win);
    CHECK(!IsZoomed(win)&&valid(win)&&canvas_w==ww&&canvas_h==hh);
    ShowWindow(win,SW_MINIMIZE);CHECK(IsIconic(win)&&!animating);
    ShowWindow(win,SW_RESTORE);pump(win);CHECK(valid(win));
    RECT suggested={105,95,1365,963};
    SendMessageW(win,WM_DPICHANGED,MAKELONG(144,144),(LPARAM)&suggested);
    pump(win);CHECK(valid(win)&&bitmap_dpi==144);
    RECT unchanged;GetWindowRect(win,&unchanged);
    SendMessageW(win,WM_DPICHANGED,MAKELONG(120,120),(LPARAM)&unchanged);
    pump(win);CHECK(valid(win)&&bitmap_dpi==120);
    SendMessageW(win,WM_DPICHANGED,MAKELONG(initial_dpi,initial_dpi),(LPARAM)&unchanged);
    pump(win);CHECK(valid(win)&&bitmap_dpi==initial_dpi);
    HBITMAP old=bitmap;
    CHECK(!resize_surface(10,10,96) && !resize_surface(16385,1,96)&&!resize_surface(8192,8192,96)&&!resize_surface(0,100,96)&&bitmap==old);
    DWORD g0=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
    for(int i=0;i<42;i++){
        CHECK(SetWindowPos(win,NULL,0,0,MulDiv(480+i,dpi,96),MulDiv(500+i,dpi,96),SWP_NOMOVE|SWP_NOACTIVATE|SWP_NOZORDER));
        pump(win);
        CHECK(canvas_w==MulDiv(480+i,dpi,96) && canvas_h==MulDiv(500+i,dpi,96));
        if(i%10==0)printf("%d %lu handles\n",i,GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS));
    }
    host_flush();
    CHECK(valid(win));
    DWORD g1=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
    printf("GDI handles before/after 42 resizes: %lu/%lu\n",g0,g1);
    CHECK(g1<=g0+40);
    for(int i=0;i<42;i++) {
        CHECK(SetWindowPos(win,NULL,0,0,MulDiv(480+i,dpi,96),MulDiv(500+i,dpi,96),SWP_NOMOVE|SWP_NOACTIVATE|SWP_NOZORDER));
        pump(win);
        CHECK(canvas_w==MulDiv(480+i,dpi,96) && canvas_h==MulDiv(500+i,dpi,96));
    }
    DWORD g2=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
    printf("GDI handles after a second 42 resizes: %lu\n",g2);
    CHECK(g2<=g1+2);
    demo_tick(1000);refresh(win,1);pump(win);
    CHECK(!animating);
    CHECK(!press_cap(win,1,0)&&!IsWindow(win));
    demo_dispose();free_surface();
    printf("after release %lu handles\n",GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS));
    CHECK(SetThreadDesktop(orig));
    CloseDesktop(desk);
    puts("private desktop accepted resize, maximize, restore, DPI and failure tests");
    return 0;
}
