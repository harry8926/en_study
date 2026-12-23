#pragma once
// Shown before App construction. Each update marks a completed startup stage.
class StartupSplash {
    HWND window;
    int dpi,percent;
    const wchar_t* stage;
    int px(int n) const {return MulDiv(n,dpi,96);}
    static LRESULT CALLBACK proc(HWND h,UINT msg,WPARAM wp,LPARAM lp) {
        if(msg==WM_NCCREATE)
            SetWindowLongPtrW(h,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(reinterpret_cast<CREATESTRUCTW*>(lp)->lpCreateParams));
        StartupSplash* self=reinterpret_cast<StartupSplash*>(GetWindowLongPtrW(h,GWLP_USERDATA));
        if(msg==WM_ERASEBKGND || msg==WM_CLOSE) return 0;
        if(msg!=WM_PAINT || !self) return DefWindowProcW(h,msg,wp,lp);
        PAINTSTRUCT paint;
        HDC dc=BeginPaint(h,&paint);
        self->draw(h,dc);
        EndPaint(h,&paint);
        return 0;
    }
    void draw(HWND h,HDC dc) {
        RECT r; GetClientRect(h,&r);
        const Palette& theme=themes[0];
        fill(dc,r,theme.navy);
        SetBkMode(dc,TRANSPARENT);
        SetTextColor(dc,white);
        HFONT title=CreateFontW(-px(26),0,0,0,600,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
        HFONT normal=CreateFontW(-px(15),0,0,0,400,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
        HGDIOBJ old=SelectObject(dc,title);
        HICON icon=LoadIconW(GetModuleHandleW(NULL),MAKEINTRESOURCEW(IDI_ENGLISH));
        DrawIconEx(dc,px(30),px(30),icon,px(48),px(48),0,NULL,DI_NORMAL);
        TextOutW(dc,px(94),px(37),L"English Practice",16);
        SelectObject(dc,normal);
        SetTextColor(dc,theme.lavender);
        TextOutW(dc,px(32),px(108),stage,lstrlenW(stage));
        wchar_t value[12]; wsprintfW(value,L"%d%%",percent);
        TextOutW(dc,px(404),px(108),value,lstrlenW(value));
        RECT bar={px(32),px(141),px(448),px(148)};
        fill(dc,bar,blend(theme.navy,white,18));
        bar.right=px(32+416*percent/100);
        fill(dc,bar,theme.gradient);
        SelectObject(dc,old); DeleteObject(normal); DeleteObject(title);
    }
public:
    StartupSplash(HINSTANCE instance):window(NULL),dpi(96),percent(0),stage(L"Starting...") {
        HDC dc=GetDC(NULL); dpi=GetDeviceCaps(dc,LOGPIXELSY); ReleaseDC(NULL,dc);
        WNDCLASSW cls={};
        cls.hInstance=instance; cls.lpfnWndProc=proc; cls.lpszClassName=L"EnglishPractice.Startup";
        cls.hCursor=LoadCursorW(NULL,IDC_APPSTARTING);
        if(!RegisterClassW(&cls)) return;
        RECT area={}; SystemParametersInfoW(SPI_GETWORKAREA,0,&area,0);
        int w=px(480),h=px(184);
        window=CreateWindowExW(WS_EX_TOOLWINDOW,cls.lpszClassName,L"English Practice",WS_POPUP,
            (area.left+area.right-w)/2,(area.top+area.bottom-h)/2,w,h,NULL,NULL,instance,this);
        if(window) {ShowWindow(window,SW_SHOWNOACTIVATE); UpdateWindow(window);}
    }
    void step(int n,const wchar_t* text) {
        percent=n; stage=text;
        if(window) RedrawWindow(window,NULL,NULL,RDW_INVALIDATE|RDW_UPDATENOW);
    }
    void close() {if(window) DestroyWindow(window); window=NULL;}
    ~StartupSplash() {close();}
};
