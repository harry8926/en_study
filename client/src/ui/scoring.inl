// Score formatting and mistake collection.
// Member definitions included inside App.

// Store tenths separately so existing integer personal bests still work.
int bestTenths() const {
    return pref(bestKey() + L".Tenths", MARKS_PER_POINT * pref(bestKey(), -1));
}

wstring points(double percent) const {
    if (percent < 0)
        return uiText(IDS_UNAVAILABLE);
    wostringstream text;
    text << fixed << setprecision(1) << rounded(percent) / double(MARKS_PER_POINT) << L" / 10";
    return text.str();
}

double average(const vector<double> &values) const {
    return values.empty() ? -1 : accumulate(values.begin(), values.end(), 0.) / values.size();
}

wstring scoreSummary(double total, double match, double pronunciation, double similarity) const {
    wstring text = uiText(IDS_TOTAL_LABEL) + points(total);
    text += (language() == Language::Mandarin ? uiText(IDS_SUMMARY_CHARACTERS) : uiText(IDS_SUMMARY_WORDS))
        + points(match);
    text += uiText(IDS_SUMMARY_PRONUNCIATION) + points(pronunciation);
    if (similarity >= 0)
        text += uiText(IDS_SUMMARY_SOUND_SIMILARITY) + points(similarity);
    return text;
}

struct Mistakes {
    vector<wstring> words, phones, notes;
    bool assessed;

    Mistakes() : assessed(false) {}
};

void collect(Mistakes &list, const Report &r, int index, bool skipped = false) const {
    wstring prefix = index < 0 ? wstring() : uiText(IDS_LINE_NUMBER) + num(index + 1) + L"    ";
    if (skipped) {
        list.notes.push_back(prefix + uiText(IDS_NO_RECORDING_TO_ASSESS));
        return;
    }
    for (size_t i = 0; i < r.differences.size(); ++i) {
        const Difference &d = r.differences[i];
        wstring text = prefix + (language() == Language::Mandarin ? uiText(IDS_CHARACTER_NUMBER)
                                 : uiText(IDS_WORD_NUMBER)) +
                       num(d.position) + L"    ";
        if (d.expected.empty())
            text += uiText(IDS_EXTRA_WORD) + wide(d.heard);
        else if (d.heard.empty())
            text += uiText(IDS_MISSING_WORD) + wide(d.expected);
        else
            text += uiText(IDS_HEARD_WORD) + wide(d.heard) + uiText(IDS_BUT_EXPECTED) + wide(d.expected);
        list.words.push_back(text);
    }
    if (!english())
        return;
    for (size_t i = 0; i < r.lineScores.size(); ++i)
        if (r.lineScores[i] < 0)
            list.notes.push_back(uiText(IDS_LINE_NUMBER) + num(int(i) + 1) + uiText(IDS_COULD_NOT_ALIGN));
    if (r.words.empty() && r.lineScores.empty())
        list.notes.push_back(prefix + uiText(IDS_NO_SOUND_ALIGNMENT));
    if (!r.words.empty())
        list.assessed = true;
    for (size_t j = 0; j < r.words.size(); ++j) {
        const Word &word = r.words[j];
        for (size_t k = 0; k < word.phones.size(); ++k) {
            const Phone &p = word.phones[k];
            if (p.score() >= SOUND_PASS_SCORE)
                continue;
            wstring text =
                prefix + wide(word.text) + L"    /" + wide(p.ipa) + L"/    " + num(p.score()) + L"/100    ";
            text += p.rival.empty() ? wstring(uiText(IDS_POSSIBLY_MISSING_OR_MERGED))
                                    : uiText(IDS_COMPARE_WITH_SOUND) + wide(p.rival) + L"/";
            list.phones.push_back(text);
        }
    }
}
