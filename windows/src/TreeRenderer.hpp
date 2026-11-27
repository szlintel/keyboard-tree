#pragma once
// KuroCat 圣诞树版（Christmas Tree edition）
// 原项目：KuroCat — Copyright (c) 2026 chanke17, MIT License（见仓库根目录 LICENSE）
// 新增/修改部分：Copyright (c) 2026 Allen Mai, MIT License（沿用原仓库协议）
//
// 本文件是「圣诞树」角色的全部绘制逻辑：
//   - 树体（三层冷杉树冠 + 树干 + 积雪 + 彩带 + 彩灯 + 装饰球 + 树顶星）
//   - 打字/点击弹出的小星星（复用 CatPhysics::sparkles）
//   - 随机礼物（礼物盒 / 手机 / 游戏机 / 笔记本电脑，CatPhysics::gifts）
// 坐标系统一使用 360x320 的画布（y 轴向下），与猫咪渲染器一致，缩放/旋转/翻转由外层
// Graphics 变换统一处理，因此这里只关心画布坐标。
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include <cmath>
#include <vector>
#include <algorithm>
#include "CatPhysics.hpp"
#include "../../shared/SkinSpec.hpp"

using namespace Gdiplus;   // 本文件全部使用 GDI+ 绘制

// ---------------------------------------------------------------------------
// 配色：从 SkinSpec.palette 映射到树体各部位，保证「换树皮肤」和「换猫皮肤」一样简单
//   body       → 树冠主色          bodyShade → 树冠暗部（渐变底）
//   belly      → 树冠亮部（分层提亮）
//   legs       → 树干              paws      → 树干暗部
//   points     → 装饰球主色        earOuter  → 装饰球点缀色
//   nose       → 彩灯主色          stripes   → 彩灯副色
//   earInner   → 彩灯第三色        tail      → 彩带
//   tailTip    → 积雪色            iris      → 树顶星（会被设置里的「星星颜色」覆盖）
// ---------------------------------------------------------------------------
struct TreeLook {
    Gdiplus::Color foliage[3];   // 0 = 底层(宽) … 2 = 顶层(窄)
    Gdiplus::Color trunk, trunkShade;
    Gdiplus::Color lights[4];
    Gdiplus::Color ornaments[4];
    Gdiplus::Color star, ribbon, snow;
};

inline Gdiplus::Color treeColorOf(const SkinColor& c, Gdiplus::Color fallback) {
    if (!c.set) return fallback;
    auto b = [](double v) { return (BYTE)std::lround(std::clamp(v, 0.0, 1.0) * 255.0); };
    return Gdiplus::Color(b(c.a), b(c.r), b(c.g), b(c.b));
}

inline Gdiplus::Color treeMix(Gdiplus::Color a, Gdiplus::Color b, float t) {
    t = std::clamp(t, 0.0f, 1.0f);
    return Gdiplus::Color(255,
        (BYTE)std::lround(a.GetR() + (b.GetR() - a.GetR()) * t),
        (BYTE)std::lround(a.GetG() + (b.GetG() - a.GetG()) * t),
        (BYTE)std::lround(a.GetB() + (b.GetB() - a.GetB()) * t));
}

inline Gdiplus::Color treeShade(Gdiplus::Color c, float k) {
    auto f = [&](BYTE v) { return (BYTE)std::clamp((int)std::lround(v * k), 0, 255); };
    return Gdiplus::Color(c.GetA(), f(c.GetR()), f(c.GetG()), f(c.GetB()));
}

inline Gdiplus::Color treeWithAlpha(Gdiplus::Color c, BYTE a) {
    return Gdiplus::Color(a, c.GetR(), c.GetG(), c.GetB());
}

