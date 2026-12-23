// Read and write practice preferences.
// Member definitions included inside App.

void setFullScreen(bool enabled, bool remember = true) {
    bool success = display.apply(window, enabled);
    SendMessageW(get(FullScreen), BM_SETCHECK, display.fullScreen() ? BST_CHECKED : BST_UNCHECKED, 0);
    if (success && remember)
        save(L"FullScreen", display.fullScreen());
    if (!success)
        MessageBoxW(window, L"Could not change the display mode.", L"English Practice", MB_ICONWARNING);
}

wstring guideKey() const {
    return english() ? L"Option." + num(IpaSource) : L"Pronunciation." + num(language());
}

void settings(bool write) {
    serverSetting(write);
    int preferences[] = {UnitBox,   Role,          Evaluation, Timer,         HideBots,    HideMine,
                         VoiceA,    VoiceB,        VoiceC,     Speed,         Volume,      Seconds,
                         HideStudy, BotFirst,      MineFirst,  EnablePrepare, GenerateAhead, DefaultRole, UseMyVoices,
                         IpaSource, StudyProgress, StudyDelay, StudyGoal,     AudioSource, ModelA,
                         ModelB,    ModelC};
    for (size_t q = 0; q < _countof(preferences); ++q) {
        int id = preferences[q];
        if (id >= VoiceA && id <= VoiceC && selected(id) < 0)
            continue;
        wstring key = id == IpaSource                ? guideKey()
                      : id >= VoiceA && id <= VoiceC ? voiceKey(id)
                                                     : L"Option." + num(id);
        if (settingsSwitch(id)) {
            if (write)
                save(key, checked(id));
            else
                SendMessageW(get(id), BM_SETCHECK, pref(key, 0) ? BST_CHECKED : BST_UNCHECKED, 0);
        } else if ((id >= ModelA && id <= ModelC) || (id >= StudyProgress && id <= AudioSource) ||
                   id == UnitBox || id == Role || id == IpaSource || id == DefaultRole || id == Evaluation ||
                   id == Timer || (id >= VoiceA && id <= VoiceC)) {
            if (write)
                save(key, selected(id));
            else if (id == AudioSource)
                SendMessageW(get(id), CB_SETCURSEL, Reference::saved(pref(key, 0)), 0);
            else {
                int count = int(SendMessageW(get(id), CB_GETCOUNT, 0, 0));
                SendMessageW(get(id), CB_SETCURSEL,
                             bounded(pref(key, id == StudyGoal    ? 7
                                               : id == StudyDelay ? 2
                                               : id == Evaluation ? 2
                                               : id == VoiceB     ? 66
                                               : id == VoiceC     ? 4
                                                                  : 0),
                                     0, count - 1),
                             0);
            }
        } else {
            int lo = id == Seconds ? 1 : id == Speed ? 50 : 0;
            int hi = id == Seconds ? 3600 : id == Speed ? 150 : 100;
            int fallback = id == Seconds ? 60 : 100;
            int v = write ? number(id, lo, hi) : bounded(pref(key, fallback), lo, hi);
            SetDlgItemInt(window, id, v, FALSE);
            if (write)
                save(key, v);
        }
    }
}
