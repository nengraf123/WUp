#pragma once

#include <raylib.h>
#include <math.h>

// =====================================================================
//  Анимация выезда окна
// =====================================================================

struct WindowSlide {
    float shownY;     // позиция, когда окно в фокусе
    float hiddenY;    // позиция, когда окно спрятано
    float duration;   // длительность анимации, сек
    float progress;   // 0 = спрятано, 1 = показано
    int   lastY;      // последняя отправленная композитору позиция
    bool  active;     // идёт ли анимация прямо сейчас
};

static float EaseInOutCubic(float t)
{
    return t < 0.5f ? 4.0f * t * t * t
                    : 1.0f - powf(-2.0f * t + 2.0f, 3.0f) / 2.0f;
}

static float MoveTowards(float value, float target, float step)
{
    return (value < target) ? fminf(value + step, target)
                            : fmaxf(value - step, target);
}

// Двигает окно, только если координата реально изменилась
static void SlideApplyPosition(WindowSlide *s)
{
    float e = EaseInOutCubic(s->progress);
    int y = (int)lroundf(s->hiddenY + (s->shownY - s->hiddenY) * e);

    if (y != s->lastY) {
        SetWindowPosition(0, y);
        s->lastY = y;
    }
}

// После сна GetFrameTime() огромный, поэтому первый кадр берём фиксированным
static float SlideDeltaTime(WindowSlide *s)
{
    if (!s->active) {
        s->active = true;
        DisableEventWaiting();      // просыпаемся и крутимся на 60 FPS
        return 1.0f / 60.0f;
    }
    return fminf(GetFrameTime(), 0.05f);
}

static void SlideStop(WindowSlide *s, bool sleep)
{
    if (s->active) {
        s->active = false;
        if (sleep) EnableEventWaiting();   // спим только когда спрятано
    }
}

// Вызывать после InitWindow
static WindowSlide SlideCreate(float shownY, float hiddenY, float duration)
{
    WindowSlide s = { shownY, hiddenY, duration, 1.0f, (int)lroundf(shownY), false };
    SetWindowPosition(0, s.lastY);
    EnableEventWaiting();
    return s;
}

// Единственное, что нужно вызывать каждый кадр
static void SlideUpdate(WindowSlide *s)
{
    float target = IsWindowFocused() ? 1.0f : 0.0f;

    if (s->progress == target) {
        SlideStop(s, target == 0.0f);
        return;
    }

    float dt = SlideDeltaTime(s);
    s->progress = MoveTowards(s->progress, target, dt / s->duration);
    SlideApplyPosition(s);
}