// 四款内置圣诞树配色（用户新增）。id 固定，便于导入皮肤与内置皮肤共存。
inline const SkinSpec& builtInTreeSkin(TreeTheme theme) {
    static const std::vector<SkinSpec> trees = [] {
        auto hx = [](unsigned int rgb) { return SkinColor::hex(rgb); };
        std::vector<SkinSpec> v(4);

        SkinSpec& g = v[0];
        g.id = "tree:0"; g.name = "经典圣诞绿"; g.builtIn = true; g.renderStyle = SkinRenderStyle::Tree;
        g.palette.body = hx(0x1F6B3A); g.palette.belly = hx(0x2E8B4F); g.palette.bodyShade = hx(0x17512C);
        g.palette.legs = hx(0x6B4423); g.palette.paws = hx(0x4E3018);
        g.palette.points = hx(0xD62839); g.palette.earOuter = hx(0xF2C14E); g.palette.earInner = hx(0x4CC9F0);
        g.palette.nose = hx(0xFF5C5C); g.palette.stripes = hx(0xFFD54A);
        g.palette.tail = hx(0xD9A441); g.palette.tailTip = hx(0xFFFFFF);
        g.palette.iris = hx(0xFFD54A);

        SkinSpec& s = v[1];
        s.id = "tree:1"; s.name = "雪夜蓝"; s.builtIn = true; s.renderStyle = SkinRenderStyle::Tree;
        s.palette.body = hx(0x1B3A57); s.palette.belly = hx(0x2A5A7F); s.palette.bodyShade = hx(0x12293D);
        s.palette.legs = hx(0x4A3B33); s.palette.paws = hx(0x332823);
        s.palette.points = hx(0xBFD9E8); s.palette.earOuter = hx(0x8FB8D6); s.palette.earInner = hx(0x6FE3FF);
        s.palette.nose = hx(0x6FE3FF); s.palette.stripes = hx(0xFFFFFF);
        s.palette.tail = hx(0xA9C7DD); s.palette.tailTip = hx(0xFFFFFF);
        s.palette.iris = hx(0xBFE9FF);

        SkinSpec& p = v[2];
        p.id = "tree:2"; p.name = "粉金铃铛"; p.builtIn = true; p.renderStyle = SkinRenderStyle::Tree;
        p.palette.body = hx(0x24543F); p.palette.belly = hx(0x3A7A5A); p.palette.bodyShade = hx(0x1A3F2F);
        p.palette.legs = hx(0x7A5A33); p.palette.paws = hx(0x5A3F22);
        p.palette.points = hx(0xE8A0B4); p.palette.earOuter = hx(0xE7C877); p.palette.earInner = hx(0xFFD1DC);
        p.palette.nose = hx(0xFFD1DC); p.palette.stripes = hx(0xF6D77A);
        p.palette.tail = hx(0xE7C877); p.palette.tailTip = hx(0xFFFFFF);
        p.palette.iris = hx(0xF6D77A);

        SkinSpec& n = v[3];
        n.id = "tree:3"; n.name = "暗夜霓虹"; n.builtIn = true; n.renderStyle = SkinRenderStyle::Tree;
        n.palette.body = hx(0x10241C); n.palette.belly = hx(0x16382A); n.palette.bodyShade = hx(0x0A1712);
        n.palette.legs = hx(0x3A2F2A); n.palette.paws = hx(0x241C18);
        n.palette.points = hx(0xFF3FA4); n.palette.earOuter = hx(0x4CF2D0); n.palette.earInner = hx(0x8CFF3F);
        n.palette.nose = hx(0x8CFF3F); n.palette.stripes = hx(0xFF3FA4);
        n.palette.tail = hx(0x4CF2D0); n.palette.tailTip = hx(0xE6FF57);
        n.palette.iris = hx(0xE6FF57);
        return v;
    }();
    int i = std::clamp((int)theme, 0, (int)trees.size() - 1);
    return trees[(size_t)i];
}

