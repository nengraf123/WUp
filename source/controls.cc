#pragma once

#include <raylib.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>   // НОВОЕ

// =====================================================================
//  Внешний вид: круги и ползунки используют одни и те же значения
// =====================================================================

#define CTRL_RADIUS     30.0f   // радиус круга = половина высоты ползунка
#define CTRL_ICON_SIZE  36.0f
#define CTRL_GAP        20.0f   // отступ от круга до ползунка
#define CTRL_SLIDER_W   320.0f

// НОВОЕ: размеры часов
#define CLOCK_TIME_SIZE 48      // время
#define CLOCK_DATE_SIZE 22      // дата
#define CLOCK_SPACING   2.0f    // расстояние между символами, чтобы цифры не слипались

static const Color CTRL_BG   = { 230, 230, 235, 255 };  // круги и фон ползунков
static const Color CTRL_FILL = { 150, 150, 160, 255 };  // заполненная часть

struct Slider {
    Rectangle bar;
    float     value;        // 0..1
    int       lastPercent;  // чтобы не дёргать систему без изменений
    bool      dragging;
    void    (*apply)(int percent);
};

struct Controls {
    Texture2D wifi;
    Texture2D bluetooth;
    Vector2   wifiPos;
    Vector2   bluetoothPos;
    Slider    volume;
    Slider    brightness;
    Font      timeFont;     // НОВОЕ
    Font      dateFont;     // НОВОЕ
};

// =====================================================================
//  Система: громкость (PipeWire / wpctl) и яркость (brightnessctl)
// =====================================================================

static float ReadVolume(void)
{
    float v = 0.5f;
    FILE *f = popen("wpctl get-volume @DEFAULT_AUDIO_SINK@ 2>/dev/null", "r");
    if (f) {
        if (fscanf(f, "Volume: %f", &v) != 1) v = 0.5f;
        pclose(f);
    }
    return fminf(fmaxf(v, 0.0f), 1.0f);
}

static float ReadBrightness(void)
{
    int pct = 50;
    FILE *f = popen("brightnessctl -m 2>/dev/null", "r");
    if (f) {
        // формат: device,class,current,PERCENT%,max
        if (fscanf(f, "%*[^,],%*[^,],%*[^,],%d%%", &pct) != 1) pct = 50;
        pclose(f);
    }
    return pct / 100.0f;
}

static void ApplyVolume(int pct)
{
    char cmd[96];
    snprintf(cmd, sizeof cmd, "wpctl set-volume @DEFAULT_AUDIO_SINK@ %d%%", pct);
    system(cmd);
}

static void ApplyBrightness(int pct)
{
    if (pct < 1) pct = 1;   // 0% на многих ноутбуках полностью гасит экран
    char cmd[64];
    snprintf(cmd, sizeof cmd, "brightnessctl -q set %d%%", pct);
    system(cmd);
}

// =====================================================================
//  Иконки в кругах
// =====================================================================

// Иконки обычно большие, без мипмапов при уменьшении они рябят
static Texture2D LoadIcon(const char *path)
{
    Texture2D t = LoadTexture(path);
    GenTextureMipmaps(&t);
    SetTextureFilter(t, TEXTURE_FILTER_TRILINEAR);
    return t;
}

static void DrawIconCircle(Texture2D tex, Vector2 c)
{
    DrawCircleV(c, CTRL_RADIUS, CTRL_BG);

    Rectangle src = { 0, 0, (float)tex.width, (float)tex.height };
    Rectangle dst = { c.x - CTRL_ICON_SIZE / 2, c.y - CTRL_ICON_SIZE / 2,
                      CTRL_ICON_SIZE, CTRL_ICON_SIZE };
    DrawTexturePro(tex, src, dst, { 0, 0 }, 0.0f, WHITE);
}

// =====================================================================
//  НОВОЕ: часы
// =====================================================================

// Берём первый найденный из классических шрифтов Arch
static Font LoadClockFont(int size)
{
    const char *paths[] = {
        "/usr/share/fonts/TTF/DejaVuSans.ttf",                    // ttf-dejavu
        "/usr/share/fonts/liberation/LiberationSans-Regular.ttf", // ttf-liberation
        "/usr/share/fonts/noto/NotoSans-Regular.ttf",             // noto-fonts
    };

    for (const char *path : paths) {
        if (FileExists(path)) {
            // Грузим ровно в том размере, в котором рисуем: так цифры чёткие
            Font f = LoadFontEx(path, size, NULL, 0);
            SetTextureFilter(f.texture, TEXTURE_FILTER_BILINEAR);
            return f;
        }
    }
    return GetFontDefault();
}

