#include <raylib.h>

#include "slide.cc"
#include "controls.cc"

int main(void)
{
    SetConfigFlags(FLAG_WINDOW_TRANSPARENT | FLAG_WINDOW_UNDECORATED | FLAG_VSYNC_HINT);
    InitWindow(1920, 1080 / 2, "WUp");
    SetTargetFPS(60);

    WindowSlide slide    = SlideCreate(-20.0f, -560.0f, 0.35f);

    Controls    controls = ControlsLoad();

    while (!WindowShouldClose())
    {
        SlideUpdate(&slide);
        ControlsUpdate(&controls);

        BeginDrawing();
            ClearBackground(BLANK);
            ControlsDraw(&controls);
        EndDrawing();
    }

    ControlsUnload(&controls);
    CloseWindow();
    return 0;
}