inline TreeLook treeLookFor(const SkinSpec& skin, EyeColorTheme eye, bool overrideIris) {
    const SkinPalette& p = skin.palette;
    TreeLook l{};
    Gdiplus::Color base = treeColorOf(p.body, Gdiplus::Color(255, 0x2E, 0x8B, 0x4F));
    l.foliage[0] = base;
    l.foliage[1] = treeColorOf(p.belly, treeMix(base, Gdiplus::Color(255, 255, 255), 0.14f));
    l.foliage[2] = treeColorOf(p.bodyShade, treeShade(base, 0.82f));
    l.trunk = treeColorOf(p.legs, Gdiplus::Color(255, 0x6B, 0x44, 0x23));
    l.trunkShade = treeColorOf(p.paws, treeShade(l.trunk, 0.78f));

    Gdiplus::Color o1 = treeColorOf(p.points, Gdiplus::Color(255, 0xD6, 0x28, 0x39));
    Gdiplus::Color o2 = treeColorOf(p.earOuter, Gdiplus::Color(255, 0xF2, 0xC1, 0x4E));
    Gdiplus::Color o3 = treeColorOf(p.earInner, Gdiplus::Color(255, 0x4C, 0xC9, 0xF0));
    l.ornaments[0] = o1; l.ornaments[1] = o2; l.ornaments[2] = o3;
    l.ornaments[3] = treeMix(o1, Gdiplus::Color(255, 255, 255), 0.45f);

    l.lights[0] = treeColorOf(p.nose, Gdiplus::Color(255, 0xFF, 0x5C, 0x5C));
    l.lights[1] = treeColorOf(p.stripes, Gdiplus::Color(255, 0xFF, 0xD5, 0x4A));
    l.lights[2] = o3;
    l.lights[3] = treeColorOf(p.tail, Gdiplus::Color(255, 0xFF, 0xFF, 0xFF));
    l.ribbon = treeColorOf(p.tail, Gdiplus::Color(255, 0xD9, 0xA4, 0x41));
    l.snow = treeColorOf(p.tailTip, Gdiplus::Color(255, 0xFF, 0xFF, 0xFF));
    // 树顶星：用户在设置里手动挑了「星星颜色」就优先用它，否则用皮肤自带 iris，再否则用默认金色
    l.star = treeColorOf(p.iris, Gdiplus::Color(255, 0xFF, 0xD5, 0x4A));
    if (overrideIris || !p.iris.set) {
        static const unsigned int eyeRgb[7] = { 0xD4FF3F, 0x7FD8FF, 0xFFB74D, 0x6FE3FF, 0xFFC46B, 0xB8C98A, 0xD4B24A };
        unsigned int rgb = eyeRgb[std::clamp((int)eye, 0, 6)];
        l.star = Gdiplus::Color(255, (rgb >> 16) & 255, (rgb >> 8) & 255, rgb & 255);
    }
    return l;
}

class TreeRenderer {
public:
    // 画布几何（360x320，y 轴向下）
    static constexpr float ApexY[3] = { 38.0f, 74.0f, 118.0f };
    static constexpr float BaseY[3] = { 150.0f, 212.0f, 272.0f };
    static constexpr float HalfW[3] = { 62.0f, 88.0f, 112.0f };
    static constexpr float CenterX = 180.0f;
    static constexpr float GroundY = 301.0f;
    static constexpr float StarY = 25.0f;

    // 树形命中检测：点击/穿透都以它为准，避免整块 360x320 挡住桌面
    static bool hitTest(Pt p) {
        if (p.x >= 164.0f && p.x <= 196.0f && p.y >= 256.0f && p.y <= 309.0f) return true;  // 树干
        if (std::hypot(p.x - CenterX, p.y - StarY) <= 19.0f) return true;                     // 树顶星
        for (int i = 0; i < 3; ++i) {
            if (p.y < ApexY[i] || p.y > BaseY[i]) continue;
            float u = (p.y - ApexY[i]) / (BaseY[i] - ApexY[i]);
            if (std::fabs(p.x - CenterX) <= HalfW[i] * u + 5.0f) return true;
        }
        return false;
    }

