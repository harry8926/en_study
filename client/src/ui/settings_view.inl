// Activation and settings panels.
// Member definitions included inside App.

void paintLicense(HDC dc) {
    int x = left, w = span();
    label(dc, x, 20, w, 22, L"ENGLISH PRACTICE", smallFont, accent);
    label(dc, x, 43, w, 40, L"Offline activation", title, ink);
    box(dc, x, 100, w, 305, 18, surface);
    label(dc, x + 28, 121, w - 56, 34, licenseError.empty() ? entitlement.status() : L"License unavailable",
          large, ink);
    wstring info =
        !licenseError.empty()           ? L"Check your license or import a replacement for this installation."
        : entitlement.activated()       ? L"Licensed: " + licensing::languageNames(entitlement.languages())
        : entitlement.protectedModels() ? L"Encrypted models require a license for this Windows account."
        : entitlement.allowed()         ? L"Your 30-day trial includes every lesson and scoring mode."
                                        : L"Trial unavailable or expired. Activate to continue practicing.";
    label(dc, x + 28, 165, w - 56, 29, info, normal, muted);
    label(dc, x + 28, 211, w - 56, 28, L"Installation ID", bold, ink);
    field(dc, InstallId, x + 28, 249, w - 181, 43);
    label(dc, x + 28, 317, w - 56, 72,
          entitlement.protectedModels() ? L"For encrypted English, export a model request. For Russian or "
                                          L"Chinese alone, send the installation ID to your issuer."
          : entitlement.activated() ? L"To add a language, send this ID to your issuer and request a "
                                      L"replacement license for all your languages."
                                    : L"Send this ID to your license issuer. Save the signed .lic file on "
                                      L"this computer, then select Open license file.",
          normal, muted, true);
    label(dc, x, 515, w, 55, licenseMessage, normal, entitlement.activated() ? accent : amber, true);
}

void paintSettings(HDC dc) {
    int x = left, w = span();
    label(dc, x, 20, w, 22, L"PREFERENCES", smallFont, accent);
    label(dc, x, 43, w, 40, L"Settings", title, ink);
    label(dc, width - 306, 32, 70, 42, L"Theme", bold, muted);
    const int third = (w - 44) / 3, lift = voiceLift();
    box(dc, x, 100, w, 286, 18, surface);
    label(dc, x + 28, 114, w - 56, 32, L"Practice", large, ink);
    label(dc, x + 28, 156, third - 12, 24, L"Reply timer", bold, muted);
    label(dc, x + 28 + third, 156, third - 12, 24, third < 215 ? L"Seconds (1\u20133600)" : L"Fixed time (1\u20133600 s)",
          bold, muted);
    label(dc, x + 28 + 2 * third, 156, third - 2, 24, L"Pronunciation guide", bold, muted);
    field(dc, Seconds, x + 28 + third, 184, 120, 38);
    box(dc, x, 398, w, 314 - lift, 18, surface);
    label(dc, x + 28, 410, 187, 32, english() ? L"Piper voices" : L"Speech voices", large, ink);
    if (english())
        label(dc, x + 220, 415, w - 248, 25, L"Age and accent labels are estimates.", smallFont, muted);
    label(dc, x + 28 + 2 * third - 140, 453, 134, 32, L"Default speaker", bold, muted);
    for (int i = 0; i < 3; i++) {
        int col = x + 28 + i * third;
        label(dc, col, 499, third - 12, 24, wide(names[i]), bold, muted);
        if (english() && selected(ModelA + i) > 0) {
            drawSpeaker(dc, selected(ModelA + i) == 1 ? 0 : 1, px(col), px(577), px(28));
            label(dc, col + 35, 577, third - 48, 28, L"Single speaker", normal, muted);
        }
    }
    label(dc, x + 28, 625 - lift, third - 12, 25, L"Speed (50\u2013150%)", bold, muted);
    label(dc, x + 28 + third, 625 - lift, third - 12, 25, L"Volume (0\u2013100%)", bold, muted);
    label(dc, x + 28 + 2 * third, 625 - lift, third - 12, 25, L"Practice language", bold, muted);
    field(dc, Speed, x + 28, 654 - lift, 120, 38);
    field(dc, Volume, x + 28 + third, 654 - lift, 120, 38);
    label(dc, x, height - 129, 104, 34, L"Your name", bold, muted);
    field(dc, UserName, x + 106, height - 132, 170, 39);
    label(dc, x + 290, height - 129, 112, 34, L"Test server", bold, muted);
    field(dc, ServerUrl, x + 404, height - 132, w - 404, 39);
}
