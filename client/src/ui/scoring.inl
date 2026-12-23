// Score formatting and mistake collection.
// Member definitions included inside App.

// Store tenths separately so existing integer personal bests still work.
int bestTenths() const {
    return pref(bestKey() + L".Tenths", 10 * pref(bestKey(), -1));
}

wstring points(double percent) const {
    if (percent < 0)
        return L"unavailable";
    wostringstream text;
    text << fixed << setprecision(1) << rounded(percent) / 10.0 << L" / 10";
    return text.str();
}

double average(const vector<double> &values) const {
    return values.empty() ? -1 : accumulate(values.begin(), values.end(), 0.) / values.size();
}

wstring scoreSummary(double total, double match, double pronunciation, double similarity) const {
    wstring text = L"Total   " + points(total);
    text += (language() == Language::Mandarin ? L"      Characters   " : L"      Words   ") + points(match);
    text += L"      Pronunciation   " + points(pronunciation);
    if (similarity >= 0)
        text += L"      Sound similarity   " + points(similarity);
    return text;
}

struct Mistakes {
    vector<wstring> words, phones, notes;
    bool assessed;

    Mistakes() : assessed(false) {}
};

void collect(Mistakes &list, const Report &r, int index, bool skipped = false) const {
    wstring prefix = index < 0 ? wstring() : L"Line " + num(index + 1) + L"    ";
    if (skipped) {
        list.notes.push_back(prefix + L"Skipped or silent. No recording to assess.");
        return;
    }
    for (size_t i = 0; i < r.differences.size(); ++i) {
        const Difference &d = r.differences[i];
        wstring text = prefix + (language() == Language::Mandarin ? L"Character " : L"Word ") +
                       num(d.position) + L"    ";
        if (d.expected.empty())
            text += L"Extra  " + wide(d.heard);
        else if (d.heard.empty())
            text += L"Missing  " + wide(d.expected);
        else
            text += L"Heard  " + wide(d.heard) + L"    \u2192    Expected  " + wide(d.expected);
        list.words.push_back(text);
    }
    if (!english())
        return;
    for (size_t i = 0; i < r.lineScores.size(); ++i)
        if (r.lineScores[i] < 0)
            list.notes.push_back(L"Line " + num(int(i) + 1) + L"    Could not align the recording.");
    if (r.words.empty() && r.lineScores.empty())
        list.notes.push_back(prefix + L"No sound alignment. Try a clear reading under 15 seconds.");
    if (!r.words.empty())
        list.assessed = true;
    for (size_t j = 0; j < r.words.size(); ++j) {
        const Word &word = r.words[j];
        for (size_t k = 0; k < word.phones.size(); ++k) {
            const Phone &p = word.phones[k];
            if (p.score() >= 60)
                continue;
            wstring text =
                prefix + wide(word.text) + L"    /" + wide(p.ipa) + L"/    " + num(p.score()) + L"/100    ";
            text += p.rival.empty() ? wstring(L"Possibly missing or merged")
                                    : L"Compare with /" + wide(p.rival) + L"/";
            list.phones.push_back(text);
        }
    }
}
