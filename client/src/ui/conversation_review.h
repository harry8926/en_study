// Final conversation review. Scroll positions and hit targets use logical pixels.
bool expanded;
vector<int> skippedBots, lineOffsets;
struct ReviewHit { int top,bottom,index; bool replay; int left,right; };
vector<ReviewHit> hits[2];

int chatWidth() const {return (silentReview() || showingScore)?(span()-14)*52/100:span();}
void reviewLayout() {
    int w=chatWidth();
    place(ReviewChat,left+10,110,w-20,height-248);
    if(silentReview() || showingScore) place(ReviewScores,left+w+24,110,span()-w-34,height-248);
    InvalidateRect(get(ReviewChat),NULL,FALSE);
    InvalidateRect(get(ReviewScores),NULL,FALSE);
}
int reviewHeight(HDC dc,int w,const wstring& text) {
    RECT r={0,0,px(w),0};
    HGDIOBJ old=SelectObject(dc,textFont(normal,text));
    DrawTextW(dc,text.c_str(),-1,&r,DT_NOPREFIX|DT_WORDBREAK|DT_CALCRECT);
    SelectObject(dc,old);
    return max(22,MulDiv(r.bottom,96,dpi)+4);
}
int textWidth(HDC dc,HFONT face,const wstring& text) {
    SIZE size={};
    HGDIOBJ old=SelectObject(dc,textFont(face,text));
    GetTextExtentPoint32W(dc,text.c_str(),int(text.size()),&size);
    SelectObject(dc,old);
    return MulDiv(size.cx,96,dpi)+1;
}
void reviewText(HDC dc,int x,int& y,int w,const wstring& text,COLORREF color) {
    int h=reviewHeight(dc,w,text);
    label(dc,x,y,w,h,text,normal,color,true);
    y+=h+4;
}
int silentTranscript(HDC dc,int w,int y) {
    label(dc,8,y,w-16,32,L"Your reading",brand,ink); y+=40;
    box(dc,5,y,w-10,74,14,tint);
    label(dc,18,y+9,w-36,22,L"RECOGNIZED",smallFont,muted);
    label(dc,18,y+32,w-36,30,L"No speech detected",bold,amber);
    y+=90;
    label(dc,8,y,w-16,24,L"ORIGINAL",smallFont,muted); y+=30;
    for(int i=0;i<(allLines()?lineCount():1);++i) {
        int index=allLines()?i:turn;
        const Line& l=unit().lines[index];
        label(dc,8,y,32,34,num(index+1),bold,muted);
        drawLineSpeaker(dc,l,px(40),px(y),px(34));
        label(dc,84,y,w-94,34,wide(names[roleOf(l)]),bold,ink);
        y+=40;
        wstring text=wide(l.text);
        if(!l.pinyin.empty()) text+=L"\n"+wide(l.pinyin);
        int h=reviewHeight(dc,w-36,text);
        box(dc,5,y,w-10,h+20,12,paper);
        y+=10; reviewText(dc,18,y,w-36,text,ink); y+=18;
    }
    return y;
}
int reviewChat(HDC dc,int w,int y) {
    if(silentReview()) return silentTranscript(dc,w,y);
    if(!running) {
        label(dc,6,y,w-108,32,L"Conversation",brand,ink);
        box(dc,w-96,y+2,91,28,14,tint);
        label(dc,w-84,y+2,76,28,L"Complete",bold,accent);
        y+=46;
        label(dc,6,y,w-12,22,L"Jump to your reply",smallFont,muted);
        y+=26;
        int linkX=6;
        for(size_t j=0;j<reviews.size();++j) {
            if(linkX+48>w) {y+=36; linkX=6;}
            int line=reviews[j].index;
            box(dc,linkX,y,44,30,9,tint);
            label(dc,linkX+(line<9?17:12),y,30,30,num(line+1),bold,accent);
            ReviewHit jump={y,y+30,line,false,linkX,linkX+44};
            hits[0].push_back(jump);
            linkX+=52;
        }
        y+=44;
    }
    lineOffsets.clear();
    size_t next=0;
    // Between turns the next line is still private, even when previews are enabled.
    int count=running?turn+(turnStage!=Waiting):lineCount();
    for(int i=0;i<count;++i) {
        const Line& l=unit().lines[i];
        const Attempt* a=next<reviews.size() && reviews[next].index==i?&reviews[next++]:NULL;
        bool skip=a?a->skipped:find(skippedBots.begin(),skippedBots.end(),i)!=skippedBots.end();
        lineOffsets.push_back(y);
        bool pending=running && i==turn && turnStage==Announced;
        bool learner=a!=NULL || (pending && mine());
        wstring speaker=wide(names[roleOf(l)]);
        if(learner) speaker=userName.empty()?speaker+L"   / You":userName+L"   / "+speaker;
        // Right-align the learner and keep room for a long name.
        int x=learner?max(6,min(w-190,w-84-textWidth(dc,bold,speaker))):6;
        label(dc,x,y,32,34,num(i+1),bold,muted);
        drawLineSpeaker(dc,l,px(x+32),px(y),px(34));
        label(dc,x+74,y,w-x-74,34,speaker,bold,learner?accent:ink);
        y+=41;
        int pad=min(56,w/8),width=w-pad-30;
        x=learner?pad+14:16;
        bool hide=learner?(running && checked(HideMine)):checked(HideBots);
        wstring original;
        if(!learner && skip) original=L"Skipped";
        else if(hide) original=running?L"\u2582 \u2585 \u2583 \u2586 \u2582 \u2587 \u2584 \u2582":L"Script hidden";
        else if(pending && !checked(learner?MineFirst:BotFirst))
            original=learner?L"Your turn":L"Listen...";
        else {
            original=wide(l.text);
            if(!l.pinyin.empty()) original+=L"\n"+wide(l.pinyin);
        }
        wstring heard;
        if(a) {
            heard=skip?L"Skipped":a->report.heard.empty()?L"No words recognized":wide(a->report.heard);
            if(!a->report.heardPhones.empty()) heard+=L"\n/"+wide(a->report.heardPhones)+L"/";
        }
        int h=reviewHeight(dc,width,original)+24+(a?reviewHeight(dc,width,heard)+82:0);
        wstring summary;
        if(running && a) {
            const Report& r=a->report;
            if(!r.source.empty()) summary=L"Reference    "+wide(r.source)+L"\n";
            summary+=scoreSummary(skip?0:r.score,skip?0:r.match,skip?-1:r.pronunciation,skip?-1:r.similarity);
            h+=reviewHeight(dc,width,summary)+4-34;
        }
        box(dc,x-12,y,width+24,h,13,learner?tint:paper);
        y+=10;
        if(a) {label(dc,x,y,width,21,L"ORIGINAL",smallFont,muted); y+=22;}
        reviewText(dc,x,y,width,original,ink);
        if(a) {
            label(dc,x,y,width,21,L"RECOGNIZED",smallFont,muted); y+=22;
            reviewText(dc,x,y,width,heard,a->report.differences.empty()?ink:amber);
            if(running) {
                reviewText(dc,x,y,width,summary,accent);
                y+=31;
                continue;
            }
            if(!a->audio.empty()) {
                glyph(dc,x,y+5,WordPlay,accent);
                label(dc,x+24,y,width-107,30,L"Play reply",bold,accent);
                ReviewHit play={y,y+30,int(next)-1,true,x,x+width-83}; hits[0].push_back(play);
            }
            label(dc,x+width-80,y,80,30,points(skip?0:a->report.score),bold,accent);
            y+=34;
        }
        y+=31;
    }
    return y;
}
void reviewBar(HDC dc,int w,int& y,const wstring& title,double value,COLORREF color) {
    label(dc,6,y,w-104,24,title,normal,ink);
    label(dc,w-98,y,96,24,points(value),bold,color);
    y+=27;
    box(dc,6,y,w-14,6,3,paper);
    if(value>0) box(dc,6,y,max(6,rounded((w-14)*value/100)),6,3,color);
    y+=16;
}
int reviewScores(HDC dc,int w,int y) {
    int animated=silentReview()?0:int(mark*min<ULONGLONG>(GetTickCount64()-scoredAt,900)/900);
    vector<double> sounds;
    Mistakes mistakes;
    for(size_t i=0;i<reviews.size();++i) {
        const Attempt& a=reviews[i];
        if(!a.skipped && a.report.pronunciation>=0) sounds.push_back(a.report.pronunciation);
        collect(mistakes,a.report,a.index);
    }
    if(running) {
        if(reviews.empty()) {
            reviewText(dc,6,y,w-12,L"Your review will appear after your first reply.",muted);
            return y;
        }
        reviewText(dc,6,y,w-12,L"Your score    "+points(average(scores)),accent);
        if(checked(HideMine)) {
            reviewText(dc,6,y,w-12,L"Corrections will appear when the conversation ends.",muted);
            return y;
        }
    } else {
        {
            Gdiplus::Graphics g(dc);
            g.ScaleTransform(dpi/96.f,dpi/96.f);
            g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
            Gdiplus::Pen base(rgb(outline),6.f),pen(rgb(accent),6.f);
            g.DrawEllipse(&base,10,y+6,76,76);
            g.DrawArc(&pen,10,y+6,76,76,-90.f,animated*3.6f);
        }
        label(dc,25,y+15,54,34,points(animated).substr(0,points(animated).find(L" ")),large,ink);
        label(dc,22,y+45,60,22,L"out of 10",smallFont,muted);
        if(silentReview()) {
            label(dc,102,y+10,w-105,30,L"Your score",brand,ink);
            label(dc,102,y+42,w-105,32,L"No speech detected",normal,amber,true);
            y+=100;
            bool chinese=language()==Language::Mandarin;
            reviewBar(dc,w,y,chinese?L"Character match":L"Word match",0,primaryFill);
            reviewText(dc,6,y,w-12,L"Pronunciation    Not assessed",muted);
            y+=12;
            label(dc,6,y,w-12,32,L"Review mistakes",brand,ink); y+=36;
            reviewText(dc,6,y,w-12,(chinese?L"Missing characters   ":L"Missing words   ")+num(int(last.differences.size())),ink);
            if(expanded) {
                wstring missing;
                for(size_t i=0;i<last.differences.size();++i)
                    missing+=(i?L"  \u00b7  ":L"")+wide(last.differences[i].expected);
                reviewText(dc,6,y,w-12,missing,amber);
            }
            return y+12;
        }
        label(dc,102,y+6,w-104,28,learnerName()+L"'s score",brand,ink);
        label(dc,102,y+34,w-104,22,num(int(reviews.size()))+L" replies",normal,muted);
        label(dc,102,y+56,w-104,22,wide(feedback(rounded(mark/10.))),bold,accent);
        y+=100;
        reviewBar(dc,w,y,language()==Language::Mandarin?L"Character match":L"Word match",average(textScores),primaryFill);
        reviewBar(dc,w,y,L"Pronunciation",average(sounds),accent);
        if(!soundScores.empty()) reviewBar(dc,w,y,L"Sound similarity",average(soundScores),accent);
    }
    if(!expanded) return y;
    label(dc,6,y,w-12,34,L"Review mistakes",brand,ink); y+=39;
    reviewText(dc,6,y,w-12,(language()==Language::Mandarin?L"Character mistakes   ":L"Word mistakes   ")+num(int(mistakes.words.size())),ink);
    reviewText(dc,6,y,w-12,L"Pronunciation flags   "+(mistakes.assessed?num(int(mistakes.phones.size())):wstring(L"not assessed")),ink);
    if(!running && mistakes.assessed) reviewText(dc,6,y,w-12,L"Sounds below 60 / 100 are flagged. Only aligned replies count toward pronunciation.",muted);
    for(size_t n=0;n<reviews.size();++n) {
        const Attempt& a=reviews[running?reviews.size()-1-n:n];
        const Report& r=a.report;
        y+=10;
        box(dc,4,y,w-8,34,9,tint);
        wstring heading=(running?L"Line ":L"Go to line ")+num(a.index+1)+(running?L"":L"   \u2197");
        label(dc,14,y,w-115,34,heading,bold,accent);
        label(dc,w-94,y,86,34,points(a.skipped?0:r.score),bold,accent);
        if(!running) {
            ReviewHit jump={y,y+34,a.index,false,4,w-4}; hits[1].push_back(jump);
        }
        y+=42;
        if(a.skipped) reviewText(dc,8,y,w-16,L"Skipped or silent",muted);
        bool chinese=language()==Language::Mandarin;
        reviewText(dc,8,y,w-16,(chinese?L"Character match   ":L"Word match   ")+points(r.match),ink);
        if(r.differences.empty()) reviewText(dc,8,y,w-16,chinese?L"No character mistakes":L"No word mistakes",muted);
        for(size_t j=0;j<r.differences.size();++j) {
            const Difference& d=r.differences[j];
            wstring edit=(chinese?L"Character ":L"Word ")+num(d.position)+L"   ";
            if(d.heard.empty()) edit+=L"Missing   "+wide(d.expected);
            else if(d.expected.empty()) edit+=L"Extra   "+wide(d.heard);
            else edit+=L"Expected   "+wide(d.expected)+L"   \u2192   Heard   "+wide(d.heard);
            reviewText(dc,8,y,w-16,edit,amber);
        }
        if(r.similarity>=0) reviewText(dc,8,y,w-16,L"Sound similarity   "+points(r.similarity),muted);
        if(english()) reviewText(dc,8,y,w-16,r.pronunciation<0?wstring(L"Pronunciation not assessed"):
            L"Pronunciation   "+points(r.pronunciation),ink);
        for(size_t j=0;j<r.words.size();++j) {
            const Word& word=r.words[j];
            wstring advice;
            for(size_t k=0;k<word.phones.size();++k) {
                const Phone& p=word.phones[k];
                if(p.score()>=60) continue;
                advice+=p.rival.empty()?L"Practice /"+wide(p.ipa)+L"/.  ":L"Compare /"+wide(p.ipa)+L"/ with /"+wide(p.rival)+L"/.  ";
            }
            wstring ipa;
            for(size_t k=0;k<word.phones.size();++k) ipa+=wide(word.phones[k].ipa);
            reviewText(dc,8,y,w-16,wide(word.text)+L"  /"+ipa+L"/   "+num(word.score())+L" / 100",advice.empty()?muted:ink);
            if(advice.empty()) continue;
            int cols=max(1,(w-12)/58),step=(w-12)/cols;
            for(size_t k=0;k<word.phones.size();++k) {
                const Phone& p=word.phones[k];
                if(k && k%cols==0) y+=56;
                int x=6+int(k%cols)*step;
                bool low=p.score()<60;
                box(dc,x,y,step-4,51,8,low?blend(surface,amber,16):tint);
                label(dc,x+6,y+2,step-10,23,L"/"+wide(p.ipa)+L"/",bold,low?amber:accent);
                label(dc,x+9,y+24,step-13,23,num(p.score()),normal,ink);
            }
            y+=58;
            reviewText(dc,8,y,w-16,advice,muted);
        }
    }
    return y+10;
}
void drawReview(HWND pane) {
    PAINTSTRUCT ps;
    HDC dest=BeginPaint(pane,&ps);
    RECT r; GetClientRect(pane,&r);
    if((silentReview() || (finished && !study) || running) && r.right>0 && r.bottom>0) {
        HDC dc=CreateCompatibleDC(dest);
        HBITMAP buffer=CreateCompatibleBitmap(dest,r.right,r.bottom);
        HGDIOBJ old=SelectObject(dc,buffer);
        fill(dc,r,surface);
        int side=GetDlgCtrlID(pane)==ReviewScores;
        hits[side].clear();
        int pos=GetScrollPos(pane,SB_VERT),w=MulDiv(r.right,96,dpi);
        int size=pos+(side?reviewScores(dc,w,-pos):reviewChat(dc,w,-pos));
        SCROLLINFO info={sizeof(info),SIF_RANGE|SIF_PAGE|SIF_DISABLENOSCROLL,0,size-1,UINT(MulDiv(r.bottom,96,dpi))};
        SetScrollInfo(pane,SB_VERT,&info,TRUE);
        if(!side && running && followChat) {
            followChat=false;
            int bottom=max(0,size-int(info.nPage));
            if(bottom!=pos) {
                SetScrollPos(pane,SB_VERT,bottom,TRUE);
                pos=GetScrollPos(pane,SB_VERT);
                fill(dc,r,surface);
                reviewChat(dc,w,-pos);
            }
        }
        BitBlt(dest,0,0,r.right,r.bottom,dc,0,0,SRCCOPY);
        SelectObject(dc,old); DeleteObject(buffer); DeleteDC(dc);
        if(GetScrollPos(pane,SB_VERT)!=pos) InvalidateRect(pane,NULL,FALSE);
    }
    EndPaint(pane,&ps);
}
static LRESULT CALLBACK reviewProc(HWND pane,UINT msg,WPARAM wp,LPARAM lp,UINT_PTR,DWORD_PTR data) {
    App& app=*reinterpret_cast<App*>(data);
    // STATIC treats its scrollbar as client area and turns every click into a notification.
    // Send scrollbar clicks to the default handling, so that the thumb can be dragged.
    if(msg==WM_NCLBUTTONDOWN || msg==WM_NCLBUTTONDBLCLK) app.cancelStudyNext();
    if(msg==WM_NCHITTEST || msg==WM_NCLBUTTONDOWN || msg==WM_NCLBUTTONDBLCLK) return DefWindowProcW(pane,msg,wp,lp);
    // Do not notify the main window: STN_DBLCLK equals CBN_SELCHANGE and would reset the finished conversation.
    if(msg==WM_LBUTTONDOWN || msg==WM_LBUTTONDBLCLK) {app.cancelStudyNext(); return 0;}
    if(msg==WM_ERASEBKGND) return 1;
    if(msg==WM_PAINT) {app.drawReview(pane); return 0;}
    if(msg==WM_MOUSEWHEEL || msg==WM_VSCROLL || msg==WM_KEYDOWN) {
        SCROLLINFO info={sizeof(info),SIF_ALL}; GetScrollInfo(pane,SB_VERT,&info);
        int pos=info.nPos;
        if(msg==WM_MOUSEWHEEL) pos-=GET_WHEEL_DELTA_WPARAM(wp)*66/WHEEL_DELTA;
        else {
            int code=LOWORD(wp);
            if(msg==WM_KEYDOWN) code=wp==VK_UP?SB_LINEUP:wp==VK_DOWN?SB_LINEDOWN:wp==VK_NEXT?SB_PAGEDOWN:wp==VK_PRIOR?SB_PAGEUP:SB_ENDSCROLL;
            if(code==SB_PAGEUP) pos-=info.nPage;
            if(code==SB_PAGEDOWN) pos+=info.nPage;
            if(code==SB_LINEUP) pos-=30;
            if(code==SB_LINEDOWN) pos+=30;
            if(code==SB_THUMBTRACK || code==SB_THUMBPOSITION) pos=info.nTrackPos;
        }
        SetScrollPos(pane,SB_VERT,pos,TRUE);
        if(GetScrollPos(pane,SB_VERT)!=info.nPos) InvalidateRect(pane,NULL,FALSE);
        return 0;
    }
    if(msg==WM_LBUTTONUP && app.finished) {
        SetFocus(pane);
        int x=MulDiv(short(LOWORD(lp)),96,app.dpi);
        int y=MulDiv(short(HIWORD(lp)),96,app.dpi);
        const vector<ReviewHit>& targets=app.hits[GetDlgCtrlID(pane)==ReviewScores];
        for(size_t i=0;i<targets.size();++i) {
            ReviewHit hit=targets[i];
            if(y<hit.top || y>=hit.bottom || x<hit.left || x>=hit.right) continue;
            if(hit.replay) {
                if(app.job==Task::None && hit.index<int(app.reviews.size()))
                    app.begin(Task::Playback,app.reviews[hit.index].audio);
            } else if(hit.index<int(app.lineOffsets.size())) {
                HWND chat=app.get(ReviewChat);
                SetScrollPos(chat,SB_VERT,GetScrollPos(chat,SB_VERT)+app.lineOffsets[hit.index],TRUE);
                InvalidateRect(chat,NULL,FALSE); UpdateWindow(chat);
            }
            break;
        }
        return 0;
    }
    return DefSubclassProc(pane,msg,wp,lp);
}
