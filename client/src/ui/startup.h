#pragma once
// Shown before App construction. Each update marks a completed startup stage.
class StartupSplash {
    HWND window;
    int dpi,percent;
    const wchar_t* stage;
    int px(int n) const {return MulDiv(n,dpi,UI_STANDARD_DPI);}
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
        HFONT title=CreateFontW(-px(UI_SPLASH_TITLE_FONT),0,0,0,FW_SEMIBOLD,0,0,0,DEFAULT_CHARSET,0,0,
                                CLEARTYPE_QUALITY,0,UI_FONT_FAMILY);
        HFONT normal=CreateFontW(-px(UI_SPLASH_FONT),0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,
                                 CLEARTYPE_QUALITY,0,UI_FONT_FAMILY);
        HGDIOBJ old=SelectObject(dc,title);
        HICON icon=LoadIconW(GetModuleHandleW(NULL),MAKEINTRESOURCEW(IDI_ENGLISH));
        DrawIconEx(dc,px(UI_SPLASH_ICON_LEFT),px(UI_SPLASH_ICON_TOP),icon,px(UI_SPLASH_ICON_SIZE),
                   px(UI_SPLASH_ICON_SIZE),0,NULL,DI_NORMAL);
        TextOutW(dc,px(UI_SPLASH_TITLE_LEFT),px(UI_SPLASH_TITLE_TOP),uiText(IDS_PRODUCT),
                 lstrlenW(uiText(IDS_PRODUCT)));
        SelectObject(dc,normal);
        SetTextColor(dc,theme.lavender);
        TextOutW(dc,px(UI_SPLASH_PADDING),px(UI_SPLASH_TEXT_TOP),stage,lstrlenW(stage));
        wchar_t value[PERCENT_BUFFER_LETTERS]; wsprintfW(value,L"%d%%",percent);
        TextOutW(dc,px(UI_SPLASH_PERCENT_LEFT),px(UI_SPLASH_TEXT_TOP),value,lstrlenW(value));
        RECT bar={px(UI_SPLASH_PADDING),px(UI_SPLASH_BAR_TOP),px(UI_SPLASH_WIDTH-UI_SPLASH_PADDING),
                  px(UI_SPLASH_BAR_TOP+UI_SPLASH_BAR_HEIGHT)};
        fill(dc,bar,blend(theme.navy,white,UI_SPLASH_BAR_COLOR_PERCENT));
        bar.right=px(UI_SPLASH_PADDING+(UI_SPLASH_WIDTH-2*UI_SPLASH_PADDING)*percent/100);
        fill(dc,bar,theme.gradient);
        SelectObject(dc,old); DeleteObject(normal); DeleteObject(title);
    }
public:
    StartupSplash(HINSTANCE instance):window(NULL),dpi(UI_STANDARD_DPI),percent(0),stage(uiText(IDS_STARTING)) {
        HDC dc=GetDC(NULL); dpi=GetDeviceCaps(dc,LOGPIXELSY); ReleaseDC(NULL,dc);
        WNDCLASSW cls={};
        cls.hInstance=instance; cls.lpfnWndProc=proc; cls.lpszClassName=L"EnglishPractice.Startup";
        cls.hCursor=LoadCursorW(NULL,IDC_APPSTARTING);
        if(!RegisterClassW(&cls)) return;
        RECT area={}; SystemParametersInfoW(SPI_GETWORKAREA,0,&area,0);
        int w=px(UI_SPLASH_WIDTH),h=px(UI_SPLASH_HEIGHT);
        window=CreateWindowExW(WS_EX_TOOLWINDOW,cls.lpszClassName,uiText(IDS_PRODUCT),WS_POPUP,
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
