#pragma once
// Pictures stored in the program: PNG files for photos and backgrounds, SVG files
// for icons. The files are in client/res and are listed in EnglishPractice.rc.
#include <windows.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <gdiplus.h>

#ifdef _MSC_VER
#pragma warning(push, 0)
#pragma warning(disable:4996)
#if _MSC_VER < 1800
// Visual Studio 2010 lacks these two functions of the SVG reader.
#define strtoll _strtoi64
inline float roundf(float value) { return value < 0 ? ceilf(value - .5f) : floorf(value + .5f); }
#endif
#endif
#define NANOSVG_IMPLEMENTATION
#include "../../include/nanosvg.h"
#ifdef _MSC_VER
#pragma warning(pop)
#endif

inline std::string resourceBytes(int id) {
    HMODULE module = GetModuleHandleW(NULL);
    HRSRC found = FindResourceW(module, MAKEINTRESOURCEW(id), RT_RCDATA);
    HGLOBAL data = found ? LoadResource(module, found) : NULL;
    const char *bytes = data ? static_cast<const char *>(LockResource(data)) : NULL;
    return bytes ? std::string(bytes, SizeofResource(module, found)) : std::string();
}

// A PNG file. The bitmap is NULL if it cannot be read.
struct PngImage {
    IStream *stream;
    Gdiplus::Bitmap *bitmap;

    explicit PngImage(int id) : stream(NULL), bitmap(NULL) {
        const std::string bytes = resourceBytes(id);
        if (bytes.empty() || FAILED(CreateStreamOnHGlobal(NULL, TRUE, &stream)))
            return;
        LARGE_INTEGER zero = {};
        ULONG count = 0;
        if (FAILED(stream->Write(bytes.data(), ULONG(bytes.size()), &count)) || count != bytes.size() ||
            FAILED(stream->Seek(zero, STREAM_SEEK_SET, NULL)))
            return;
        bitmap = Gdiplus::Bitmap::FromStream(stream);
        if (bitmap && bitmap->GetLastStatus() != Gdiplus::Ok) {
            delete bitmap;
            bitmap = NULL;
        }
    }

    ~PngImage() {
        delete bitmap;
        if (stream)
            stream->Release();
    }

private:
    PngImage(const PngImage &);
    PngImage &operator=(const PngImage &);
};

// An SVG file drawn in one color. The colors in the file are not used, but a
// gradient changes from the icon color to a second color.
// Text, filters and embedded pictures of SVG are not supported.
class SvgImage {
    NSVGimage *image;

    static Gdiplus::Color faded(Gdiplus::Color color, float opacity) {
        return Gdiplus::Color(BYTE(color.GetA() * opacity + .5f), color.GetR(), color.GetG(), color.GetB());
    }

public:
    explicit SvgImage(int id) : image(NULL) {
        std::string text = resourceBytes(id);
        text.push_back('\0'); // the reader changes this copy
        image = nsvgParse(&text[0], "px", 96);
    }

    ~SvgImage() {
        if (image)
            nsvgDelete(image);
    }

    void draw(Gdiplus::Graphics &g, float x, float y, float size, Gdiplus::Color color,
              Gdiplus::Color second) const {
        using namespace Gdiplus;
        if (!image || image->width <= 0 || image->height <= 0)
            return;
        const GraphicsState saved = g.Save();
        const float scale = size / std::max(image->width, image->height);
        g.TranslateTransform(x, y);
        g.ScaleTransform(scale, scale);
        g.SetSmoothingMode(SmoothingModeAntiAlias);
        for (const NSVGshape *shape = image->shapes; shape; shape = shape->next) {
            if (!(shape->flags & NSVG_FLAGS_VISIBLE))
                continue;
            GraphicsPath outline(shape->fillRule == NSVG_FILLRULE_EVENODD ? FillModeAlternate : FillModeWinding);
            for (const NSVGpath *path = shape->paths; path; path = path->next) {
                // Each path is a start point and three points for every curve.
                if (path->npts < 4)
                    continue;
                outline.StartFigure();
                outline.AddBeziers(reinterpret_cast<const PointF *>(path->pts), path->npts);
                if (path->closed)
                    outline.CloseFigure();
            }
            const Color main = faded(color, shape->opacity);
            if (shape->fill.type == NSVG_PAINT_COLOR) {
                SolidBrush brush(main);
                g.FillPath(&brush, &outline);
            } else if (shape->fill.type != NSVG_PAINT_NONE) {
                const float *box = shape->bounds;
                LinearGradientBrush brush(PointF(box[0] - .5f, box[1] - .5f), PointF(box[2], box[3] + .5f), main,
                                          faded(second, shape->opacity));
                g.FillPath(&brush, &outline);
            }
            if (shape->stroke.type != NSVG_PAINT_NONE && shape->strokeWidth > 0) {
                Pen pen(main, shape->strokeWidth);
                const LineCap cap = shape->strokeLineCap == NSVG_CAP_ROUND    ? LineCapRound
                                    : shape->strokeLineCap == NSVG_CAP_SQUARE ? LineCapSquare
                                                                              : LineCapFlat;
                pen.SetLineCap(cap, cap, DashCapFlat);
                pen.SetLineJoin(shape->strokeLineJoin == NSVG_JOIN_ROUND   ? LineJoinRound
                                : shape->strokeLineJoin == NSVG_JOIN_BEVEL ? LineJoinBevel
                                                                           : LineJoinMiter);
                g.DrawPath(&pen, &outline);
            }
        }
        g.Restore(saved);
    }

private:
    SvgImage(const SvgImage &);
    SvgImage &operator=(const SvgImage &);
};
