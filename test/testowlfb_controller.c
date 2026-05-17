#include "SDL.h"

#define TESTOWLFB_CONTROLLER_VERSION "x51-controller-v2"

static SDL_GameController *g_controller = NULL;

static void draw_idle(SDL_Renderer *renderer)
{
    SDL_SetRenderDrawColor(renderer, 24, 24, 24, 255);
    SDL_RenderClear(renderer);
    SDL_RenderPresent(renderer);
}

static void open_first_controller(void)
{
    int i;
    int count = SDL_NumJoysticks();

    SDL_Log("joysticks: %d", count);
    for (i = 0; i < count; ++i) {
        SDL_Log("joy %d: %s controller=%d", i, SDL_JoystickNameForIndex(i), SDL_IsGameController(i));
        if (!g_controller && SDL_IsGameController(i)) {
            g_controller = SDL_GameControllerOpen(i);
            if (g_controller) {
                SDL_Log("opened controller %d: %s", i, SDL_GameControllerName(g_controller));
            } else {
                SDL_Log("SDL_GameControllerOpen(%d) failed: %s", i, SDL_GetError());
            }
        }
    }
}

static void log_axis(const SDL_ControllerAxisEvent *axis)
{
    SDL_Log("axis which=%d axis=%d value=%d", axis->which, axis->axis, axis->value);
}

static void log_button(const SDL_ControllerButtonEvent *button)
{
    SDL_Log("button %s which=%d button=%d",
            button->state == SDL_PRESSED ? "down" : "up",
            button->which,
            button->button);
}

int main(int argc, char **argv)
{
    SDL_Window *window = NULL;
    SDL_Renderer *renderer = NULL;
    SDL_Event event;
    int running = 1;

    (void)argc;
    (void)argv;

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_JOYSTICK | SDL_INIT_GAMECONTROLLER) < 0) {
        SDL_Log("SDL_Init failed: %s", SDL_GetError());
        return 1;
    }

    SDL_Log("test build: %s", TESTOWLFB_CONTROLLER_VERSION);
    SDL_Log("video driver: %s", SDL_GetCurrentVideoDriver());

    window = SDL_CreateWindow("owlfb controller test",
                              SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED,
                              320, 240, 0);
    if (!window) {
        SDL_Log("SDL_CreateWindow failed: %s", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
    if (!renderer) {
        SDL_Log("SDL_CreateRenderer failed: %s", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    draw_idle(renderer);
    open_first_controller();

    while (running) {
        if (!SDL_WaitEvent(&event)) {
            SDL_Log("SDL_WaitEvent failed: %s", SDL_GetError());
            break;
        }

        switch (event.type) {
        case SDL_QUIT:
            running = 0;
            break;
        case SDL_CONTROLLERDEVICEADDED:
            SDL_Log("controller added which=%d", event.cdevice.which);
            if (!g_controller && SDL_IsGameController(event.cdevice.which)) {
                g_controller = SDL_GameControllerOpen(event.cdevice.which);
                if (g_controller) {
                    SDL_Log("opened controller %d: %s", event.cdevice.which, SDL_GameControllerName(g_controller));
                }
            }
            break;
        case SDL_CONTROLLERDEVICEREMOVED:
            SDL_Log("controller removed which=%d", event.cdevice.which);
            break;
        case SDL_CONTROLLERAXISMOTION:
            log_axis(&event.caxis);
            break;
        case SDL_CONTROLLERBUTTONDOWN:
        case SDL_CONTROLLERBUTTONUP:
            log_button(&event.cbutton);
            break;
        default:
            break;
        }
    }

    if (g_controller) {
        SDL_GameControllerClose(g_controller);
    }
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
