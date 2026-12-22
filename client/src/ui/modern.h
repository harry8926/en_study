// Display and input helpers for App. All layout coordinates are in 96-dpi units.
static const int left=278;
HFONT small,brand;
bool editing;
HWND hot;
int span() const {return width-left-32;}
int panel() const {return study?352:292;}
bool preparing() const {return !study&&!running&&!finished;}
void layout() {
    if(!controls.count(Results)) return;
    RECT rc; GetClientRect(window,&rc);
    width=MulDiv(rc.right,96,dpi); height=MulDiv(rc.bottom,96,dpi);
    int x=left,w=span(),bottom=height-72;
    roomLayout();
    int pw=pickerWidth(),py=pickerTop();
    for(int i=0;i<3;i++) place(PickEnglish+i,(width-pw)/2,py+160+100*i,pw,88);
    place(PickLicense,(width+pw)/2-184,py+471,184,44);
    place(Study,14,100,218,46); place(Talk,14,152,218,46);
    for(int i=0;i<int(units.size());i++) place(FirstUnit+i,14,286+i*46,218,42);
    place(LicensePage,14,height-126,218,46);
    place(InstallId,x+41,260,w-212,22);
    place(CopyId,x+w-137,249,110,43);
    place(Activate,x,442,w/2-6,48);
    place(ModelRequest,x+w/2+6,442,w/2-6,48);
    place(ContinuePractice,x,bottom,w,48);
    place(Options,14,height-73,218,46);
    place(LineBox,width-286,33,160,378);
    place(ThemeBox,width-235,32,203,222);
    place(Prev,width-118,33,39,40); place(Next,width-71,33,39,40);
    place(Example,x,288,161,42); place(Replay,x+168,288,121,42);
    place(OpenWave,x+296,288,120,42);
    place(WordBox,x+425,288,w-535,250); place(WordPlay,width-135,288,103,42);
    for(int i=0;i<3;i++) place(Anna+i,x+26+i*102,386,94,44);
    place(Evaluation,x+334,386,w-354,180);
    place(Results,x+16,panel()+16,w-32,height-panel()-160);
    place(MainAction,x,bottom,running?w-293:w,48);
    place(Pause,width-313,bottom,103,48); place(Skip,width-202,bottom,92,48); place(End,width-102,bottom,70,48);
    place(Timer,x+28,186,194,170); place(Seconds,x+264,198,92,20);
    place(HideBots,x+28,246,260,26); place(HideMine,x+312,246,210,26);
    for(int i=0;i<3;i++) place(VoiceA+i,x+38+i*155,416,97,20);
    place(LanguageBox,x+350,487,w-378,42);
    place(Speed,x+38,498,97,20); place(Volume,x+193,498,97,20);
    place(Devices,x,bottom,181,48); place(Done,x+193,bottom,w-193,48);
    InvalidateRect(window,nullptr,TRUE);
}
void updatePage(bool idle) {
    for(int id=PickEnglish;id<=PickLicense;id++) {
        show(id,picking&&!onLicense);
        InvalidateRect(get(id),NULL,FALSE);
    }
    if(picking) {
        for(auto it=controls.begin();it!=controls.end();++it) {
            int id=it->first;
            if(id>=PickEnglish && id<=PickLicense) continue;
            show(id,onLicense && id>=InstallId && id<=ContinuePractice);
        }
        caption(ContinuePractice,L"Back to languages");
        return;
    }
    caption(ContinuePractice,L"Continue practice");
    show(Study,true); show(Talk,true); show(Options,true); show(LicensePage,true);
    for(int i=0;i<int(units.size());i++) show(FirstUnit+i,true);
    enable(LicensePage,idle);
    wstring state=entitlement.activated()?L"License active":entitlement.protectedModels()?L"Activate models":L"Trial  "+entitlement.status();
    caption(LicensePage,state.c_str());
    InvalidateRect(get(LicensePage),NULL,FALSE);
    show(InstallId,onLicense); show(CopyId,onLicense);
    show(Activate,onLicense); show(ModelRequest,onLicense);
    show(ContinuePractice,onLicense&&entitlement.allowed());
    roomPage(idle);
    if(room.visible&&!onLicense) return;
    if(onLicense) {
        for(auto it=controls.begin();it!=controls.end();++it) {
            int id=it->first;
            if(id==Study||id==Talk||id==Options||id>=FirstUnit) {
                enable(id,entitlement.allowed()); InvalidateRect(it->second,NULL,FALSE);
            } else if(id<LicensePage) show(id,false);
        }
        return;
    }
    int idleControls[]={Study,Talk,Options,LineBox,Example,OpenWave};
    for(size_t q=0;q<_countof(idleControls);++q) {int id=idleControls[q]; enable(id,idle); }
    for(int i=0;i<int(units.size());i++) {
        enable(FirstUnit+i,idle); InvalidateRect(get(FirstUnit+i),nullptr,FALSE);
    }
    int navigation[]={Study,Talk,Options,LineBox};
    for(size_t q=0;q<_countof(navigation);++q) {int id=navigation[q]; InvalidateRect(get(id),nullptr,FALSE); }
    show(UnitBox,false);
    int settingsControls[]={Done,Devices,ThemeBox,LanguageBox,Timer,Seconds,HideBots,HideMine,VoiceA,VoiceB,VoiceC,Speed,Volume};
    for(size_t q=0;q<_countof(settingsControls);++q) {int id=settingsControls[q]; show(id,editing); }
    for(int i=0;i<3;i++) enable(VoiceA+i,english());
    enable(Seconds,selected(Timer)==1);
    int studyControls[]={LineBox,Prev,Next,Example,Replay,OpenWave};
    for(size_t q=0;q<_countof(studyControls);++q) {int id=studyControls[q]; show(id,!editing&&study); }
    int wordControls[]={WordBox,WordPlay};
    for(size_t q=0;q<_countof(wordControls);++q) {int id=wordControls[q]; show(id,!editing&&study&&!last.words.empty()); }
    int sessionControls[]={Pause,Skip,End};
    for(size_t q=0;q<_countof(sessionControls);++q) {int id=sessionControls[q]; show(id,!editing&&running); }
    show(Role,false);
    int setupControls[]={Anna,Ben,Clara,Evaluation};
    for(size_t q=0;q<_countof(setupControls);++q) {int id=setupControls[q];
        show(id,!editing&&preparing()&&(id!=Evaluation||english())); InvalidateRect(get(id),nullptr,FALSE);
    }
    show(Results,!editing&&(study?!take.empty():!preparing()));
    show(MainAction,!editing);
    place(MainAction,left,height-72,running?span()-293:span(),48);

}
struct TextRun { LONG start; COLORREF Palette::*color; };
vector<TextRun> runs;
void applyTheme() {
    int index=selected(ThemeBox);
    if(index<0||index>=int(_countof(themes))) return;
    static_cast<Palette&>(*this)=themes[index];
    DeleteObject(pale); DeleteObject(surfaceBrush);
    if(editBrush) DeleteObject(editBrush);
    editColor=blend(surface,accent,7);
    editBrush=CreateSolidBrush(editColor);
    pale=CreateSolidBrush(paper); surfaceBrush=CreateSolidBrush(surface);
    auto output=get(Results);
    SendMessageW(output,EM_SETBKGNDCOLOR,0,surface);
    // Recolor existing feedback without discarding the recording or chat history.
    CHARRANGE saved = {};
    SendMessageW(output,EM_EXGETSEL,0,reinterpret_cast<LPARAM>(&saved));
    for(size_t i=0;i<runs.size();++i) {
        CHARRANGE range = {runs[i].start,i+1<runs.size()?runs[i+1].start:-1L};
        SendMessageW(output,EM_EXSETSEL,0,reinterpret_cast<LPARAM>(&range));
        CHARFORMAT2W fmt = {}; fmt.cbSize=sizeof fmt; fmt.dwMask=CFM_COLOR;
        fmt.crTextColor=this->*runs[i].color;
        SendMessageW(output,EM_SETCHARFORMAT,SCF_SELECTION,reinterpret_cast<LPARAM>(&fmt));
    }
    SendMessageW(output,EM_EXSETSEL,0,reinterpret_cast<LPARAM>(&saved));
    RedrawWindow(window,nullptr,nullptr,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN);
}
wstring optionText(HWND combo,int index) {
    LRESULT n=SendMessageW(combo,CB_GETLBTEXTLEN,index,0);
    if(n==CB_ERR) return wstring();
    wstring text(size_t(n)+1,L' ');
    SendMessageW(combo,CB_GETLBTEXT,index,reinterpret_cast<LPARAM>(&text[0]));
    text.resize(size_t(n));
    return text;
}
void drawOption(DRAWITEMSTRUCT& d) {
    if(d.itemID==UINT(-1)||(d.itemState&ODS_COMBOBOXEDIT)) return;
    bool chosen=d.itemState&ODS_SELECTED;
    fill(d.hDC,d.rcItem,chosen?tint:surface);
    RECT r=d.rcItem;
    r.left+=px(12); r.right-=px(6);
    if(d.CtlID==ThemeBox&&d.itemID<_countof(themes)) {
        int y=(r.top+r.bottom)/2;
        fill(d.hDC,bounds(r.left,y-px(7),r.left+px(14),y+px(7)),themes[d.itemID].primaryFill);
        r.left+=px(24);
    }
    auto old=SelectObject(d.hDC,chosen?bold:normal);
    SetBkMode(d.hDC,TRANSPARENT); SetTextColor(d.hDC,chosen?accent:ink);
    auto text=optionText(d.hwndItem,int(d.itemID));
    DrawTextW(d.hDC,text.c_str(),-1,&r,DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX|DT_END_ELLIPSIS);
    SelectObject(d.hDC,old);
}
void paintCheck(HWND check,HDC dc) {
    RECT r; GetClientRect(check,&r);
    fill(dc,r,surface);
    bool on=checked(GetDlgCtrlID(check));
    bool focus=GetFocus()==check;
    COLORREF border=on?primaryFill:focus||hot==check?accent:outline;
    box(dc,1,2,40,22,11,border);
    box(dc,on?21:3,4,18,18,9,on?white:surface);
    wchar_t text[96] = {};
    GetWindowTextW(check,text,96);
    label(dc,50,0,MulDiv(r.right,96,dpi)-50,26,text,normal,focus?accent:ink);
}
void paintCombo(HWND combo,HDC dc) {
    RECT r; GetClientRect(combo,&r);
    int w=MulDiv(r.right,96,dpi),h=MulDiv(r.bottom,96,dpi),id=GetDlgCtrlID(combo);
    int index=selected(id);
    bool focus=GetFocus()==combo, enabled=IsWindowEnabled(combo);
    bool expanded=SendMessageW(combo,CB_GETDROPPEDSTATE,0,0)!=0;
    bool highlighted=enabled&&(focus||hot==combo||expanded);
    fill(dc,r,id==Timer||id==Evaluation||id==RoomList?surface:paper);
    int border=focus?2:1;
    box(dc,0,0,w-1,h-1,11,highlighted?accent:outline);
    box(dc,border,border,w-1-2*border,h-1-2*border,11-border,highlighted?tint:surface);
    int x=13;
    if(id==ThemeBox) {
        box(dc,x,h/2-8,16,16,8,primaryFill);
        x+=24;
    }
    auto text=id==LineBox?L"Line "+num(index+1)+L" of "+num(int(unit().lines.size())):optionText(combo,index);
    label(dc,x,0,w-x-32,h,text,id==Evaluation?normal:bold,enabled?ink:muted);
    Gdiplus::Graphics g(dc); g.ScaleTransform(dpi/96.f,dpi/96.f);
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    Gdiplus::Pen pen(rgb(enabled?accent:muted),2.f);
    int y=h/2,delta=expanded?-2:2;
    g.DrawLine(&pen,w-24,y-delta,w-19,y+delta);
    g.DrawLine(&pen,w-19,y+delta,w-14,y-delta);
}
// Keep the system list popup, keyboard, focus and selection behavior.
static LRESULT CALLBACK controlProc(HWND h,UINT msg,WPARAM wp,LPARAM lp,UINT_PTR id,DWORD_PTR data) {
    auto app=reinterpret_cast<App*>(data);
    if(msg==WM_ERASEBKGND) return 1;
    if(msg==WM_PAINT||msg==WM_PRINTCLIENT) {
        PAINTSTRUCT ps = {};
        HDC dc=msg==WM_PAINT?BeginPaint(h,&ps):reinterpret_cast<HDC>(wp);
        if(GetDlgCtrlID(h)==HideBots||GetDlgCtrlID(h)==HideMine) app->paintCheck(h,dc);
        else app->paintCombo(h,dc);
        if(msg==WM_PAINT) EndPaint(h,&ps);
        return 0;
    }
    if(msg==WM_NCDESTROY) RemoveWindowSubclass(h,controlProc,id);
    auto result=DefSubclassProc(h,msg,wp,lp);
    if(msg==WM_SETFOCUS||msg==WM_KILLFOCUS||msg==CB_SETCURSEL||msg==WM_ENABLE||
       msg==BM_SETCHECK||msg==WM_KEYDOWN||msg==WM_LBUTTONUP||msg==CB_SHOWDROPDOWN)
        InvalidateRect(h,nullptr,FALSE);
    return result;
}
void hover() {
    POINT p; GetCursorPos(&p);
    auto h=WindowFromPoint(p);
    if(GetParent(h)!=window) h=nullptr;
    if(h==hot) return;
    if(hot) InvalidateRect(hot,nullptr,FALSE);
    hot=h;
    if(hot) InvalidateRect(hot,nullptr,FALSE);
}
static Gdiplus::Color rgb(COLORREF c) {
    return Gdiplus::Color(GetRValue(c),GetGValue(c),GetBValue(c));
}
void box(HDC dc,int x,int y,int w,int h,int radius,COLORREF color,bool hero=false) {
    using namespace Gdiplus;
    Graphics g(dc);
    g.ScaleTransform(dpi/96.f,dpi/96.f);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    GraphicsPath path;
    int d=radius*2;
    path.AddArc(x,y,d,d,180,90); path.AddArc(x+w-d,y,d,d,270,90);
    path.AddArc(x+w-d,y+h-d,d,d,0,90); path.AddArc(x,y+h-d,d,d,90,90);
    path.CloseFigure();
    if(hero) {
        LinearGradientBrush brush(Point(x,y),Point(x+w,y+h),rgb(color),rgb(gradient));
        g.FillPath(&brush,&path);
        g.SetClip(&path);
        SolidBrush glow(Color(17,255,255,255));
        g.FillEllipse(&glow,x+w-183,y-163,310,310);
        g.FillEllipse(&glow,x+w-128,y+68,230,230);
    } else {
        SolidBrush brush(rgb(color)); g.FillPath(&brush,&path);
    }
}
void glyph(HDC dc,int x,int y,int id,COLORREF color) {
    using namespace Gdiplus;
    Graphics g(dc); g.ScaleTransform(dpi/96.f,dpi/96.f);
    g.TranslateTransform(float(x),float(y)); g.SetSmoothingMode(SmoothingModeAntiAlias);
    Pen pen(rgb(color),1.8f); pen.SetLineCap(LineCapRound,LineCapRound,DashCapRound);
    auto stroke=[&](int a,int b,int c,int d){g.DrawLine(&pen,a,b,c,d);};
    if(id==Study) {
        for(int i=1;i<=10;i+=9) g.DrawRectangle(&pen,i,3,9,14);
        stroke(10,17,10,19);
    } else if(id==Talk) {
        stroke(2,3,18,3);stroke(18,3,18,15);stroke(18,15,9,15);stroke(9,15,4,19);
        stroke(4,19,4,15);stroke(4,15,2,15);stroke(2,15,2,3);stroke(6,9,14,9);
    } else if(id==Options) {
        for(int i=5;i<=14;i+=9) {
            int k=19-i; stroke(2,i,k-3,i);stroke(k+3,i,18,i);g.DrawEllipse(&pen,k-2,i-2,4,4);
        }
    } else if(id==Example) {
        g.DrawArc(&pen,2,2,16,16,180,180);
        for(int i=2;i<=14;i+=12) g.DrawRectangle(&pen,i,10,4,7);
    } else if(id==Replay) {
        for(int i=-2;i<=2;i++) {int a=3+((i+2)*3)%7;stroke(10+4*i,10-a,10+4*i,10+a);}
    } else {
        g.DrawEllipse(&pen,1,1,18,18);stroke(5,10,9,14);stroke(9,14,15,7);
    }
}
void label(HDC dc,int x,int y,int w,int h,const wstring& s,HFONT face,COLORREF color,bool wrap=false) {
    RECT r = {px(x),px(y),px(x+w),px(y+h)};
    auto old=SelectObject(dc,face); SetTextColor(dc,color); SetBkMode(dc,TRANSPARENT);
    DrawTextW(dc,s.c_str(),-1,&r,DT_NOPREFIX|DT_END_ELLIPSIS|(wrap?DT_WORDBREAK:DT_SINGLELINE|DT_VCENTER));
    SelectObject(dc,old);
}
int pickerWidth() const {return min(736,width-80);}
int pickerTop() const {return max(14,(height-588)/2);}
void paintPicker(HDC dc) {
    int w=pickerWidth(),x=(width-w)/2,y=pickerTop();
    box(dc,x,y,w,145,22,blend(primaryFill,navy,27),true);
    label(dc,x+30,y+19,w-60,24,L"ENGLISH PRACTICE    /    FAMILY ALBUM",small,white);
    label(dc,x+30,y+48,w-60,40,L"Choose a practice language",title,white);
    label(dc,x+30,y+92,w-60,30,L"Select a language to open Study and Conversation.",normal,white);
    wstring state=!licenseError.empty()?L"License unavailable":entitlement.status();
    if(!entitlement.activated() && entitlement.allowed()) state=L"Trial   /   "+state;
    label(dc,x+4,y+471,w-206,44,state,bold,ink);
    wstring message=licenseError.empty()?pickerMessage:licenseError;
    bool warning=!message.empty();
    if(!warning) message=entitlement.languages()==licensing::AllLanguages?
        L"You can switch languages later in Settings.":
        L"Select a locked language to see activation options.";
    label(dc,x+4,y+539,w-8,46,message,normal,warning?amber:muted,true);
}
void drawLanguage(HDC dc,int index,int w,int h,bool over,bool focus) {
    const wchar_t* codes[]={L"EN",L"RU",L"ZH"};
    const wchar_t* details[]={L"LibriTTS   /   Pronunciation and word matching",
        L"Irina   /   Word matching",L"Huayan   /   Character matching"};
    bool allowed=entitlement.permits(index);
    COLORREF color=allowed?accent:amber;
    int edge=focus?2:1;
    box(dc,0,0,w-1,h-1,16,focus||over?color:outline);
    box(dc,edge,edge,w-1-edge*2,h-1-edge*2,16-edge,over?blend(surface,color,7):surface);
    box(dc,21,17,54,54,15,blend(surface,color,13));
    label(dc,36,17,40,54,codes[index],brand,color);
    label(dc,95,11,w-270,34,licensing::languageNames(BYTE(1<<index)),large,ink);
    label(dc,95,46,w-258,26,details[index],normal,muted);
    box(dc,w-144,25,121,38,12,allowed?primaryFill:blend(surface,color,12));
    label(dc,w-120,25,92,38,allowed?L"Open     \u2192":L"Locked   \u203a",bold,allowed?white:color);
}
void drawButton(DRAWITEMSTRUCT& d) {
    int id=int(d.CtlID),w=MulDiv(d.rcItem.right,96,dpi),h=MulDiv(d.rcItem.bottom,96,dpi);
    bool unitButton=id>=FirstUnit,nav=unitButton||id==Study||id==Talk||id==Options||id==LicensePage||id==TestRoom;
    bool role=id>=Anna&&id<=Clara;
    bool active=role?id-Anna==selected(Role):unitButton?id-FirstUnit==selected(UnitBox):id==(room.visible?TestRoom:onLicense?LicensePage:editing?Options:study?Study:Talk);
    bool primary=id==RoomAction||id==MainAction||id==Activate||id==ContinuePractice||id==Done||(!unitButton&&active);
    bool disabled=d.itemState&ODS_DISABLED,over=!disabled&&(hot==d.hwndItem||d.itemState&ODS_SELECTED);
    COLORREF bg=nav?(active?blend(navy,primaryFill,45):over?blend(navy,white,10):navy):over?tint:surface;
    if(primary) bg=disabled?blend(primaryFill,navy,35):over?blend(primaryFill,navy,21):primaryFill;
    COLORREF fg=primary||active?white:nav?lavender:disabled?muted:accent;
    if(role&&!active&&!over) bg=paper;
    auto dc=d.hDC; fill(dc,d.rcItem,nav?navy:(role||id==CopyId||id==RoomLibrary||id==RoomRefresh)?surface:paper);
    bool focus=(d.itemState&ODS_FOCUS)&&!(d.itemState&ODS_NOFOCUSRECT);
    if(id>=PickEnglish && id<=PickChinese) {
        drawLanguage(dc,id-PickEnglish,w,h,over,(d.itemState&ODS_FOCUS)!=0);
        return;
    }
    int edge=focus?2:(!nav&&!primary?1:0);
    if(edge) box(dc,0,0,w-1,h-1,11,focus?(primary||nav?lavender:accent):over?accent:outline);
    box(dc,edge,edge,w-1-edge*2,h-1-edge*2,11-edge,bg);
    wchar_t text[128] = {}; GetWindowTextW(d.hwndItem,text,128);
    if(nav) {
        if(unitButton) {
            box(dc,10,8,29,28,8,active?primaryFill:blend(navy,white,10));
            label(dc,16,8,25,28,L"0"+num(id-FirstUnit+1),small,fg);
        } else glyph(dc,14,13,id,fg);
        label(dc,49,0,w-53,h,text,unitButton?normal:bold,fg);
    } else {
        bool icon=id==Example||id==Replay;
        if(icon) glyph(dc,9,(h-20)/2,id,fg);
        RECT r=d.rcItem; if(icon) r.left+=px(31);
        auto old=SelectObject(dc,(id==Prev||id==Next)?large:primary?brand:bold);
        SetTextColor(dc,fg); SetBkMode(dc,TRANSPARENT);
        DrawTextW(dc,text,-1,&r,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX);
        SelectObject(dc,old);
    }
}
void field(HDC dc,int id,int x,int y,int w,int h) {
    bool active=GetFocus()==get(id);
    int pad=active?2:1;
    box(dc,x,y,w,h,10,active?accent:outline);
    box(dc,x+pad,y+pad,w-pad*2,h-pad*2,10-pad,editColor);
}
void paintLicense(HDC dc) {
    int x=left,w=span();
    label(dc,x,20,w,22,L"ENGLISH PRACTICE",small,accent);
    label(dc,x,43,w,40,L"Offline activation",title,ink);
    box(dc,x,100,w,305,18,surface);
    label(dc,x+28,121,w-56,34,licenseError.empty()?entitlement.status():L"License unavailable",large,ink);
    wstring info=!licenseError.empty()?L"Check your license or import a replacement for this installation.":
        entitlement.activated()?L"Licensed: "+licensing::languageNames(entitlement.languages()):
        entitlement.protectedModels()?L"Encrypted models require a license for this Windows account.":
        entitlement.allowed()?L"Your 30-day trial includes every lesson and scoring mode.":
        L"Trial unavailable or expired. Activate to continue practicing.";
    label(dc,x+28,165,w-56,29,info,normal,muted);
    label(dc,x+28,211,w-56,28,L"Installation ID",bold,ink);
    field(dc,InstallId,x+28,249,w-181,43);
    label(dc,x+28,317,w-56,72,entitlement.protectedModels()?
        L"For encrypted English, export a model request. For Russian or Chinese alone, send the installation ID to your issuer.":entitlement.activated()?
        L"To add a language, send this ID to your issuer and request a replacement license for all your languages.":
        L"Send this ID to your license issuer. Save the signed .lic file on this computer, then select Open license file.",normal,muted,true);
    label(dc,x,515,w,55,licenseMessage,normal,entitlement.activated()?accent:amber,true);
}
void paintSettings(HDC dc) {
    int x=left,w=span();
    label(dc,x,20,w,22,L"PREFERENCES",small,accent);
    label(dc,x,43,w,40,L"Settings",title,ink);
    label(dc,width-306,32,70,42,L"Theme",bold,muted);
    box(dc,x,100,w,200,18,surface);
    label(dc,x+28,115,w-56,32,L"Conversation",large,ink);
    label(dc,x+28,154,200,26,L"Reply timer",bold,muted);
    label(dc,x+254,154,235,26,L"Fixed time (1\u20133600 s)",bold,muted);
    box(dc,x,319,w,232,18,surface);
    label(dc,x+28,337,w-56,32,L"Piper voices",large,ink);
    label(dc,x+205,340,w-240,30,english()?L"Speaker IDs from 0 to 903":L"One voice for all three roles",normal,muted);
    for(int i=0;i<3;i++) label(dc,x+28+i*155,378,145,24,wide(names[i]),bold,muted);
    label(dc,x+28,460,155,25,L"Speed (50\u2013150%)",bold,muted);
    label(dc,x+183,460,176,25,L"Volume (0\u2013100%)",bold,muted);
    label(dc,x+350,460,w-378,25,L"Practice language",bold,muted);
    field(dc,Seconds,x+254,190,112,36);
    for(int i=0;i<3;i++) field(dc,VoiceA+i,x+28+i*155,408,117,36);
    field(dc,Speed,x+28,490,117,36); field(dc,Volume,x+183,490,117,36);
    label(dc,x,height-116,132,34,L"Test server",bold,muted);
    field(dc,ServerUrl,x+140,height-119,w-146,39);
}
void paintLesson(HDC dc) {
    int x=left,w=span(),top=panel(),n=int(unit().lines.size());
    label(dc,x,19,w,23,(study?L"STUDY":wstring(L"CONVERSATION"))+L"    /    UNIT 0"+num(selected(UnitBox)+1),small,accent);
    label(dc,x,42,w-(study?263:0),40,wide(unit().title),title,ink);
    box(dc,x,100,w,168,20,blend(primaryFill,navy,23),true);
    wstring heading=study?L"READ ALOUD    /    "+wide(names[line().role]):finished?L"SESSION COMPLETE":
        !running?L"FAMILY ALBUM    /    "+num(n)+L" LINES":
        (mine()?L"YOUR TURN":wide(names[line().role]))+L"    \u00b7    "+num(turn+1)+L" / "+num(n);
    label(dc,x+26,117,w-56,28,heading,bold,blend(white,gradient,16));
    wstring prompt;
    if(finished) {
        auto elapsed=GetTickCount64()-scoredAt;
        int value=int(mark*min<ULONGLONG>(elapsed,900)/900);
        prompt=num(value)+L" / 10    "+wide(feedback(mark))+L"    \u00b7    Best "+num(personal)+L"/10";
    } else if(study || (running && !hidden())) prompt=wide(line().text);
    else if(!running) prompt=wide(unit().summary);
    if(study && !finished) {
        label(dc,x+26,144,w-182,52,prompt,w>=749?large:bold,white,true);
        label(dc,x+26,196,w-182,41,english()?wide(speech->pronunciation(line().text)):language()==Language::Russian?L"Russian  /  Irina":L"Mandarin Chinese  /  Huayan",normal,white,true);
    } else if(!prompt.empty()) label(dc,x+26,155,w-200,76,prompt,large,white,true);
    int count=job!=Task::None && control.audioActive() ? (prompt.empty()?36:19) : 0;
    for(int i=0;i<count;i++) {
        int a=4+bars[36-count+i]/4;
        box(dc,(prompt.empty()?x+30:x+w-159)+7*i,181-a,4,2*a,2,blend(white,gradient,24));
    }
    for(int i=0;i<n;i++) {
        int step=(w-48)/n;
        box(dc,x+26+i*step,238,step-5,5,2,i<=turn&&!preparing()?RGB(255,218,122):blend(gradient,white,38));
    }
    if(IsWindowVisible(get(Results))) {
        box(dc,x,top,w,height-top-128,18,GetFocus()==get(Results)?accent:outline);
        box(dc,x+2,top+2,w-4,height-top-132,16,surface);
    } else box(dc,x,top,w,height-top-128,18,surface);
    if(study&&take.empty()) {
        label(dc,x+25,top+13,w-45,35,L"Practice this line",brand,ink);
        const wchar_t* steps[]={L"Listen",L"Speak",L"Review"};
        const wchar_t* hints[]={L"Hear the example and follow the rhythm.",L"Read aloud, then submit your recording.",english()?L"Check scores and replay difficult words.":L"Compare the transcript and replay your voice."};
        int gap=min(62,(height-top-185)/3);
        for(int i=0;i<3;i++) {
            int y=top+52+i*gap;
            box(dc,x+24,y,36,36,11,i==2?blend(surface,amber,14):tint);
            glyph(dc,x+32,y+8,i==0?Example:i==1?Replay:Done,i==2?amber:accent);
            label(dc,x+75,y,93,36,steps[i],bold,ink);
            label(dc,x+166,y,w-180,36,hints[i],normal,muted);
        }
    } else if(preparing()) {
        label(dc,x+26,top+15,w-56,35,L"Set up your conversation",brand,ink);
        label(dc,x+26,top+65,190,25,L"Your role",bold,muted);
        label(dc,x+334,top+65,235,25,L"Evaluation",bold,muted);
        if(!english()) label(dc,x+334,top+94,w-354,40,language()==Language::Russian?L"Word match":L"Character match",bold,accent);
        label(dc,x+26,top+149,w-54,60,L"The microphone opens on your turns. Wait for Listening, then speak. Submit your reply or wait for the timer.",normal,muted,true);
        if(height>702 && mode()==Mode::Advanced)
            label(dc,x+26,top+213,w-54,48,L"Advanced scoring analyzes up to 15 seconds per line.",normal,accent,true);
    }
    label(dc,x,height-115,w,44,status,normal,muted,true);
}
void paint() {
    PAINTSTRUCT ps; auto dest=BeginPaint(window,&ps);
    RECT rc; GetClientRect(window,&rc);
    auto dc=CreateCompatibleDC(dest);
    auto bitmap=CreateCompatibleBitmap(dest,rc.right,rc.bottom);
    auto previous=SelectObject(dc,bitmap);
    FillRect(dc,&rc,pale);
    if(picking&&!onLicense) paintPicker(dc);
    else {
    fill(dc,bounds(0,0,px(246),rc.bottom),navy);
    auto icon=LoadImageW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(IDI_ENGLISH),IMAGE_ICON,px(46),px(46),LR_SHARED);
    DrawIconEx(dc,px(20),px(25),static_cast<HICON>(icon),px(46),px(46),0,nullptr,DI_NORMAL);
    wchar_t product[64] = {};
    LoadStringW(GetModuleHandleW(nullptr),IDS_PRODUCT,product,64);
    label(dc,76,23,168,26,product,brand,white);
    box(dc,78,57,8,8,4,RGB(82,222,184));
    label(dc,94,50,146,22,room.signedIn()?L"Signed in":L"Offline",normal,lavender);
    if(!picking) label(dc,27,253,195,30,L"FAMILY ALBUM",small,lavender);
    fill(dc,bounds(px(22),px(height-138),px(224),px(height-137)),blend(navy,white,15));
    if(room.visible&&!onLicense) paintRoom(dc); else if(onLicense) paintLicense(dc); else if(editing) paintSettings(dc); else paintLesson(dc);
    }
    BitBlt(dest,0,0,rc.right,rc.bottom,dc,0,0,SRCCOPY);
    SelectObject(dc,previous); DeleteObject(bitmap); DeleteDC(dc); EndPaint(window,&ps);
}
