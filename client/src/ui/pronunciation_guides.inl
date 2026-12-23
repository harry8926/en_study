// Compute and display the reading guides while speech is idle.
// Member definitions included inside App.

void updateGuide() {
    // Speech workers and Piper share eSpeak's global voice. Compute once
    // while idle, never from WM_PAINT during playback or alignment.
    if (picking || !study || catalog || job != Task::None)
        return;
    bool ipaOnly = selected(IpaSource) == 1;
    passageGuides.clear();
    const int count = lineCount();
    for (int i = 0; i < count; ++i) {
        const Line &entry = unit().lines[i];
        wstring guide;
        try {
            guide = wide(english() ? speech->pronunciation(entry.text, ipaOnly)
                                   : localGuide(language(), entry.text, ipaOnly, entry.pinyin));
        } catch (const runtime_error &) { /* Keep other lines available. */
        }
        if (guide.empty())
            guide = L"Pronunciation unavailable for this line.";
        passageGuides.push_back(guide);
    }
    ipaGuide = passageGuides.at(turn);
    InvalidateRect(get(SentenceList), NULL, FALSE);
    if (customStudy()) {
        wstring text = wide(line().text) + L"\r\n\r\n" + ipaGuide;
        SetWindowTextW(get(CustomText), text.c_str());
    }
}