    static void draw(Gdiplus::Graphics& g, const CatPhysics& physics, const CatSettings& settings, const SkinSpec& skin) {
        using namespace Gdiplus;
        TreeLook look = treeLookFor(skin, settings.eyeTheme, settings.overrideSkinIris);
        g.SetSmoothingMode(SmoothingModeHighQuality);
        g.SetPixelOffsetMode(PixelOffsetModeHighQuality);

        // 呼吸 + 打字回弹（压扁/拉伸）+ 轻微摇摆，让静止的树也“活着”
        float breathe = std::sin(physics.time * 1.6f) * 1.1f;
        float squash = std::clamp(physics.treeSquash.value, 0.90f, 1.10f);
        float lean = std::clamp(physics.treeLean.value, -0.06f, 0.06f);

        GraphicsState st = g.Save();
        g.TranslateTransform(CenterX, GroundY);
        g.RotateTransform(lean * 57.29578f);
        g.ScaleTransform(1.0f, squash);
        g.TranslateTransform(-CenterX, -GroundY + breathe);

        drawBaseShadow(g, look);
        drawGiftsAtBase(g, look);
        drawTrunk(g, look, settings.whiteOutline);

        for (int i = 2; i >= 0; --i) drawTier(g, i, look, settings.whiteOutline);
        drawSnowCaps(g, look);
        for (int i = 2; i >= 0; --i) drawGarland(g, i, physics, look);
        drawOrnaments(g, physics, look);
        drawTopperStar(g, physics, look);
        g.Restore(st);

        drawParticles(g, physics, look);
    }

private:
    // ---------------------------------------------------------------- 基础部件
    static void addRoundedRect(GraphicsPath& path, RectF r, float radius) {
        float d = radius * 2.0f;
        if (d > std::min(r.Width, r.Height)) d = std::min(r.Width, r.Height);
        if (d <= 0.1f) { path.AddRectangle(r); return; }
        path.AddArc(r.X, r.Y, d, d, 180.0f, 90.0f);
        path.AddArc(r.GetRight() - d, r.Y, d, d, 270.0f, 90.0f);
        path.AddArc(r.GetRight() - d, r.GetBottom() - d, d, d, 0.0f, 90.0f);
        path.AddArc(r.X, r.GetBottom() - d, d, d, 90.0f, 90.0f);
        path.CloseFigure();
    }

    static void drawBaseShadow(Graphics& g, const TreeLook& look) {
        SolidBrush snow(treeWithAlpha(look.snow, 46));
        g.FillEllipse(&snow, RectF(52.0f, GroundY - 9.0f, 256.0f, 20.0f));
        SolidBrush dark(Color(38, 0, 0, 0));
        g.FillEllipse(&dark, RectF(96.0f, GroundY - 3.0f, 168.0f, 13.0f));
    }

    static void drawTrunk(Graphics& g, const TreeLook& look, bool outline) {
        GraphicsPath path;
        path.StartFigure();
        path.AddBezier(PointF(171.0f, GroundY - 2.0f), PointF(171.0f, 288.0f), PointF(173.0f, 272.0f), PointF(174.0f, 262.0f));
        path.AddLine(PointF(186.0f, 262.0f), PointF(189.0f, GroundY - 2.0f));
        path.CloseFigure();
        if (outline) {
            Pen pen(Color(245, 255, 255, 255), 3.2f);
            pen.SetLineJoin(LineJoinRound);
            g.DrawPath(&pen, &path);
        }
        SolidBrush br(look.trunk);
        g.FillPath(&br, &path);
        // 树皮纹理
        Pen bark(treeWithAlpha(look.trunkShade, 150), 1.6f);
        bark.SetLineCap(LineCapRound, LineCapRound, DashCapRound);
        g.DrawLine(&bark, PointF(177.0f, 268.0f), PointF(177.0f, 296.0f));
        g.DrawLine(&bark, PointF(183.0f, 264.0f), PointF(183.0f, 294.0f));
    }

    static void buildTierPath(GraphicsPath& path, int i) {
        float ay = ApexY[i], by = BaseY[i], hw = HalfW[i];
        float mid = ay + (by - ay) * 0.55f;
        path.StartFigure();
        path.AddBezier(PointF(CenterX, ay), PointF(CenterX + hw * 0.30f, mid),
                       PointF(CenterX + hw * 0.88f, by - 12.0f), PointF(CenterX + hw, by));
        path.AddBezier(PointF(CenterX + hw, by), PointF(CenterX + hw * 0.45f, by + 10.0f),
                       PointF(CenterX - hw * 0.45f, by + 10.0f), PointF(CenterX - hw, by));
        path.AddBezier(PointF(CenterX - hw, by), PointF(CenterX - hw * 0.88f, by - 12.0f),
                       PointF(CenterX - hw * 0.30f, mid), PointF(CenterX, ay));
        path.CloseFigure();
    }

