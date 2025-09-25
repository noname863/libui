#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <SDL3/SDL_error.h>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_video.h>
#include <SDL3/SDL_render.h>
#include <SDL3/SDL_surface.h>
#include <SDL3/SDL_main.h>
#define STB_RECT_PACK_IMPLEMENTATION
#include <stb/stb_rect_pack.h>
/* #include "arena.h" */

/* allocation functions for stb */
/* void* STBTT_malloc(size_t size, void* userData)
{
    assert(userData && "MemArena wan't passed to stb");

    return allocate_on_arena((MemArena*)userData, size);
}

void STBTT_free(void* ptr, void* userData)
{
    (void)ptr; (void)userData;
} */

#define STB_TRUETYPE_IMPLEMENTATION
#include <stb/stb_truetype.h>
/* #include <SDL3_ttf/SDL_ttf.h> */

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
    /* Specifically created mouse_button enum to
    easily convert from one to another */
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

unsigned char* read_file(const char* filename)
{
    FILE* file = fopen(filename, "rb");
    if (!file)
    {
        puts("Failed to open file");
        return NULL;
    }

    fseek(file, 0, SEEK_END);
    long file_length = ftell(file);
    fseek(file, 0, SEEK_SET);

    unsigned char* file_data = malloc(file_length);
    while (file_length)
    {
        file_length -= fread(file_data, 1, file_length, file);
    }
   
    fclose(file);

    return file_data;
}

void sdl_render_one_line(SDL_Renderer* renderer, SDL_Texture* font_texture,
    stbtt_fontinfo* font_info, float font_scale, char* text, stbtt_packedchar* packed_chars)
{
    int len = strlen(text);
    int i = 0;
    float cursor_x = 0;
    float cursor_y = 40;

    // 4 vertecies and 6 indicies per letter
    void* vert_buffer = malloc(len * (sizeof(SDL_Vertex) * 4 + sizeof(int) * 6));
    SDL_Vertex* vertecies = vert_buffer;
    int* indices = (int*)(((char*)vert_buffer) + (len * sizeof(SDL_Vertex) * 4));

    for (; i < len; ++i)
    {
        int char_idx = text[i] - 32;

        stbtt_aligned_quad res;
        stbtt_GetPackedQuad(packed_chars, 512, 512, char_idx, &cursor_x, &cursor_y, &res, 0);
        
        if (i > 0)
        {
            cursor_x += font_scale * (float)(stbtt_GetCodepointKernAdvance(font_info, text[i], text[i - 1]));
        }

        SDL_FRect dest_rect;
        dest_rect.x = res.x0;
        dest_rect.y = res.y0;
        dest_rect.w = res.x1 - res.x0;
        dest_rect.h = res.y1 - res.y0;

        SDL_FRect texture_rect;
        texture_rect.x = res.s0 * 512;
        texture_rect.y = res.t0 * 512;
        texture_rect.w = (res.s1 - res.s0) * 512;
        texture_rect.h = (res.t1 - res.t0) * 512;

        SDL_Vertex* vertex = vertecies + i * 4;
        vertex[0].position.x = res.x0;
        vertex[0].position.y = res.y0;
        vertex[0].tex_coord.x = res.s0;
        vertex[0].tex_coord.y = res.t0;

        vertex[1].position.x = res.x0;
        vertex[1].position.y = res.y1;
        vertex[1].tex_coord.x = res.s0;
        vertex[1].tex_coord.y = res.t1;

        vertex[2].position.x = res.x1;
        vertex[2].position.y = res.y0;
        vertex[2].tex_coord.x = res.s1;
        vertex[2].tex_coord.y = res.t0;

        vertex[3].position.x = res.x1;
        vertex[3].position.y = res.y1;
        vertex[3].tex_coord.x = res.s1;
        vertex[3].tex_coord.y = res.t1;

        SDL_FColor white;
        white.r = 1.0f;
        white.g = 1.0f;
        white.b = 1.0f;
        white.a = 1.0f;
        vertex[0].color = vertex[1].color = vertex[2].color = vertex[3].color = white;

        int* index = indices + i * 6;
        index[0] = i * 4;
        index[1] = i * 4 + 1;
        index[2] = i * 4 + 2;
        index[3] = i * 4 + 1;
        index[4] = i * 4 + 3;
        index[5] = i * 4 + 2;

        /*
        Ideally, we would gather mesh with ferticies and uvs to render everything
        But for now, using sdl
        */

        /* SDL_RenderTexture(renderer, font_texture, &texture_rect, &dest_rect); */
    }
    if (!SDL_RenderGeometry(renderer, font_texture, vertecies, len * 4, indices, len * 6))
    {
        puts("Failed to draw text");
    }

    free(vert_buffer);
}

