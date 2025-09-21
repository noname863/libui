#include <stdio.h>
#include <SDL3/SDL_error.h>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_keycode.h>
#include <SDL3/SDL_video.h>
#include <SDL3/SDL_render.h>
#include <SDL3/SDL_main.h>
#include <SDL3_ttf/SDL_ttf.h>

#define UNUSED(val) (void)val

typedef struct
{
    int x;
    int y;

} UI_Pos;

typedef struct
{
    uint8_t r;
    uint8_t g;
    uint8_t b;
    uint8_t a;
} UI_color;


typedef struct
{
    UI_Pos pos;

    UI_color color;
} UI_Rect;

typedef struct
{
    size_t size;
    char* text;

    UI_Pos pos;

    UI_color color;
} UI_Text;

typedef enum
{
    ButtonLeft = 1 << 0,
    ButtonMiddle = 1 << 1,
    ButtonRight = 1 << 2,
    Button4 = 1 << 3,
    Button5 = 1 << 4
} mouse_button;

mouse_button sdl_to_ui_button(Uint8 sdl_mouse_button)
{
    // Specifically created mouse_button enum to
    // easily convert from one to another
    return 1 << (sdl_mouse_button - 1);
}

typedef struct
{
    UI_Pos pos;

    mouse_button currently_pressed;
    mouse_button just_pressed;
    mouse_button just_released;
} UI_MouseState;

void reset_mouse_state(UI_MouseState* state)
{
    state->just_pressed = 0;
    state->just_released = 0;
}

typedef struct
{
    UI_MouseState* mouseState;
    UI_Pos draw_cursor;
} UI_Ctx;

typedef struct
{
    SDL_Window* window;
    SDL_Renderer* renderer;
} SDLContext;

int init_sdl(SDLContext* ctx)
{
    SDL_Init(SDL_INIT_VIDEO);

    ctx->window = SDL_CreateWindow("SDL window", 800, 600, SDL_WINDOW_OPENGL);

    if (!ctx->window)
    {
        printf("Error creating window: %s\n", SDL_GetError());
        return -1;
    }

    ctx->renderer = SDL_CreateRenderer(ctx->window, NULL);

    if (!ctx->renderer)
    {
        printf("Error creating renderer %s\n", SDL_GetError());
        return -1;
    }

    return 0;
}

void deinit_sdl(const SDLContext* ctx)
{
    SDL_DestroyRenderer(ctx->renderer);
    SDL_DestroyWindow(ctx->window);

    SDL_Quit();
}

/* returns true if need to exit*/
bool poll_events(UI_MouseState* mouse_state)
{
    reset_mouse_state(mouse_state);
    
    SDL_Event event;
    bool should_exit = false;
    while (SDL_PollEvent(&event))
    {
        switch (event.type)
        {
        case SDL_EVENT_QUIT:
            should_exit = true;
        break;
        case SDL_EVENT_KEY_UP:
            if (event.key.key == SDLK_ESCAPE)
            {
                should_exit = true;
            }
        break;
        case SDL_EVENT_MOUSE_MOTION:
            mouse_state->pos.x = event.motion.x;
            mouse_state->pos.y = event.motion.y;
        break;
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
            mouse_state->just_pressed |= sdl_to_ui_button(event.button.button);
            mouse_state->currently_pressed |= sdl_to_ui_button(event.button.button);
        break;
        case SDL_EVENT_MOUSE_BUTTON_UP:
        {
            mouse_button button = sdl_to_ui_button(event.button.button);
            mouse_state->just_released |= button;
            mouse_state->currently_pressed &= (~button);
        }
        break;
        }
    }

    return should_exit;
}

int main(int argc, char** argv)
{
    UNUSED(argc); UNUSED(argv);

    SDLContext sdl_context;
    if (init_sdl(&sdl_context) == -1)
    {
        return -1;
    }

    TTF_Init();
    // TTF_OpenFont(, float ptsize)

    // const static UI_color default_color = {255, 0, 0, 255};
    // const static UI_color hover_color = {255, 0, 0, 255};
    // const static UI_color click_color = {255, 0, 0, 255};

    // UI_color button_color = default_color;

    UI_MouseState mouse_state;
    
    while (true)
    {
        /* events */
        if (poll_events(&mouse_state))
        {
            break;
        }

        /* draw */
        SDL_SetRenderDrawColor(sdl_context.renderer, 0, 0, 0, 255);
        SDL_RenderClear(sdl_context.renderer);

        SDL_FRect rect = { 200, 100, 400, 400 };
        SDL_SetRenderDrawColor(sdl_context.renderer, 255, 0, 0, 255);
        SDL_RenderFillRect(sdl_context.renderer, &rect);

        SDL_RenderPresent(sdl_context.renderer);
    }

    TTF_Quit();
    deinit_sdl(&sdl_context);

    return 0;
}