    static void drawTier(Graphics& g, int i, const TreeLook& look, bool outline) {
        GraphicsPath path;
        buildTierPath(path, i);
        if (outline) {
            Pen pen(Color(245, 255, 255, 255), 3.4f);
            pen.SetLineJoin(LineJoinRound);
            g.DrawPath(&pen, &path);
        }
        // 每层由亮到暗的竖向渐变，层号越小越亮，形成层次
        Gdiplus::Color top = treeMix(look.foliage[1], Gdiplus::Color(255, 255, 255), 0.06f + 0.03f * (float)(2 - i));
        Gdiplus::Color bottom = treeMix(look.foliage[2], look.foliage[0], 0.35f);
        LinearGradientBrush br(RectF(CenterX - HalfW[i], ApexY[i], HalfW[i] * 2.0f, BaseY[i] - ApexY[i] + 10.0f), top, bottom, LinearGradientModeVertical);
        g.FillPath(&br, &path);
        // 枝梢高光：沿下沿画一条更亮的细边
        Pen rim(treeWithAlpha(look.foliage[1], 90), 1.8f);
        rim.SetLineCap(LineCapRound, LineCapRound, DashCapRound);
        g.DrawPath(&rim, &path);
    }

    static void drawSnowCaps(Graphics& g, const TreeLook& look) {
        Pen snow(treeWithAlpha(look.snow, 210), 4.0f);
        snow.SetLineCap(LineCapRound, LineCapRound, DashCapRound);
        for (int i = 2; i >= 0; --i) {
            float by = BaseY[i], hw = HalfW[i];
            GraphicsPath p;
            p.StartFigure();
            p.AddBezier(PointF(CenterX - hw * 0.66f, by + 2.0f),
                        PointF(CenterX - hw * 0.28f, by + 17.0f),
                        PointF(CenterX + hw * 0.28f, by + 17.0f),
                        PointF(CenterX + hw * 0.66f, by + 2.0f));
            g.DrawPath(&snow, &p);
        }
    }

    // ---------------------------------------------------------------- 彩灯 / 装饰
    static void drawGarland(Graphics& g, int i, const CatPhysics& physics, const TreeLook& look) {
        float ay = ApexY[i], by = BaseY[i], hw = HalfW[i];
        float yMid = ay + (by - ay) * 0.62f;
        float energy = std::clamp(physics.treeFlash.value, 0.0f, 1.0f);
        const int steps = 26;
        PointF prev(0, 0);
        for (int s = 0; s <= steps; ++s) {
            float t = (float)s / (float)steps;
            float x = CenterX + (t * 2.0f - 1.0f) * hw * 0.80f;
            float sag = std::sin(t * 3.14159f) * 9.0f;
            PointF pt(x, yMid + sag);
            if (s > 0) {
                Pen line(treeWithAlpha(look.ribbon, 190), 1.7f);
                line.SetLineCap(LineCapRound, LineCapRound, DashCapRound);
                g.DrawLine(&line, prev, pt);
            }
            prev = pt;
        }
        // 灯泡：颜色轮转 + 随打字加速闪烁
        int bulbs = 5 + i * 3;
        for (int b = 0; b < bulbs; ++b) {
            float t = (float)(b + 0.5f) / (float)bulbs;
            float x = CenterX + (t * 2.0f - 1.0f) * hw * 0.78f;
            float y = yMid + std::sin(t * 3.14159f) * 9.0f + 3.0f;
            float pulse = 0.55f + 0.45f * std::sin(physics.time * 3.4f + (float)(b + i * 3) * 0.9f);
            float glow = std::clamp(pulse * 0.65f + energy * 0.55f, 0.0f, 1.0f);
            Gdiplus::Color c = look.lights[(b + i) % 4];
            SolidBrush halo(treeWithAlpha(c, (BYTE)(70 * glow)));
            g.FillEllipse(&halo, RectF(x - 6.5f, y - 6.5f, 13.0f, 13.0f));
            SolidBrush core(treeWithAlpha(c, (BYTE)(140 + 110 * glow)));
            g.FillEllipse(&core, RectF(x - 2.6f, y - 2.6f, 5.2f, 5.2f));
        }
    }