int main(int argc, char** argv)
{
    (void)argc; (void)argv;

    SDLContext sdl_context;
    if (init_sdl(&sdl_context) == -1)
    {
        return -1;
    }

    /* MemArena arena;
    if (!init_default_arena(&arena))
    {
        puts("Failed to allocate memory arena");
        return -1;
    } */

    stbtt_pack_context pack_ctx;
    /* for now, simplest possible atlas*/

    unsigned char pixels[512*512];
    stbtt_PackBegin(&pack_ctx, pixels, 512, 512, 0, 1, NULL);
    /*
    for now, using my personal global path to open font. Later we will
    request font from user, or provide default embedded in the library
    */

    unsigned char* fontdata = read_file("/home/pavel/Projects/libui/font/DejaVuSans.ttf");
    if (!fontdata)
    {
        puts("Failed to read font");
        return -1;
    }

    stbtt_packedchar packed_chars[96];

    stbtt_fontinfo font_info;
    stbtt_InitFont(&font_info, fontdata, stbtt_GetFontOffsetForIndex(fontdata, 0));

    float font_size = 40.0f;
    if (!stbtt_PackFontRange(&pack_ctx, fontdata, 0, font_size, 32, 96, packed_chars))
    {
        /* failed to pack font */
        puts("Failed to pack font");
        return -1;
    }
    float font_scale = stbtt_ScaleForPixelHeight(&font_info, font_size);

    stbtt_PackEnd(&pack_ctx);

    unsigned int font_surface_pixels[512*512];

    int i = 0;
    for (;i < (int)sizeof(pixels); ++i)
    {
        unsigned int pixel = pixels[i];
        font_surface_pixels[i] = (pixel << 24) | (pixel << 16) | (pixel << 8) | 255u;
    }
    
    SDL_Surface* font_surface = SDL_CreateSurfaceFrom(512, 512,
        SDL_PIXELFORMAT_RGBA8888, font_surface_pixels, 512 * sizeof(font_surface_pixels[0]));

    if (!font_surface)
    {
        puts("Failed to create surface from font pixels");
        puts(SDL_GetError());
        return -1;
    }

    SDL_Texture* font_texture = SDL_CreateTextureFromSurface(sdl_context.renderer, font_surface);
    if (!font_texture)
    {
        puts("Failed to create texture from font surface");
        puts(SDL_GetError());
        return -1;
    }

    /*
    TTF_OpenFont(, float ptsize)

    const static UI_color default_color = {255, 0, 0, 255};
    const static UI_color hover_color = {255, 0, 0, 255};
    const static UI_color click_color = {255, 0, 0, 255};

    UI_color button_color = default_color;
    */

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

        /* SDL_Render */
        sdl_render_one_line(sdl_context.renderer, font_texture, &font_info, font_scale, "Hello, world!", packed_chars);

        SDL_RenderPresent(sdl_context.renderer);
    }

    free(fontdata);

    SDL_DestroySurface(font_surface);

    /* TTF_Quit(); */
    deinit_sdl(&sdl_context);

    return 0;
}

