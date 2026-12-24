#pragma once
#include "ui_metrics.h"
#include "ui_text.h"
// Colors use web-style RRGGBB literals converted to Windows COLORREF.
inline COLORREF hexColor(unsigned c) { return RGB(c>>16,c>>8,c); }
inline COLORREF blend(COLORREF a,COLORREF b,int percent) {
    return RGB((GetRValue(a)*(100-percent)+GetRValue(b)*percent)/100,
               (GetGValue(a)*(100-percent)+GetGValue(b)*percent)/100,
               (GetBValue(a)*(100-percent)+GetBValue(b)*percent)/100);
}
const COLORREF white=RGB(255,255,255);
struct Palette {
    const wchar_t* name;
    int picture; // background, a PNG file of EnglishPractice.rc
    COLORREF paper,surface,ink,muted,navy,accent,primaryFill,gradient,amber;
    COLORREF tint,outline,lavender;
    Palette(const wchar_t* n,int image,COLORREF bg,COLORREF panel,COLORREF text,COLORREF dim,COLORREF rail,
            COLORREF highlight,COLORREF button,COLORREF end,COLORREF warning):
        name(n),picture(image),paper(bg),surface(panel),ink(text),muted(dim),navy(rail),accent(highlight),
        primaryFill(button),gradient(end),amber(warning),tint(blend(panel,highlight,UI_THEME_TINT_PERCENT)),
        outline(blend(panel,dim,UI_THEME_OUTLINE_PERCENT)),
            lavender(blend(rail,white,UI_THEME_SIDEBAR_TEXT_PERCENT)) {}
};
const Palette themes[]={
    Palette(uiText(IDS_LIGHT),IDR_THEME_LIGHT,hexColor(0xf6f7fc),white,hexColor(0x1d1f3b),hexColor(0x5d6380),hexColor(0x1a1b36),
     hexColor(0x5942ca),hexColor(0x5942ca),hexColor(0x7655e7),hexColor(0xa14215)),
    Palette(uiText(IDS_DARK),IDR_THEME_DARK,hexColor(0x10121b),hexColor(0x1e2231),hexColor(0xf4f3fc),hexColor(0xb7bed3),
            hexColor(0x090b14),
     hexColor(0xc3b5ff),hexColor(0x6750cc),hexColor(0x56409f),hexColor(0xffbf89)),
    Palette(uiText(IDS_OCEAN),IDR_THEME_OCEAN,hexColor(0xeaf5fb),white,hexColor(0x0d334b),hexColor(0x456579),hexColor(0x092c44),
     hexColor(0x08679c),hexColor(0x04699d),hexColor(0x00818f),hexColor(0xa44413)),
    Palette(uiText(IDS_FOREST),IDR_THEME_FOREST,hexColor(0x10231f),hexColor(0x1c342d),hexColor(0xf1fbf3),hexColor(0xb6d0c3),
            hexColor(0x091b16),
     hexColor(0x85e6bb),hexColor(0x13745a),hexColor(0x357d51),hexColor(0xffcd94)),
    Palette(uiText(IDS_ROSE),IDR_THEME_ROSE,hexColor(0xfff3f5),white,hexColor(0x442236),hexColor(0x80596c),hexColor(0x392032),
     hexColor(0xa42a60),hexColor(0xa42a60),hexColor(0xbf4262),hexColor(0x954117))
};