    static void drawOrnaments(Graphics& g, const CatPhysics& physics, const TreeLook& look) {
        struct Spot { int tier; float u; float side; float r; int color; };
        static const Spot spots[] = {
            { 2, 0.30f, -0.55f, 5.4f, 0 }, { 2, 0.46f, 0.62f, 4.8f, 1 }, { 2, 0.66f, -0.30f, 5.0f, 2 },
            { 1, 0.28f, 0.58f, 6.0f, 1 }, { 1, 0.40f, -0.62f, 5.4f, 0 }, { 1, 0.60f, 0.34f, 5.6f, 3 },
            { 1, 0.74f, -0.48f, 5.2f, 2 },
            { 0, 0.30f, -0.58f, 6.4f, 0 }, { 0, 0.44f, 0.55f, 5.8f, 2 }, { 0, 0.58f, -0.42f, 6.0f, 1 },
            { 0, 0.72f, 0.36f, 5.6f, 3 }, { 0, 0.84f, -0.52f, 5.4f, 0 }
        };
        float sway = std::sin(physics.time * 1.9f) * 0.7f;
        for (const Spot& s : spots) {
            int i = s.tier;
            float y = ApexY[i] + (BaseY[i] - ApexY[i]) * s.u;
            float halfW = HalfW[i] * ((y - ApexY[i]) / (BaseY[i] - ApexY[i]));
            float x = CenterX + halfW * s.side + sway * (1.0f - s.u);
            Gdiplus::Color c = look.ornaments[s.color % 4];
            SolidBrush body(c);
            g.FillEllipse(&body, RectF(x - s.r, y - s.r, s.r * 2.0f, s.r * 2.0f));
            SolidBrush shine(Color(150, 255, 255, 255));
            g.FillEllipse(&shine, RectF(x - s.r * 0.45f, y - s.r * 0.60f, s.r * 0.55f, s.r * 0.55f));
            Pen hook(treeWithAlpha(look.ribbon, 170), 1.1f);
            g.DrawLine(&hook, PointF(x, y - s.r), PointF(x, y - s.r - 3.0f));
        }
    }

    static void drawFivePointStar(Graphics& g, float cx, float cy, float outer, float inner, float rotationRad, Gdiplus::Color fill, Gdiplus::Color edge, float edgeW) {
        PointF pts[10];
        for (int k = 0; k < 10; ++k) {
            float r = (k % 2 == 0) ? outer : inner;
            float a = rotationRad - 3.14159f * 0.5f + (float)k * 3.14159f / 5.0f;
            pts[k] = PointF(cx + std::cos(a) * r, cy + std::sin(a) * r);
        }
        SolidBrush br(fill);
        g.FillPolygon(&br, pts, 10);
        if (edgeW > 0.0f) {
            Pen pen(edge, edgeW);
            pen.SetLineJoin(LineJoinRound);
            g.DrawPolygon(&pen, pts, 10);
        }
    }

    static void drawTopperStar(Graphics& g, const CatPhysics& physics, const TreeLook& look) {
        float pulse = 1.0f + std::sin(physics.time * 2.6f) * 0.05f;
        float rot = physics.time * 0.45f;
        float outer = 15.5f * pulse;
        // 光晕
        for (int i = 3; i >= 1; --i) {
            SolidBrush halo(treeWithAlpha(look.star, (BYTE)(18 + i * 8)));
            float rr = outer * (1.6f + 0.35f * (float)i);
            g.FillEllipse(&halo, RectF(CenterX - rr, StarY - rr, rr * 2.0f, rr * 2.0f));
        }
        drawFivePointStar(g, CenterX, StarY, outer, outer * 0.44f, rot, look.star,
                          treeWithAlpha(look.star, 255), 1.2f);
        SolidBrush core(Color(235, 255, 252, 220));
        g.FillEllipse(&core, RectF(CenterX - 2.4f, StarY - 2.4f, 4.8f, 4.8f));
    }

