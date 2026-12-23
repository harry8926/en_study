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
    box(dc, x, 100, w, 200, 18, surface);
    label(dc, x + 28, 115, w - 56, 32, L"Practice", large, ink);
    label(dc, x + 28, 146, 200, 26, L"Reply timer", bold, muted);
    label(dc, x + w - 225, 146, 197, 26, L"Pronunciation guide", bold, muted);
    label(dc, x + 254, 146, 155, 26, L"Fixed time (1\u20133600 s)", bold, muted);
    box(dc, x, 308, w, 243, 18, surface);
    label(dc, x + 28, 313, w - 56, 32, english() ? L"Piper voices" : L"Speech voices", large, ink);
    if (english())
        label(dc, x + 215, 313, w - 243, 25, L"Age and accent labels are estimates.", smallFont, muted);
    label(dc, x + w - 335, 330, 148, 30, L"Default speaker", bold, muted);
    for (int i = 0; i < 3; i++) {
        int col = x + 28 + i * ((w - 44) / 3);
        label(dc, col, 365, 145, 24, wide(names[i]), bold, muted);
        if (english() && selected(ModelA + i) > 0) {
            drawSpeaker(dc, selected(ModelA + i) == 1 ? 0 : 1, px(col), px(437), px(28));
            label(dc, col + 35, 437, (w - 44) / 3 - 48, 28, L"Single speaker", normal, muted);
        }
    }
    label(dc, x + 28, 474, 155, 25, L"Speed (50\u2013150%)", bold, muted);
    label(dc, x + 183, 474, 176, 25, L"Volume (0\u2013100%)", bold, muted);
    label(dc, x + 350, 474, w - 378, 25, L"Practice language", bold, muted);
    field(dc, Seconds, x + 254, 179, 112, 36);
    field(dc, Speed, x + 28, 504, 117, 36);
    field(dc, Volume, x + 183, 504, 117, 36);
    label(dc, x, height - 116, 132, 34, L"Test server", bold, muted);
    field(dc, ServerUrl, x + 140, height - 119, w - 146, 39);
}
