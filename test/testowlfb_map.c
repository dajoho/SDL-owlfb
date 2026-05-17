#include "SDL.h"

typedef enum
{
    MAP_KIND_NONE = 0,
    MAP_KIND_BUTTON,
    MAP_KIND_AXIS_POS,
    MAP_KIND_AXIS_NEG
} MappingKind;

typedef struct
{
    const char *name;
    MappingKind kind;
    int index;
} ControlMapping;

static SDL_Joystick *g_joystick = NULL;

static ControlMapping g_mappings[] = {
    { "A", MAP_KIND_NONE, -1 },
    { "B", MAP_KIND_NONE, -1 },
    { "X", MAP_KIND_NONE, -1 },
    { "Y", MAP_KIND_NONE, -1 },
    { "L1", MAP_KIND_NONE, -1 },
    { "R1", MAP_KIND_NONE, -1 },
    { "L2", MAP_KIND_NONE, -1 },
    { "R2", MAP_KIND_NONE, -1 },
    { "START", MAP_KIND_NONE, -1 },
    { "SELECT", MAP_KIND_NONE, -1 },
    { "HOME", MAP_KIND_NONE, -1 },
    { "DPAD_UP", MAP_KIND_NONE, -1 },
    { "DPAD_DOWN", MAP_KIND_NONE, -1 },
    { "DPAD_LEFT", MAP_KIND_NONE, -1 },
    { "DPAD_RIGHT", MAP_KIND_NONE, -1 },
    { "LEFT_STICK_UP", MAP_KIND_NONE, -1 },
    { "LEFT_STICK_DOWN", MAP_KIND_NONE, -1 },
    { "LEFT_STICK_LEFT", MAP_KIND_NONE, -1 },
    { "LEFT_STICK_RIGHT", MAP_KIND_NONE, -1 },
    { "RIGHT_STICK_UP", MAP_KIND_NONE, -1 },
    { "RIGHT_STICK_DOWN", MAP_KIND_NONE, -1 },
    { "RIGHT_STICK_LEFT", MAP_KIND_NONE, -1 },
    { "RIGHT_STICK_RIGHT", MAP_KIND_NONE, -1 },
    { "LEFT_STICK_CLICK", MAP_KIND_NONE, -1 },
    { "RIGHT_STICK_CLICK", MAP_KIND_NONE, -1 }
};

static const char *kind_name(MappingKind kind)
{
    switch (kind) {
    case MAP_KIND_BUTTON:
        return "button";
    case MAP_KIND_AXIS_POS:
        return "axis+";
    case MAP_KIND_AXIS_NEG:
        return "axis-";
    default:
        return "unset";
    }
}

static void print_mappings(void)
{
    size_t i;

    SDL_Log("---- current mapping ----");
    for (i = 0; i < SDL_arraysize(g_mappings); ++i) {
        if (g_mappings[i].kind != MAP_KIND_NONE) {
            SDL_Log("%s = %s %d", g_mappings[i].name, kind_name(g_mappings[i].kind), g_mappings[i].index);
        }
    }
}

static int open_first_joystick(void)
{
    int count = SDL_NumJoysticks();

    if (count < 1) {
        SDL_Log("No joysticks found");
        return -1;
    }

    SDL_Log("joysticks: %d", count);
    SDL_Log("using joy 0: %s", SDL_JoystickNameForIndex(0));
    g_joystick = SDL_JoystickOpen(0);
    if (!g_joystick) {
        SDL_Log("SDL_JoystickOpen failed: %s", SDL_GetError());
        return -1;
    }
    return 0;
}

static int wait_for_mapping(ControlMapping *mapping)
{
    SDL_Event event;

    SDL_Log("Press %s now", mapping->name);
    for (;;) {
        if (!SDL_WaitEvent(&event)) {
            SDL_Log("SDL_WaitEvent failed: %s", SDL_GetError());
            return -1;
        }

        switch (event.type) {
        case SDL_JOYBUTTONDOWN:
            mapping->kind = MAP_KIND_BUTTON;
            mapping->index = event.jbutton.button;
            SDL_Log("%s -> button %d", mapping->name, mapping->index);
            return 0;
        case SDL_JOYAXISMOTION:
            if (event.jaxis.value > 16000) {
                mapping->kind = MAP_KIND_AXIS_POS;
                mapping->index = event.jaxis.axis;
                SDL_Log("%s -> axis %d positive", mapping->name, mapping->index);
                return 0;
            }
            if (event.jaxis.value < -16000) {
                mapping->kind = MAP_KIND_AXIS_NEG;
                mapping->index = event.jaxis.axis;
                SDL_Log("%s -> axis %d negative", mapping->name, mapping->index);
                return 0;
            }
            break;
        case SDL_QUIT:
            return -1;
        default:
            break;
        }
    }
}

int main(int argc, char **argv)
{
    size_t i;

    (void)argc;
    (void)argv;

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_JOYSTICK | SDL_INIT_GAMECONTROLLER) < 0) {
        SDL_Log("SDL_Init failed: %s", SDL_GetError());
        return 1;
    }

    SDL_Log("video driver: %s", SDL_GetCurrentVideoDriver());

    if (open_first_joystick() < 0) {
        SDL_Quit();
        return 1;
    }

    for (i = 0; i < SDL_arraysize(g_mappings); ++i) {
        if (wait_for_mapping(&g_mappings[i]) < 0) {
            break;
        }
    }

    print_mappings();

    if (g_joystick) {
        SDL_JoystickClose(g_joystick);
    }
    SDL_Quit();
    return 0;
}