    // ---------------------------------------------------------------- 礼物图标
    // kind: 0 = 礼物盒, 1 = 手机, 2 = 游戏机, 3 = 笔记本电脑
    static void drawGiftIcon(Graphics& g, int kind, float cx, float cy, float s, float rotDeg,
                             const TreeLook& look, bool shadow = true) {
        GraphicsState st = g.Save();
        g.TranslateTransform(cx, cy);
        g.RotateTransform(rotDeg);
        g.ScaleTransform(s, s);
        if (shadow) {
            SolidBrush sh(Color(48, 0, 0, 0));
            g.FillEllipse(&sh, RectF(-11.0f, 9.0f, 22.0f, 5.0f));
        }
        switch (kind) {
            case 1: {  // 手机
                GraphicsPath body;
                addRoundedRect(body, RectF(-5.5f, -10.0f, 11.0f, 20.0f), 2.4f);
                SolidBrush b(Color(255, 40, 44, 52));
                g.FillPath(&b, &body);
                GraphicsPath screen;
                addRoundedRect(screen, RectF(-4.2f, -8.4f, 8.4f, 15.2f), 1.4f);
                SolidBrush sc(Color(255, 92, 200, 255));
                g.FillPath(&sc, &screen);
                SolidBrush dot(Color(255, 235, 235, 240));
                g.FillEllipse(&dot, RectF(-1.0f, 7.4f, 2.0f, 2.0f));
                // 屏幕上的小星星
                drawFivePointStar(g, 0.0f, -2.2f, 3.0f, 1.3f, 0.0f, Color(255, 255, 255, 255), Color(0, 0, 0, 0), 0.0f);
                break;
            }
            case 2: {  // 游戏机
                GraphicsPath body;
                addRoundedRect(body, RectF(-11.0f, -6.6f, 22.0f, 13.2f), 4.6f);
                SolidBrush b(Color(255, 46, 48, 58));
                g.FillPath(&b, &body);
                SolidBrush pad(Color(255, 24, 25, 30));
                g.FillRectangle(&pad, RectF(-8.4f, -2.0f, 5.4f, 1.9f));
                g.FillRectangle(&pad, RectF(-6.6f, -3.8f, 1.9f, 5.4f));
                SolidBrush a1(look.ornaments[0]);
                SolidBrush a2(look.ornaments[2]);
                g.FillEllipse(&a1, RectF(3.2f, -3.6f, 3.0f, 3.0f));
                g.FillEllipse(&a2, RectF(6.4f, -0.6f, 3.0f, 3.0f));
                Pen edge(Color(90, 255, 255, 255), 0.8f);
                g.DrawPath(&edge, &body);
                break;
            }
            case 3: {  // 笔记本电脑
                GraphicsPath screen;
                addRoundedRect(screen, RectF(-8.5f, -9.5f, 17.0f, 12.0f), 1.6f);
                SolidBrush b(Color(255, 70, 76, 88));
                g.FillPath(&b, &screen);
                SolidBrush sc(Color(255, 120, 220, 255));
                g.FillRectangle(&sc, RectF(-7.2f, -8.2f, 14.4f, 9.4f));
                GraphicsPath base;
                addRoundedRect(base, RectF(-11.0f, 2.6f, 22.0f, 3.4f), 1.4f);
                SolidBrush bb(Color(255, 176, 180, 190));
                g.FillPath(&bb, &base);
                Pen edge(Color(70, 0, 0, 0), 0.8f);
                g.DrawPath(&edge, &base);
                break;
            }
            default: {  // 礼物盒
                Gdiplus::Color box = look.ornaments[1];
                Gdiplus::Color band = look.ribbon;
                GraphicsPath body;
                addRoundedRect(body, RectF(-9.0f, -6.5f, 18.0f, 14.0f), 1.8f);
                SolidBrush b(box);
                g.FillPath(&b, &body);
                GraphicsPath lid;
                addRoundedRect(lid, RectF(-10.0f, -9.0f, 20.0f, 3.6f), 1.2f);
                SolidBrush lb(treeShade(box, 0.9f));
                g.FillPath(&lb, &lid);
                SolidBrush rb(band);
                g.FillRectangle(&rb, RectF(-1.7f, -9.0f, 3.4f, 16.5f));
                g.FillRectangle(&rb, RectF(-9.0f, -2.6f, 18.0f, 2.8f));
                // 蝴蝶结
                g.FillEllipse(&rb, RectF(-5.4f, -12.4f, 4.6f, 4.0f));
                g.FillEllipse(&rb, RectF(0.8f, -12.4f, 4.6f, 4.0f));
                g.FillEllipse(&rb, RectF(-1.5f, -11.8f, 3.0f, 3.0f));
                Pen edge(Color(70, 0, 0, 0), 0.8f);
                g.DrawPath(&edge, &body);
                break;
            }
        }
        g.Restore(st);
    }

