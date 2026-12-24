// Final conversation review. Scroll positions and hit targets use logical pixels.
bool expanded;
vector<int> skippedBots, lineOffsets;
struct ReviewHit { int top,bottom,index; bool replay; int left,right; };
vector<ReviewHit> hits[2];

int chatWidth() const {return (silentReview() ||
                               showingScore)?(span()-UI_REVIEW_PANE_GAP)*UI_REVIEW_CHAT_WIDTH_PERCENT/100:span();}
void reviewLayout() {
    int w=chatWidth();
    place(ReviewChat,left+UI_REVIEW_PANE_PADDING,UI_REVIEW_PANE_TOP,w-2*UI_REVIEW_PANE_PADDING,
          height-UI_REVIEW_PANE_HEIGHT_MARGIN);
    if(silentReview() || showingScore) place(ReviewScores,left+w+UI_REVIEW_PANE_GAP+UI_REVIEW_PANE_PADDING,
                                             UI_REVIEW_PANE_TOP,span()-w-UI_REVIEW_PANE_GAP-2*UI_REVIEW_PANE_PADDING,height-UI_REVIEW_PANE_HEIGHT_MARGIN);
    InvalidateRect(get(ReviewChat),NULL,FALSE);
    InvalidateRect(get(ReviewScores),NULL,FALSE);
}
int reviewHeight(HDC dc,int w,const wstring& text) {
    RECT r={0,0,px(w),0};
    HGDIOBJ old=SelectObject(dc,textFont(normal,text));
    DrawTextW(dc,text.c_str(),-1,&r,DT_NOPREFIX|DT_WORDBREAK|DT_CALCRECT);
    SelectObject(dc,old);
    return max(UI_REVIEW_TEXT_MIN_HEIGHT,TO_LOGICAL(r.bottom)+UI_REVIEW_TEXT_EXTRA_HEIGHT);
}
int textWidth(HDC dc,HFONT face,const wstring& text) {
    SIZE size={};
    HGDIOBJ old=SelectObject(dc,textFont(face,text));
    GetTextExtentPoint32W(dc,text.c_str(),int(text.size()),&size);
    SelectObject(dc,old);
    return TO_LOGICAL(size.cx)+1;
}
void reviewText(HDC dc,int x,int& y,int w,const wstring& text,COLORREF color) {
    int h=reviewHeight(dc,w,text);
    label(dc,x,y,w,h,text,normal,color,true);
    y+=h+UI_REVIEW_TEXT_GAP;
}
int silentTranscript(HDC dc,int w,int y) {
    label(dc,UI_REVIEW_DETAIL_MARGIN,y,w-2*UI_REVIEW_DETAIL_MARGIN,UI_REVIEW_TITLE_HEIGHT,
          uiText(IDS_YOUR_READING),brand,ink); y+=UI_READING_TITLE_SPACING;
    box(dc,UI_REVIEW_BUBBLE_MARGIN,y,w-2*UI_REVIEW_BUBBLE_MARGIN,UI_NO_SPEECH_BOX_HEIGHT,
        UI_NO_SPEECH_BOX_CORNER,tint);
    label(dc,UI_REVIEW_BUBBLE_TEXT_LEFT,y+UI_NO_SPEECH_CAPTION_OFFSET,w-2*UI_REVIEW_BUBBLE_TEXT_LEFT,
          UI_REVIEW_CAPTION_HEIGHT,uiText(IDS_RECOGNIZED_HEADING),smallFont,muted);
    label(dc,UI_REVIEW_BUBBLE_TEXT_LEFT,y+UI_NO_SPEECH_MESSAGE_OFFSET,w-2*UI_REVIEW_BUBBLE_TEXT_LEFT,
          UI_REVIEW_LINE_HEIGHT,uiText(IDS_NO_SPEECH_DETECTED),bold,amber);
    y+=UI_NO_SPEECH_BOX_SPACING;
    label(dc,UI_REVIEW_DETAIL_MARGIN,y,w-2*UI_REVIEW_DETAIL_MARGIN,UI_REVIEW_ORIGINAL_HEIGHT,
          uiText(IDS_ORIGINAL_HEADING),smallFont,muted); y+=UI_REVIEW_ORIGINAL_SPACING;
    for(int i=0;i<(allLines()?lineCount():1);++i) {
        int index=allLines()?i:turn;
        const Line& l=unit().lines[index];
        label(dc,UI_REVIEW_DETAIL_MARGIN,y,UI_REVIEW_NUMBER_WIDTH,UI_REVIEW_SPEAKER_HEIGHT,num(index+1),bold,muted);
        drawLineSpeaker(dc,l,px(UI_READING_AVATAR_LEFT),px(y),px(UI_REVIEW_SPEAKER_HEIGHT));
        label(dc,UI_READING_NAME_LEFT,y,w-UI_READING_NAME_LEFT-UI_REVIEW_PANE_PADDING,
              UI_REVIEW_SPEAKER_HEIGHT,wide(names[roleOf(l)]),bold,ink);
        y+=UI_READING_NAME_SPACING;
        wstring text=wide(l.text);
        if(!l.pinyin.empty()) text+=L"\n"+wide(l.pinyin);
        int h=reviewHeight(dc,w-2*UI_REVIEW_BUBBLE_TEXT_LEFT,text);
        box(dc,UI_REVIEW_BUBBLE_MARGIN,y,w-2*UI_REVIEW_BUBBLE_MARGIN,h+2*UI_REVIEW_BUBBLE_PADDING,
            UI_READING_BUBBLE_CORNER,paper);
        y+=UI_REVIEW_BUBBLE_PADDING; reviewText(dc,UI_REVIEW_BUBBLE_TEXT_LEFT,y,
                                                w-2*UI_REVIEW_BUBBLE_TEXT_LEFT,text,ink);
                                                y+=UI_READING_BUBBLE_SPACING;
    }
    return y;
}
int reviewChat(HDC dc,int w,int y) {
    if(silentReview()) return silentTranscript(dc,w,y);
    if(!running) {
        label(dc,UI_REVIEW_MARGIN,y,w-UI_CHAT_TITLE_RIGHT,UI_REVIEW_TITLE_HEIGHT,uiText(IDS_CONVERSATION),brand,ink);
        box(dc,w-UI_COMPLETE_BADGE_RIGHT,y+UI_COMPLETE_BADGE_OFFSET,UI_COMPLETE_BADGE_WIDTH,
            UI_COMPLETE_BADGE_HEIGHT,UI_COMPLETE_BADGE_CORNER,tint);
        label(dc,w-UI_COMPLETE_TEXT_RIGHT,y+UI_COMPLETE_BADGE_OFFSET,UI_COMPLETE_TEXT_WIDTH,
              UI_COMPLETE_BADGE_HEIGHT,uiText(IDS_COMPLETE),bold,accent);
        y+=UI_CHAT_TITLE_SPACING;
        label(dc,UI_REVIEW_MARGIN,y,w-2*UI_REVIEW_MARGIN,UI_REVIEW_CAPTION_HEIGHT,
              uiText(IDS_JUMP_TO_YOUR_REPLY),smallFont,muted);
        y+=UI_JUMP_CAPTION_SPACING;
        int linkX=UI_REVIEW_MARGIN;
        for(size_t j=0;j<reviews.size();++j) {
            if(linkX+UI_JUMP_BUTTON_MIN_SPACE>w) {y+=UI_JUMP_ROW_SPACING; linkX=UI_REVIEW_MARGIN;}
            int line=reviews[j].index;
            box(dc,linkX,y,UI_JUMP_BUTTON_WIDTH,UI_JUMP_BUTTON_HEIGHT,UI_JUMP_BUTTON_CORNER,tint);
            label(dc,linkX+UI_JUMP_NUMBER_LEFT(line+1),y,UI_JUMP_NUMBER_WIDTH,UI_JUMP_BUTTON_HEIGHT,
                  num(line+1),bold,accent);
            ReviewHit jump={y,y+UI_JUMP_BUTTON_HEIGHT,line,false,linkX,linkX+UI_JUMP_BUTTON_WIDTH};
            hits[0].push_back(jump);
            linkX+=UI_JUMP_BUTTON_SPACING;
        }
        y+=UI_JUMP_LIST_SPACING;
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
        if(learner) speaker=userName.empty()?speaker+uiText(IDS_YOU_SUFFIX):userName+L"   / "+speaker;
        // Right-align the learner and keep room for a long name.
        int x=learner?max(UI_REVIEW_MARGIN,
                          min(w-UI_CHAT_SPEAKER_MIN_WIDTH,w-UI_CHAT_SPEAKER_SPACE-textWidth(dc,bold,
                              speaker))):UI_REVIEW_MARGIN;
        label(dc,x,y,UI_REVIEW_NUMBER_WIDTH,UI_REVIEW_SPEAKER_HEIGHT,num(i+1),bold,muted);
        drawLineSpeaker(dc,l,px(x+UI_REVIEW_NUMBER_WIDTH),px(y),px(UI_REVIEW_SPEAKER_HEIGHT));
        label(dc,x+UI_CHAT_NAME_LEFT,y,w-x-UI_CHAT_NAME_LEFT,UI_REVIEW_SPEAKER_HEIGHT,speaker,bold,
              learner?accent:ink);
        y+=UI_CHAT_SPEAKER_SPACING;
        int pad=min(UI_CHAT_BUBBLE_MAX_INDENT,w/UI_CHAT_BUBBLE_INDENT_PART),width=w-pad-UI_CHAT_BUBBLE_SIDE_SPACE;
        x=learner?pad+UI_CHAT_BUBBLE_LEARNER_LEFT:UI_CHAT_BUBBLE_LEFT;
        bool hide=learner?(running && checked(HideMine)):checked(HideBots);
        wstring original;
        if(!learner && skip) original=uiText(IDS_SKIPPED);
        else if(hide) original=running?L"\u2582 \u2585 \u2583 \u2586 \u2582 \u2587 \u2584 \u2582":uiText(IDS_SCRIPT_HIDDEN);
        else if(pending && !checked(learner?MineFirst:BotFirst))
            original=learner?uiText(IDS_YOUR_TURN):uiText(IDS_LISTEN);
        else {
            original=wide(l.text);
            if(!l.pinyin.empty()) original+=L"\n"+wide(l.pinyin);
        }
        wstring heard;
        if(a) {
            heard=skip?uiText(IDS_SKIPPED):a->report.heard.empty()?uiText(IDS_NO_WORDS_RECOGNIZED):wide(a->report.heard);
            if(!a->report.heardPhones.empty()) heard+=L"\n/"+wide(a->report.heardPhones)+L"/";
        }
        int h=reviewHeight(dc,width,original)+UI_CHAT_BUBBLE_EXTRA_HEIGHT+(a?reviewHeight(dc,width,
            heard)+UI_CHAT_RECOGNIZED_HEIGHT:0);
        wstring summary;
        if(running && a) {
            const Report& r=a->report;
            if(!r.source.empty()) summary=uiText(IDS_REFERENCE_LABEL)+wide(r.source)+L"\n";
            summary+=scoreSummary(skip?0:r.score,skip?0:r.match,skip?-1:r.pronunciation,skip?-1:r.similarity);
            h+=reviewHeight(dc,width,summary)+UI_REVIEW_TEXT_GAP-UI_CHAT_REPLY_SPACING;
        }
        box(dc,x-UI_CHAT_BUBBLE_PADDING_X,y,width+2*UI_CHAT_BUBBLE_PADDING_X,h,UI_CHAT_BUBBLE_CORNER,
            learner?tint:paper);
        y+=UI_REVIEW_BUBBLE_PADDING;
        if(a) {label(dc,x,y,width,UI_CHAT_CAPTION_HEIGHT,uiText(IDS_ORIGINAL_HEADING),smallFont,muted);
        y+=UI_CHAT_CAPTION_SPACING;}
        reviewText(dc,x,y,width,original,ink);
        if(a) {
            label(dc,x,y,width,UI_CHAT_CAPTION_HEIGHT,uiText(IDS_RECOGNIZED_HEADING),smallFont,muted);
            y+=UI_CHAT_CAPTION_SPACING;
            reviewText(dc,x,y,width,heard,a->report.differences.empty()?ink:amber);
            if(running) {
                reviewText(dc,x,y,width,summary,accent);
                y+=UI_CHAT_BUBBLE_SPACING;
                continue;
            }
            if(!a->audio.empty()) {
                glyph(dc,x,y+UI_CHAT_PLAY_ICON_OFFSET,WordPlay,accent);
                label(dc,x+UI_CHAT_PLAY_TEXT_LEFT,y,width-UI_CHAT_PLAY_TEXT_LEFT-UI_CHAT_REPLY_SCORE_SPACE,
                      UI_REVIEW_LINE_HEIGHT,uiText(IDS_PLAY_REPLY),bold,accent);
                ReviewHit play={y,y+UI_REVIEW_LINE_HEIGHT,int(next)-1,true,x,
                                x+width-UI_CHAT_REPLY_SCORE_SPACE}; hits[0].push_back(play);
            }
            label(dc,x+width-UI_CHAT_REPLY_SCORE_WIDTH,y,UI_CHAT_REPLY_SCORE_WIDTH,UI_REVIEW_LINE_HEIGHT,
                  points(skip?0:a->report.score),bold,accent);
            y+=UI_CHAT_REPLY_SPACING;
        }
        y+=UI_CHAT_BUBBLE_SPACING;
    }
    return y;
}
void reviewBar(HDC dc,int w,int& y,const wstring& title,double value,COLORREF color) {
    label(dc,UI_REVIEW_MARGIN,y,w-UI_SCORE_ROW_TITLE_RIGHT,UI_SCORE_ROW_HEIGHT,title,normal,ink);
    label(dc,w-UI_SCORE_ROW_VALUE_RIGHT,y,UI_SCORE_ROW_VALUE_WIDTH,UI_SCORE_ROW_HEIGHT,points(value),bold,color);
    y+=UI_SCORE_BAR_OFFSET;
    box(dc,UI_REVIEW_MARGIN,y,w-UI_SCORE_BAR_SIDE_SPACE,UI_SCORE_BAR_HEIGHT,UI_SCORE_BAR_HEIGHT/2,paper);
    if(value>0) box(dc,UI_REVIEW_MARGIN,y,
                    max(UI_SCORE_BAR_HEIGHT,rounded((w-UI_SCORE_BAR_SIDE_SPACE)*value/100)),
                    UI_SCORE_BAR_HEIGHT,UI_SCORE_BAR_HEIGHT/2,color);
    y+=UI_SCORE_ROW_SPACING;
}
int reviewScores(HDC dc,int w,int y) {
    int animated=silentReview()?0:int(mark*min<ULONGLONG>(GetTickCount64()-scoredAt,
                                                          SCORE_ANIMATION_MS)/SCORE_ANIMATION_MS);
    vector<double> sounds;
    Mistakes mistakes;
    for(size_t i=0;i<reviews.size();++i) {
        const Attempt& a=reviews[i];
        if(!a.skipped && a.report.pronunciation>=0) sounds.push_back(a.report.pronunciation);
        collect(mistakes,a.report,a.index);
    }
    if(running) {
        if(reviews.empty()) {
            reviewText(dc,UI_REVIEW_MARGIN,y,w-2*UI_REVIEW_MARGIN,uiText(IDS_REVIEW_AFTER_FIRST_REPLY),muted);
            return y;
        }
        reviewText(dc,UI_REVIEW_MARGIN,y,w-2*UI_REVIEW_MARGIN,
                   uiText(IDS_YOUR_SCORE_LABEL)+points(average(scores)),accent);
        if(checked(HideMine)) {
            reviewText(dc,UI_REVIEW_MARGIN,y,w-2*UI_REVIEW_MARGIN,uiText(IDS_CORRECTIONS_AT_THE_END),muted);
            return y;
        }
    } else {
        {
            Gdiplus::Graphics g(dc);
            g.ScaleTransform(UI_SCALE,UI_SCALE);
            g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
            Gdiplus::Pen base(rgb(outline),float(UI_SCORE_CIRCLE_THICKNESS)),
                pen(rgb(accent),float(UI_SCORE_CIRCLE_THICKNESS));
            g.DrawEllipse(&base,UI_SCORE_CIRCLE_LEFT,y+UI_SCORE_CIRCLE_OFFSET,UI_SCORE_CIRCLE_SIZE,
                          UI_SCORE_CIRCLE_SIZE);
            g.DrawArc(&pen,UI_SCORE_CIRCLE_LEFT,y+UI_SCORE_CIRCLE_OFFSET,UI_SCORE_CIRCLE_SIZE,
                      UI_SCORE_CIRCLE_SIZE,UI_SCORE_CIRCLE_START,animated*DEGREES_PER_PERCENT);
        }
        label(dc,UI_SCORE_NUMBER_LEFT,y+UI_SCORE_NUMBER_OFFSET,UI_SCORE_NUMBER_WIDTH,UI_SCORE_NUMBER_HEIGHT,
              points(animated).substr(0,points(animated).find(L" ")),large,ink);
        label(dc,UI_SCORE_OUT_OF_LEFT,y+UI_SCORE_OUT_OF_OFFSET,UI_SCORE_OUT_OF_WIDTH,
              UI_REVIEW_CAPTION_HEIGHT,uiText(IDS_OUT_OF_10),smallFont,muted);
        if(silentReview()) {
            label(dc,UI_SCORE_TEXT_LEFT,y+UI_NO_SCORE_TITLE_OFFSET,w-UI_SCORE_TEXT_LEFT-UI_SCORE_TEXT_RIGHT,
                  UI_REVIEW_LINE_HEIGHT,uiText(IDS_YOUR_SCORE),brand,ink);
            label(dc,UI_SCORE_TEXT_LEFT,y+UI_NO_SCORE_MESSAGE_OFFSET,
                  w-UI_SCORE_TEXT_LEFT-UI_SCORE_TEXT_RIGHT,UI_REVIEW_TITLE_HEIGHT,
                  uiText(IDS_NO_SPEECH_DETECTED),normal,amber,true);
            y+=UI_SCORE_HEADER_SPACING;
            bool chinese=language()==Language::Mandarin;
            reviewBar(dc,w,y,chinese?uiText(IDS_CHARACTER_MATCH):uiText(IDS_WORD_MATCH),0,primaryFill);
            reviewText(dc,UI_REVIEW_MARGIN,y,w-2*UI_REVIEW_MARGIN,uiText(IDS_PRONUNCIATION_ROW_NOT_ASSESSED),muted);
            y+=UI_REVIEW_SECTION_GAP;
            label(dc,UI_REVIEW_MARGIN,y,w-2*UI_REVIEW_MARGIN,UI_REVIEW_TITLE_HEIGHT,
                  uiText(IDS_REVIEW_MISTAKES),brand,ink); y+=UI_NO_SCORE_MISTAKES_SPACING;
            reviewText(dc,UI_REVIEW_MARGIN,y,w-2*UI_REVIEW_MARGIN,
                       (chinese?uiText(IDS_MISSING_CHARACTERS_LABEL):uiText(IDS_MISSING_WORDS_LABEL))+num(int(last.differences.size())),ink);
            if(expanded) {
                wstring missing;
                for(size_t i=0;i<last.differences.size();++i)
                    missing+=(i?L"  \u00b7  ":L"")+wide(last.differences[i].expected);
                reviewText(dc,UI_REVIEW_MARGIN,y,w-2*UI_REVIEW_MARGIN,missing,amber);
            }
            return y+UI_REVIEW_SECTION_GAP;
        }
        label(dc,UI_SCORE_TEXT_LEFT,y+UI_SCORE_NAME_OFFSET,w-UI_SCORE_TEXT_LEFT-2,UI_SCORE_NAME_HEIGHT,
              learnerName()+uiText(IDS_SCORE_OF_SPEAKER),brand,ink);
        label(dc,UI_SCORE_TEXT_LEFT,y+UI_SCORE_REPLIES_OFFSET,w-UI_SCORE_TEXT_LEFT-2,
              UI_REVIEW_CAPTION_HEIGHT,num(int(reviews.size()))+uiText(IDS_REPLIES_SUFFIX),normal,muted);
        label(dc,UI_SCORE_TEXT_LEFT,y+UI_SCORE_FEEDBACK_OFFSET,w-UI_SCORE_TEXT_LEFT-2,
              UI_REVIEW_CAPTION_HEIGHT,wide(feedback(rounded(mark/double(MARKS_PER_POINT)))),bold,accent);
        y+=UI_SCORE_HEADER_SPACING;
        reviewBar(dc,w,y,language()==Language::Mandarin?uiText(IDS_CHARACTER_MATCH):uiText(IDS_WORD_MATCH),
                  average(textScores),primaryFill);
        reviewBar(dc,w,y,uiText(IDS_PRONUNCIATION),average(sounds),accent);
        if(!soundScores.empty()) reviewBar(dc,w,y,uiText(IDS_SOUND_SIMILARITY),average(soundScores),accent);
    }
    if(!expanded) return y;
    label(dc,UI_REVIEW_MARGIN,y,w-2*UI_REVIEW_MARGIN,UI_REVIEW_MISTAKES_TITLE_HEIGHT,
          uiText(IDS_REVIEW_MISTAKES),brand,ink); y+=UI_REVIEW_MISTAKES_TITLE_SPACING;
    reviewText(dc,UI_REVIEW_MARGIN,y,w-2*UI_REVIEW_MARGIN,
               (language()==Language::Mandarin?uiText(IDS_CHARACTER_MISTAKES_LABEL):uiText(IDS_WORD_MISTAKES_LABEL))+num(int(mistakes.words.size())),ink);
    reviewText(dc,UI_REVIEW_MARGIN,y,w-2*UI_REVIEW_MARGIN,
               uiText(IDS_PRONUNCIATION_FLAGS_LABEL)+(mistakes.assessed?num(int(mistakes.phones.size())):wstring(uiText(IDS_NOT_ASSESSED))),ink);
    if(!running && mistakes.assessed) reviewText(dc,UI_REVIEW_MARGIN,y,w-2*UI_REVIEW_MARGIN,
                                                 uiText(IDS_LOW_SOUNDS_AND_ALIGNED_REPLIES),muted);
    for(size_t n=0;n<reviews.size();++n) {
        const Attempt& a=reviews[running?reviews.size()-1-n:n];
        const Report& r=a.report;
        y+=UI_MISTAKE_ROW_GAP;
        box(dc,UI_MISTAKE_ROW_MARGIN,y,w-2*UI_MISTAKE_ROW_MARGIN,UI_MISTAKE_ROW_HEIGHT,UI_MISTAKE_ROW_CORNER,tint);
        wstring heading=(running?uiText(IDS_LINE_NUMBER):uiText(IDS_GO_TO_LINE))+num(a.index+1)+(running?L"":L"   \u2197");
        label(dc,UI_MISTAKE_ROW_TEXT_LEFT,y,w-UI_MISTAKE_ROW_TEXT_SPACE,UI_MISTAKE_ROW_HEIGHT,heading,bold,accent);
        label(dc,w-UI_MISTAKE_ROW_SCORE_RIGHT,y,UI_MISTAKE_ROW_SCORE_WIDTH,UI_MISTAKE_ROW_HEIGHT,
              points(a.skipped?0:r.score),bold,accent);
        if(!running) {
            ReviewHit jump={y,y+UI_MISTAKE_ROW_HEIGHT,a.index,false,UI_MISTAKE_ROW_MARGIN,
                            w-UI_MISTAKE_ROW_MARGIN}; hits[1].push_back(jump);
        }
        y+=UI_MISTAKE_ROW_SPACING;
        if(a.skipped) reviewText(dc,UI_REVIEW_DETAIL_MARGIN,y,w-2*UI_REVIEW_DETAIL_MARGIN,
                                 uiText(IDS_SKIPPED_OR_SILENT),muted);
        bool chinese=language()==Language::Mandarin;
        reviewText(dc,UI_REVIEW_DETAIL_MARGIN,y,w-2*UI_REVIEW_DETAIL_MARGIN,
                   (chinese?uiText(IDS_CHARACTER_MATCH_LABEL):uiText(IDS_WORD_MATCH_LABEL))+points(r.match),ink);
        if(r.differences.empty()) reviewText(dc,UI_REVIEW_DETAIL_MARGIN,y,w-2*UI_REVIEW_DETAIL_MARGIN,
                                             chinese?uiText(IDS_NO_CHARACTER_MISTAKES):uiText(IDS_NO_WORD_MISTAKES),muted);
        for(size_t j=0;j<r.differences.size();++j) {
            const Difference& d=r.differences[j];
            wstring edit=(chinese?uiText(IDS_CHARACTER_NUMBER):uiText(IDS_WORD_NUMBER))+num(d.position)+L"   ";
            if(d.heard.empty()) edit+=uiText(IDS_MISSING_LABEL)+wide(d.expected);
            else if(d.expected.empty()) edit+=uiText(IDS_EXTRA_LABEL)+wide(d.heard);
            else edit+=uiText(IDS_EXPECTED_LABEL)+wide(d.expected)+uiText(IDS_BUT_HEARD)+wide(d.heard);
            reviewText(dc,UI_REVIEW_DETAIL_MARGIN,y,w-2*UI_REVIEW_DETAIL_MARGIN,edit,amber);
        }
        if(r.similarity>=0) reviewText(dc,UI_REVIEW_DETAIL_MARGIN,y,w-2*UI_REVIEW_DETAIL_MARGIN,
                                       uiText(IDS_SOUND_SIMILARITY_LABEL)+points(r.similarity),muted);
        if(english()) reviewText(dc,UI_REVIEW_DETAIL_MARGIN,y,w-2*UI_REVIEW_DETAIL_MARGIN,
                                 r.pronunciation<0?wstring(uiText(IDS_PRONUNCIATION_NOT_ASSESSED)):
            uiText(IDS_PRONUNCIATION_LABEL)+points(r.pronunciation),ink);
        for(size_t j=0;j<r.words.size();++j) {
            const Word& word=r.words[j];
            wstring advice;
            for(size_t k=0;k<word.phones.size();++k) {
                const Phone& p=word.phones[k];
                if(p.score()>=SOUND_PASS_SCORE) continue;
                advice+=p.rival.empty()?uiText(IDS_PRACTICE_SOUND)+wide(p.ipa)+L"/.  ":uiText(IDS_COMPARE_SOUND)+wide(p.ipa)+uiText(IDS_WITH_SOUND)+wide(p.rival)+L"/.  ";
            }
            wstring ipa;
            for(size_t k=0;k<word.phones.size();++k) ipa+=wide(word.phones[k].ipa);
            reviewText(dc,UI_REVIEW_DETAIL_MARGIN,y,w-2*UI_REVIEW_DETAIL_MARGIN,
                       wide(word.text)+L"  /"+ipa+L"/   "+num(word.score())+L" / 100",advice.empty()?muted:ink);
            if(advice.empty()) continue;
            int cols=max(1,(w-2*UI_REVIEW_MARGIN)/UI_SOUND_TILE_MIN_WIDTH),step=(w-2*UI_REVIEW_MARGIN)/cols;
            for(size_t k=0;k<word.phones.size();++k) {
                const Phone& p=word.phones[k];
                if(k && k%cols==0) y+=UI_SOUND_TILE_ROW_SPACING;
                int x=UI_REVIEW_MARGIN+int(k%cols)*step;
                bool low=p.score()<SOUND_PASS_SCORE;
                box(dc,x,y,step-UI_SOUND_TILE_GAP,UI_SOUND_TILE_HEIGHT,UI_SOUND_TILE_CORNER,
                    low?blend(surface,amber,UI_SOUND_TILE_WARNING_PERCENT):tint);
                label(dc,x+UI_SOUND_TILE_IPA_LEFT,y+UI_SOUND_TILE_IPA_OFFSET,
                      step-UI_SOUND_TILE_GAP-UI_SOUND_TILE_IPA_LEFT,UI_SOUND_TILE_TEXT_HEIGHT,
                      L"/"+wide(p.ipa)+L"/",bold,low?amber:accent);
                label(dc,x+UI_SOUND_TILE_SCORE_LEFT,y+UI_SOUND_TILE_SCORE_OFFSET,
                      step-UI_SOUND_TILE_GAP-UI_SOUND_TILE_SCORE_LEFT,UI_SOUND_TILE_TEXT_HEIGHT,
                      num(p.score()),normal,ink);
            }
            y+=UI_SOUND_TILES_SPACING;
            reviewText(dc,UI_REVIEW_DETAIL_MARGIN,y,w-2*UI_REVIEW_DETAIL_MARGIN,advice,muted);
        }
    }
    return y+UI_REVIEW_PANE_PADDING;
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
        int pos=GetScrollPos(pane,SB_VERT),w=TO_LOGICAL(r.right);
        int size=pos+(side?reviewScores(dc,w,-pos):reviewChat(dc,w,-pos));
        SCROLLINFO info={sizeof(info),SIF_RANGE|SIF_PAGE|SIF_DISABLENOSCROLL,0,size-1,UINT(TO_LOGICAL(r.bottom))};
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
        if(msg==WM_MOUSEWHEEL) pos-=GET_WHEEL_DELTA_WPARAM(wp)*UI_REVIEW_WHEEL_STEP/WHEEL_DELTA;
        else {
            int code=LOWORD(wp);
            if(msg==WM_KEYDOWN) code=wp==VK_UP?SB_LINEUP:wp==VK_DOWN?SB_LINEDOWN:wp==VK_NEXT?SB_PAGEDOWN:wp==VK_PRIOR?SB_PAGEUP:SB_ENDSCROLL;
            if(code==SB_PAGEUP) pos-=info.nPage;
            if(code==SB_PAGEDOWN) pos+=info.nPage;
            if(code==SB_LINEUP) pos-=UI_REVIEW_ARROW_STEP;
            if(code==SB_LINEDOWN) pos+=UI_REVIEW_ARROW_STEP;
            if(code==SB_THUMBTRACK || code==SB_THUMBPOSITION) pos=info.nTrackPos;
        }
        SetScrollPos(pane,SB_VERT,pos,TRUE);
        if(GetScrollPos(pane,SB_VERT)!=info.nPos) InvalidateRect(pane,NULL,FALSE);
        return 0;
    }
    if(msg==WM_LBUTTONUP && app.finished) {
        SetFocus(pane);
        int x=MulDiv(short(LOWORD(lp)),UI_STANDARD_DPI,app.dpi);
        int y=MulDiv(short(HIWORD(lp)),UI_STANDARD_DPI,app.dpi);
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
