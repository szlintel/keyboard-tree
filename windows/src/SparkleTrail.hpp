#pragma once
// KuroCat 圣诞树版（Christmas Tree edition）
// 原项目：KuroCat — Copyright (c) 2026 chanke17, MIT License（见仓库根目录 LICENSE）
// 新增/修改部分：Copyright (c) 2026 Allen Mai, MIT License（沿用原仓库协议）
//
// 鼠标跟随「仙女棒」拖尾：
//   - 只在鼠标真实移动时撒点，静止不产生粒子（不会一直冒）
//   - 沿本次移动的采样线段补间撒点，高速移动也是连续细碎颗粒，不会断成几个点
//   - 每颗粒子有自己的随机抖动、上浮、闪烁相位与寿命，快速淡出（0.30~0.62s），
//     整体呈现「闪光粉尘」而不是一条实心线
//   - 粒子总数上限 150，绘制只做 3 层圆 + 偶发十字闪光，单帧开销可忽略
// 坐标使用屏幕像素；绘制时由调用方传入覆盖层原点做平移。
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include <cmath>
#include <vector>
#include <algorithm>

using namespace Gdiplus;

// 单颗拖尾光点
struct TrailSpark {
    float x = 0.0f, y = 0.0f;   // 屏幕坐标
    float vx = 0.0f, vy = 0.0f; // 像素/秒
    float age = 0.0f;
    float life = 0.5f;
    float radius = 1.8f;
    float phase = 0.0f;         // 闪烁相位
    int tint = 0;               // 0 暖金白 / 1 粉 / 2 青白
};

class SparkleTrail {
public:
    static constexpr size_t MaxSparks = 180;

    /// 鼠标移动到 (x,y)（屏幕像素），本次位移为 (dx,dy)。
    /// 按累计行程撒点（每 8~16px 一颗，间距随机），和事件频率无关：
    /// 高回报率鼠标不会把轨迹糊成实心线，低速移动也不会一点不出。
    void onMove(float x, float y, float dx, float dy) {
        float dist = std::sqrt(dx * dx + dy * dy);
        if (dist < 0.5f) return;
        float nx = dx / dist, ny = dy / dist;
        float startX = x - dx, startY = y - dy;
        float pos = 0.0f;
        while (true) {
            float need = spacing_ - accum_;
            if (pos + need > dist) {
                accum_ += dist - pos;
                break;
            }
            pos += need;
            accum_ = 0.0f;
            float t = pos / dist;
            if (randUnit() > 0.12f) { // 偶尔漏一颗，避免均匀珠链感
                spawnAt(startX + dx * t, startY + dy * t, nx, ny);
            }
            if (sparks_.size() >= MaxSparks) break;
            spacing_ = randRange(4.0f, 8.0f);
        }
    }

    /// 推进模拟；返回是否还有存活粒子
    bool step(double dt) {
        float f = (float)std::clamp(dt, 0.0, 0.06);
        for (auto& s : sparks_) {
            s.age += f;
            // 轻微减速 + 上浮：像仙女棒火星，不跟随鼠标滑动
            s.vx *= (1.0f - 3.2f * f);
            s.vy = s.vy * (1.0f - 2.4f * f) - 16.0f * f;
            s.x += s.vx * f;
            s.y += s.vy * f;
        }
        sparks_.erase(std::remove_if(sparks_.begin(), sparks_.end(),
                                     [](const TrailSpark& s) { return s.age >= s.life; }),
                      sparks_.end());
        return !sparks_.empty();
    }

    bool empty() const { return sparks_.empty(); }
    void clear() { sparks_.clear(); }
    const std::vector<TrailSpark>& sparks() const { return sparks_; }