    static void drawGiftsAtBase(Graphics& g, const TreeLook& look) {
        drawGiftIcon(g, 0, 118.0f, 300.0f, 1.15f, -6.0f, look);
        drawGiftIcon(g, 3, 242.0f, 302.0f, 0.95f, 8.0f, look);
        drawGiftIcon(g, 0, 214.0f, 305.0f, 0.78f, -3.0f, look);
    }

    // ---------------------------------------------------------------- 星星 / 礼物粒子
    static void drawSparkle(Graphics& g, float x, float y, float r, Gdiplus::Color c) {
        GraphicsPath star;
        PointF p[4] = { PointF(x, y - r), PointF(x + r, y), PointF(x, y + r), PointF(x - r, y) };
        const float k = r * 0.22f;
        star.StartFigure();
        star.AddBezier(p[0], PointF(x + k, y - k), PointF(x + r * 0.35f, y - k), p[1]);
        star.AddBezier(p[1], PointF(x + k, y + k), PointF(x + r * 0.35f, y + k), p[2]);
        star.AddBezier(p[2], PointF(x - k, y + k), PointF(x - r * 0.35f, y + k), p[3]);
        star.AddBezier(p[3], PointF(x - k, y - k), PointF(x - r * 0.35f, y - k), p[0]);
        star.CloseFigure();
        SolidBrush b(c);
        g.FillPath(&b, &star);
    }

    static void drawParticles(Graphics& g, const CatPhysics& physics, const TreeLook& look) {
        using namespace Gdiplus;
        // 星星：生命周期内放大 + 淡出 + 轻微自旋（四角闪光）
        for (const auto& sp : physics.sparkles) {
            if (sp.isSleepZ) continue;
            float p = std::clamp(sp.age / std::max(0.05f, sp.lifetime), 0.0f, 1.0f);
            float r = 3.0f + p * 3.0f;
            BYTE a = (BYTE)(std::sin(p * 3.14159f) * 240.0f);
            if (a < 6) continue;
            Gdiplus::Color c = treeMix(look.star, Gdiplus::Color(255, 255, 255), 0.25f);
            GraphicsState gs = g.Save();
            g.TranslateTransform(sp.position.x, sp.position.y);
            g.RotateTransform(p * 140.0f);
            drawSparkle(g, 0.0f, 0.0f, r, treeWithAlpha(c, a));
            g.Restore(gs);
        }
        // 礼物：抛物线飞出 + 旋转 + 缩放入场
        for (const auto& gift : physics.gifts) {
            float p = std::clamp(gift.age / std::max(0.05f, gift.lifetime), 0.0f, 1.0f);
            if (p > 0.94f) continue;
            float scale = gift.scale * (p < 0.12f ? (p / 0.12f) : 1.0f) * (p > 0.8f ? (1.0f - (p - 0.8f) / 0.2f) : 1.0f);
            drawGiftIcon(g, gift.kind, gift.position.x, gift.position.y, std::max(0.15f, scale),
                         gift.rotation, look);
        }
    }
};
