// Voice metadata, selection and speaker overrides.
// Member definitions included inside App.

static vector<wstring> readAccents() {
    HMODULE module = GetModuleHandleW(NULL);
    HRSRC res = FindResourceW(module, MAKEINTRESOURCEW(IDR_VOICE_ACCENTS), RT_RCDATA);
    HGLOBAL data = res ? LoadResource(module, res) : NULL;
    const char *bytes = data ? static_cast<const char *>(LockResource(data)) : NULL;
    vector<wstring> result;
    if (bytes) {
        istringstream input(string(bytes, SizeofResource(module, res)));
        for (string row; getline(input, row) && result.size() < (ENGLISH_VOICE_COUNT + MANDARIN_VOICE_COUNT);) {
            if (!row.empty() && row[row.size() - 1] == '\r')
                row.resize(row.size() - 1);
            result.push_back(wide(row));
        }
    }
    return result;
}

wstring accentLabel(int index) const {
    // English IDs 0-903, then AISHELL-3 IDs 0-173 in speakers.txt order.
    static const vector<wstring> labels = readAccents();
    if (index < 0 || size_t(index) >= labels.size() || labels[index] == L"Unknown")
        return uiText(IDS_ACCENT_UNKNOWN);
    return labels[index] + uiText(IDS_ACCENT_SUFFIX);
}

wstring voiceDescription(int id) const {
    static HMODULE module = GetModuleHandleW(NULL);
    static HRSRC res = FindResourceW(module, MAKEINTRESOURCEW(IDR_VOICE_PROFILES), RT_RCDATA);
    static HGLOBAL data = res ? LoadResource(module, res) : NULL;
    static const char *profile = data ? static_cast<const char *>(LockResource(data)) : NULL;
    if (!profile || id < 0 || id >= ENGLISH_VOICE_COUNT || SizeofResource(module, res) < 2 * ENGLISH_VOICE_COUNT)
        return L"";
    char age = profile[2 * id + 1];
    wstring gender = profile[2 * id] == 'M' ? uiText(IDS_MALE) : uiText(IDS_FEMALE);
    return gender + L" / " +
           (age == 'T'   ? uiText(IDS_TEEN)
            : age == 'A' ? uiText(IDS_ADULT)
            : age == 'S' ? uiText(IDS_SENIOR)
                         : uiText(IDS_UNKNOWN));
}

wstring voiceKey(int id) const {
    return english() ? L"Option." + num(id) : L"Voice." + num(language()) + L"." + num(id);
}

void loadVoices() {
    for (int role = 0; role < SPEAKER_COUNT; role++) {
        int id = VoiceA + role;
        HWND box = get(id);
        SendMessageW(box, CB_RESETCONTENT, 0, 0);
        if (english())
            continue;
        const bool ru = language() == Language::Russian;
        SendMessageW(box, CB_SETDROPPEDWIDTH, px(UI_VOICE_LIST_WIDTH), 0);
        item(id, ru ? uiText(IDS_IRINA_PIPER) : uiText(IDS_HUAYAN_PIPER));
        if (ru) {
            item(id, uiText(IDS_DMITRI_MULTI_0));
            item(id, uiText(IDS_DENIS_MULTI_1));
            item(id, uiText(IDS_RUSLAN_PIPER));
            item(id, uiText(IDS_KAT_580_PIPER));
            item(id, uiText(IDS_NARA_426_PIPER));
            item(id, uiText(IDS_SOVA_200_PIPER));
        } else
            for (int i = 0; i < MANDARIN_VOICE_COUNT; i++)
                item(id, uiText(IDS_AISHELL_VOICE_NUMBER) + num(i));
        int choice = pref(voiceKey(id), 0);
        SendMessageW(box, CB_SETCURSEL, choice >= 0 &&
                     choice <= (ru ? RussianVoice::Last : MANDARIN_VOICE_COUNT) ? choice : 0,
                     0);
    }
    if (!english())
        return;
    // Piper's model metadata maps dataset labels to numeric speaker IDs.
    // Old installations without the optional JSON can still select every ID.
    vector<wstring> labels(ENGLISH_VOICE_COUNT);
    ifstream file((modelDir() + "voice/en_US-libritts-high.onnx.json").c_str());
    classroom::Json metadata;
    if (file && picojson::parse(metadata, file).empty() && metadata.is<classroom::Object>()) {
        const classroom::Json &entries = metadata.get("speaker_id_map");
        if (entries.is<classroom::Object>()) {
            const classroom::Object &map = entries.get<classroom::Object>();
            for (auto it = map.begin(); it != map.end(); ++it) {
                if (!it->second.is<double>())
                    continue;
                double n = it->second.get<double>();
                if (n >= 0 && n < labels.size() && n == int(n))
                    labels[int(n)] = wide(it->first);
            }
        }
    }
    for (int role = 0; role < SPEAKER_COUNT; ++role) {
        HWND box = get(VoiceA + role);
        SendMessageW(box, CB_SETDROPPEDWIDTH, px(UI_ENGLISH_VOICE_LIST_WIDTH), 0);
        SendMessageW(box, WM_SETREDRAW, FALSE, 0);
        for (size_t i = 0; i < labels.size(); ++i) {
            wstring label = num(int(i));
            if (!labels[i].empty())
                label += L"   /   " + labels[i];
            item(VoiceA + role, label);
        }
        SendMessageW(box, CB_SETCURSEL,
                     bounded(pref(voiceKey(VoiceA + role), role == 1   ? BEN_DEFAULT_VOICE
                                                           : role == 2 ? CLARA_DEFAULT_VOICE
                                                                       : 0),
                             0, ENGLISH_VOICE_COUNT - 1),
                     0);
        SendMessageW(box, WM_SETREDRAW, TRUE, 0);
    }
}

int speakerId(const Line &entry) const {
    int role = roleOf(entry);
    int configured = english() ? classroomVoice(role) : max(0, selected(VoiceA + role));
    return entry.speakerVoice(language(), configured, checked(UseMyVoices));
}