    /// 在覆盖层坐标系中绘制（originX/originY 为屏幕坐标 → 局部坐标的偏移）
    static void draw(Graphics& g, const std::vector<TrailSpark>& sparks, float originX, float originY) {
        for (const auto& s : sparks) {
            float p = std::clamp(s.age / std::max(0.05f, s.life), 0.0f, 1.0f);
            float fade = 1.0f - p;
            fade = fade * fade * 0.55f + fade * 0.45f;
            float tw = 0.55f + 0.45f * std::sin(s.phase + s.age * 26.0f);
            if (fade < 0.02f) continue;

            float x = s.x - originX;
            float y = s.y - originY;
            float r = std::max(0.55f, s.radius * (1.0f - 0.30f * p) * (0.80f + 0.25f * tw));

            Color core, glow;
            if (s.tint == 1) {
                core = Color(255, 255, 224, 238);
                glow = Color(255, 255, 138, 196);
            } else if (s.tint == 2) {
                core = Color(255, 226, 248, 255);
                glow = Color(255, 132, 214, 255);
            } else {
                core = Color(255, 255, 251, 232);
                glow = Color(255, 255, 214, 126);
            }

            // 三层柔光：外层光晕 / 中层辉光 / 高亮核心（亮底纸上也要看得清）
            SolidBrush halo(Color((BYTE)std::clamp((int)(52.0f * fade * tw), 0, 255),
                                  glow.GetR(), glow.GetG(), glow.GetB()));
            g.FillEllipse(&halo, x - r * 2.6f, y - r * 2.6f, r * 5.2f, r * 5.2f);

            SolidBrush mid(Color((BYTE)std::clamp((int)(128.0f * fade), 0, 255),
                                 glow.GetR(), glow.GetG(), glow.GetB()));
            g.FillEllipse(&mid, x - r * 1.45f, y - r * 1.45f, r * 2.9f, r * 2.9f);

            SolidBrush br(Color((BYTE)std::clamp((int)(252.0f * fade * (0.75f + 0.25f * tw)), 0, 255),
                                core.GetR(), core.GetG(), core.GetB()));
            g.FillEllipse(&br, x - r * 0.80f, y - r * 0.80f, r * 1.6f, r * 1.6f);

            // 闪到最亮的一瞬间带一根极细的十字光刺（仙女棒的火花感）
            if (tw > 0.96f && fade > 0.45f) {
                Pen pen(Color((BYTE)std::clamp((int)(105.0f * fade), 0, 255),
                              core.GetR(), core.GetG(), core.GetB()),
                        std::max(0.50f, r * 0.22f));
                float L = r * (2.2f + 1.2f * tw);
                g.DrawLine(&pen, x - L, y, x + L, y);
                g.DrawLine(&pen, x, y - L, x, y + L);
            }
        }
    }

private:
    void spawnAt(float x, float y, float nx, float ny) {
        if (sparks_.size() >= MaxSparks) return;
        TrailSpark s;
        float ang = randUnit() * 6.2831853f;
        float off = std::sqrt(randUnit()) * 5.0f; // 横向散布成一条细尘带，而不是一条线
        s.x = x + std::cos(ang) * off;
        s.y = y + std::sin(ang) * off;
        // 不跟随鼠标，只做小范围随机抖动 + 轻微逆向/上浮，形成「散开的粉末」
        s.vx = -nx * randRange(3.0f, 14.0f) + std::cos(ang) * randRange(2.0f, 16.0f);
        s.vy = -ny * randRange(3.0f, 14.0f) + std::sin(ang) * randRange(2.0f, 16.0f)
             - randRange(4.0f, 14.0f);
        s.life = randRange(0.30f, 0.58f);
        s.radius = randRange(0.9f, 2.4f);
        s.phase = randUnit() * 6.2831853f;
        float t = randUnit();
        s.tint = (t < 0.09f) ? 1 : (t < 0.14f ? 2 : 0);
        sparks_.push_back(s);
    }

    float randUnit() {
        rng_ ^= rng_ << 13;
        rng_ ^= rng_ >> 17;
        rng_ ^= rng_ << 5;
        return (float)(rng_ >> 8) / 16777216.0f;
    }
    float randRange(float a, float b) { return a + (b - a) * randUnit(); }

    std::vector<TrailSpark> sparks_;
    float accum_ = 0.0f;      // 上次撒点后已累积的行程
    float spacing_ = 12.0f;   // 下一颗的间距（每次随机）
    unsigned int rng_ = 0x9E3779B9u;
};