// Слева снизу под ползунками: крупное время, рядом дата помельче
static void DrawClock(const Controls *c)
{
    char timeText[8], dateText[16];
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    strftime(timeText, sizeof timeText, "%H:%M",    t);
    strftime(dateText, sizeof dateText, "%d.%m.%Y", t);

    Vector2 timeSize = MeasureTextEx(c->timeFont, timeText, CLOCK_TIME_SIZE, CLOCK_SPACING);
    Vector2 dateSize = MeasureTextEx(c->dateFont, dateText, CLOCK_DATE_SIZE, CLOCK_SPACING);

    // Левый край = левый край кругов
    Vector2 timePos = { c->bluetoothPos.x - CTRL_RADIUS,
                        c->bluetoothPos.y + CTRL_RADIUS + 24.0f };
    // Дата стоит на одной нижней линии со временем
    Vector2 datePos = { timePos.x + timeSize.x + 14.0f,
                        timePos.y + timeSize.y - dateSize.y - 6.0f };

    DrawTextEx(c->timeFont, timeText, timePos, CLOCK_TIME_SIZE, CLOCK_SPACING, CTRL_BG);
    DrawTextEx(c->dateFont, dateText, datePos, CLOCK_DATE_SIZE, CLOCK_SPACING, CTRL_FILL);
}

// =====================================================================
//  Ползунки
// =====================================================================

// Ползунок справа от круга с центром iconPos
static Slider SliderCreate(Vector2 iconPos, float value, void (*apply)(int))
{
    Rectangle bar = { iconPos.x + CTRL_RADIUS + CTRL_GAP, iconPos.y - CTRL_RADIUS,
                      CTRL_SLIDER_W, CTRL_RADIUS * 2 };
    return { bar, value, (int)lroundf(value * 100.0f), false, apply };
}

static void SliderUpdate(Slider *s)
{
    Vector2 m = GetMousePosition();

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(m, s->bar))
        s->dragging = true;
    if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT))
        s->dragging = false;
    if (!s->dragging)
        return;

    // Край заливки ходит между центрами левого и правого скругления
    float h = s->bar.height;
    s->value = fminf(fmaxf((m.x - s->bar.x - h / 2) / (s->bar.width - h), 0.0f), 1.0f);

    int pct = (int)lroundf(s->value * 100.0f);
    if (pct != s->lastPercent) {
        s->apply(pct);
        s->lastPercent = pct;
    }
}

static void SliderDraw(const Slider *s)
{
    DrawRectangleRounded(s->bar, 1.0f, 24, CTRL_BG);

    // Заливка всегда не меньше круга, поэтому скругление на 0% не ломается
    Rectangle fill = s->bar;
    fill.width = s->bar.height + (s->bar.width - s->bar.height) * s->value;
    DrawRectangleRounded(fill, 1.0f, 24, CTRL_FILL);
}

// =====================================================================
//  Публичные функции
// =====================================================================

// Вызывать после InitWindow
static Controls ControlsLoad(void)
{
    Controls c;
    c.wifi         = LoadIcon("img/free-icon-signal-8211607.png");
    c.bluetooth    = LoadIcon("img/free-icon-bluethooth-16221957.png");
    c.wifiPos      = { 100, 100 };
    c.bluetoothPos = { 100, 200 };
    c.volume       = SliderCreate(c.wifiPos,      ReadVolume(),     ApplyVolume);
    c.brightness   = SliderCreate(c.bluetoothPos, ReadBrightness(), ApplyBrightness);
    c.timeFont     = LoadClockFont(CLOCK_TIME_SIZE);   // НОВОЕ
    c.dateFont     = LoadClockFont(CLOCK_DATE_SIZE);   // НОВОЕ
    return c;
}

static void ControlsUpdate(Controls *c)
{
    SliderUpdate(&c->volume);
    SliderUpdate(&c->brightness);
}

static void ControlsDraw(const Controls *c)
{
    DrawIconCircle(c->wifi,      c->wifiPos);
    DrawIconCircle(c->bluetooth, c->bluetoothPos);
    SliderDraw(&c->volume);
    SliderDraw(&c->brightness);
    DrawClock(c);                                      // НОВОЕ
}

static void ControlsUnload(Controls *c)
{
    UnloadTexture(c->wifi);
    UnloadTexture(c->bluetooth);
    UnloadFont(c->timeFont);                           // НОВОЕ
    UnloadFont(c->dateFont);                           // НОВОЕ
}
