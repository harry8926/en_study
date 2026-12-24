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
    COLORREF paper,surface,ink,muted,navy,accent,primaryFill,gradient,amber;
    COLORREF tint,outline,lavender;
    // The navigation sidebar: background, main text, other text, and the chosen row.
    COLORREF rail,railText,railMuted,railSelected,railSelectedText;
    bool lightRail() const { return rail!=navy; }
    Palette(const wchar_t* n,COLORREF bg,COLORREF panel,COLORREF text,COLORREF dim,COLORREF dark,
            COLORREF highlight,COLORREF button,COLORREF end,COLORREF warning,
            COLORREF selected=CLR_INVALID,COLORREF railColor=CLR_INVALID):
        name(n),paper(bg),surface(panel),ink(text),muted(dim),navy(dark),accent(highlight),
        primaryFill(button),gradient(end),amber(warning),
        // Behind selected rows and controls under the mouse. Without a color, a light mix of the theme color.
        tint(selected==CLR_INVALID?blend(panel,highlight,UI_THEME_TINT_PERCENT):selected),
        outline(blend(panel,dim,UI_THEME_OUTLINE_PERCENT)),
        lavender(blend(dark,white,UI_THEME_SIDEBAR_TEXT_PERCENT)),
        // Without a light color for it, the sidebar is dark with light text.
        rail(dark),railText(white),railMuted(lavender),
        railSelected(blend(dark,button,UI_SIDEBAR_SELECTED_PERCENT)),railSelectedText(white) {
        if(railColor!=CLR_INVALID) {
            rail=railColor;
            railText=text;
            railMuted=dim;
            railSelected=tint;
            railSelectedText=highlight;
        }
    }
};
const Palette themes[]={
    Palette(uiText(IDS_LIGHT),hexColor(0xf6f7fc),white,hexColor(0x1d1f3b),hexColor(0x5d6380),hexColor(0x1a1b36),
     hexColor(0x5942ca),hexColor(0x5942ca),hexColor(0x7655e7),hexColor(0xa14215),hexColor(0xf0f1f5),hexColor(0xfdfdfe)),
    Palette(uiText(IDS_DARK),hexColor(0x10121b),hexColor(0x1e2231),hexColor(0xf4f3fc),hexColor(0xb7bed3),
            hexColor(0x090b14),
     hexColor(0xc3b5ff),hexColor(0x6750cc),hexColor(0x56409f),hexColor(0xffbf89)),
    Palette(uiText(IDS_OCEAN),hexColor(0xeaf5fb),white,hexColor(0x0d334b),hexColor(0x456579),hexColor(0x092c44),
     hexColor(0x08679c),hexColor(0x04699d),hexColor(0x00818f),hexColor(0xa44413)),
    Palette(uiText(IDS_FOREST),hexColor(0x10231f),hexColor(0x1c342d),hexColor(0xf1fbf3),hexColor(0xb6d0c3),
            hexColor(0x091b16),
     hexColor(0x85e6bb),hexColor(0x13745a),hexColor(0x357d51),hexColor(0xffcd94)),
    Palette(uiText(IDS_ROSE),hexColor(0xfff3f5),white,hexColor(0x442236),hexColor(0x80596c),hexColor(0x392032),
     hexColor(0xa42a60),hexColor(0xa42a60),hexColor(0xbf4262),hexColor(0x954117))
};
