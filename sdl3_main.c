#include "sdl3_main.h"
#include "utils.h"
#include "vector.h"
#include "game.h"
#include <SDL3/SDL_audio.h>
#include <SDL3/SDL_render.h>
#include <stdlib.h>

global Fonts fonts = {0};

internal Font font_new(const char *path, i32 ptsize)
{
    return (Font) {
        .path = path,
        .ptsize = ptsize,
        .font = TTF_OpenFont(path, ptsize)
    };
}

internal Font *get_font(i32 ptsize)
{
    LIST_FOR_EACH(Font, fonts, font) {
        if (font->ptsize == ptsize) {
            return font;
        }
    }

    LIST_PUSH(fonts, font_new(FONT_FILE, ptsize));
    return &LIST_LAST(fonts);
}

global SDL_Window *window;
global SDL_Renderer *renderer;
global SDL_Texture *frame_texture;

internal i32 platform_val_err(i32 code)
{
    if (code <= 0) {
        fprintf(stderr, "SDL ERROR: %s\n", SDL_GetError());
        exit(1);
    }
    return code;
}

internal void *platform_ptr_err(void *code)
{
    if (!code) {
        fprintf(stderr, "SDL ERROR: %s\n", SDL_GetError());
        exit(1);
    }
    return code;
}

void platform_update_mouse_state(Mouse_State *mouse_state)
{
    f32 x, y;
    u32 mouse_button_state = SDL_GetMouseState(&x, &y);

    mouse_state->pos.x = x;
    mouse_state->pos.y = y;

    mouse_state->key_left.is_down   = mouse_button_state & SDL_BUTTON_LMASK;
    mouse_state->key_middel.is_down = mouse_button_state & SDL_BUTTON_MMASK;
    mouse_state->key_right.is_down  = mouse_button_state & SDL_BUTTON_RMASK;
}

internal SDL_Color platform_translate_color(Color color)
{
     return (SDL_Color) {
        .r = color.r,
        .g = color.g,
        .b = color.b,
        .a = color.a
    };
}

internal SDL_FPoint platform_translate_point(V2f point)
{
    return (SDL_FPoint) {
        .x = point.x,
        .y = point.y
    };
}

internal SDL_FRect platform_translate_rect(Rect rect)
{
     return (SDL_FRect) {
        .x = rect.x,
        .y = rect.y,
        .w = rect.w,
        .h = rect.h
    };
}

void platform_draw_point(Color color, V2f a)
{
    SDL_Color sdl_color = platform_translate_color(color);
    platform_val_err(SDL_SetRenderDrawColor(renderer, sdl_color.r, sdl_color.g, sdl_color.b, sdl_color.a));
    platform_val_err(SDL_RenderPoint(renderer, a.x, a.y));
}

void platform_draw_line(Color color, V2f a, V2f b)
{
    SDL_Color sdl_color = platform_translate_color(color);
    platform_val_err(SDL_SetRenderDrawColor(renderer, sdl_color.r, sdl_color.g, sdl_color.b, sdl_color.a));
    platform_val_err(SDL_RenderLine(renderer, a.x, a.y, b.x, b.y));
}

void platform_draw_circle(Color color, V2f center, i32 radius)
{
    // NOTE: Midpoint circle algorithm: https://www.youtube.com/watch?v=hpiILbMkF9w
    for (i32 x = 0, y = -radius, p = -radius; x < -y; x++) {
        if (p > 0) {
            y += 1;
            p += 2 * (x + y) + 1;
        } else {
            p += 2 * x + 1;
        }

        platform_draw_point(color, v2f(center.x + x, center.y + y));
        platform_draw_point(color, v2f(center.x - x, center.y + y));
        platform_draw_point(color, v2f(center.x + x, center.y - y));
        platform_draw_point(color, v2f(center.x - x, center.y - y));
        platform_draw_point(color, v2f(center.x + y, center.y + x));
        platform_draw_point(color, v2f(center.x - y, center.y + x));
        platform_draw_point(color, v2f(center.x + y, center.y - x));
        platform_draw_point(color, v2f(center.x - y, center.y - x));
    }
}

void platform_draw_circle_filled(Color color, V2f center, i32 radius)
{
    // NOTE: Midpoint circle algorithm: https://www.youtube.com/watch?v=hpiILbMkF9w
    for (i32 x = 0, y = -radius, p = -radius; x < -y; x++) {
        if (p > 0) {
            y += 1;
            p += 2 * (x + y) + 1;
        } else {
            p += 2 * x + 1;
        }

        platform_draw_line(color, v2f(center.x + x, center.y + y), v2f(center.x - x, center.y + y));
        platform_draw_line(color, v2f(center.x + x, center.y - y), v2f(center.x - x, center.y - y));
        platform_draw_line(color, v2f(center.x + y, center.y + x), v2f(center.x - y, center.y + x));
        platform_draw_line(color, v2f(center.x + y, center.y - x), v2f(center.x - y, center.y - x));
    }
}

void platform_draw_rect(Color color, Rect rect)
{
    SDL_Color sdl_color = platform_translate_color(color);
    platform_val_err(SDL_SetRenderDrawColor(renderer, sdl_color.r, sdl_color.g, sdl_color.b, sdl_color.a));
    SDL_FRect sdl_rect = platform_translate_rect(rect);
    platform_val_err(SDL_RenderFillRect(renderer, &sdl_rect));
    platform_val_err(SDL_RenderRect(renderer, &sdl_rect));
}

void platform_draw_rect_rounded(Color color, Rect rect, i32 radius)
{
    Rect i_rect = rect_new(rect.x + radius, rect.y + radius, rect.w - 2*radius, rect.h - 2*radius);
    Rect t_rect = rect_new(rect.x + radius, rect.y, rect.w - 2*radius, radius);
    Rect b_rect = rect_new(rect.x + radius, rect.y + rect.h - radius, rect.w - 2*radius, radius);
    Rect l_rect = rect_new(rect.x, rect.y + radius, radius, rect.h - 2*radius);
    Rect r_rect = rect_new(rect.x + rect.w - radius, rect.y + radius, radius, rect.h - 2*radius);

    platform_draw_rect(color, i_rect);
    platform_draw_rect(color, t_rect);
    platform_draw_rect(color, b_rect);
    platform_draw_rect(color, l_rect);
    platform_draw_rect(color, r_rect);

    platform_draw_circle_filled(color, v2f(i_rect.x, i_rect.y), radius);
    platform_draw_circle_filled(color, v2f(i_rect.x + i_rect.w - 1, i_rect.y), radius);
    platform_draw_circle_filled(color, v2f(i_rect.x, i_rect.y + i_rect.h - 1), radius);
    platform_draw_circle_filled(color, v2f(i_rect.x + i_rect.w - 1, i_rect.y + i_rect.h - 1), radius);
}

void platform_draw_triangle(Color fg, Color bg, V2f a, V2f b, V2f c)
{
    (void)fg;
    (void)bg;
    (void)a;
    (void)b;
    (void)c;
    // TODO: Implement platform_draw_triangle
}

void platform_update_texture(u32 *frame_buffer, u32 pitch)
{
    platform_val_err(SDL_UpdateTexture(frame_texture, NULL, frame_buffer, pitch));
}

void platform_render_texture(SDL_Texture *texture)
{
    platform_val_err(SDL_RenderTexture(renderer, texture, NULL, NULL));
}

void platform_render_frame_texture()
{
    platform_render_texture(frame_texture);
}

void platform_clear_backbuffer(Color color)
{
    platform_val_err(SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a));
    platform_val_err(SDL_RenderClear(renderer));
}

V2f platform_get_text_dims(i32 ptsize, const char *text)
{
    Font *font = get_font(ptsize);
    i32 w, h;
    platform_val_err(TTF_GetStringSize(font->font, text, strlen(text), &w, &h));
    V2f dims = v2f(w, h);
    return dims;
}

Rect platform_center_text_in_rect(Rect rect, i32 ptsize, const char *text)
{
    V2f text_dims = platform_get_text_dims(ptsize, text);

    return (Rect) {
        .x = rect.x + (rect.w - text_dims.x) / 2,
        .y = rect.y + (rect.h - text_dims.y) / 2,
        .w = text_dims.x,
        .h = text_dims.y
    };
}

void platform_draw_text(Color fg, Color bg, Rect rect, const char *text, i32 ptsize)
{
    SDL_Color sdl_fg = platform_translate_color(fg);
    SDL_Color sdl_bg = platform_translate_color(bg);

    Font *font = get_font(ptsize);

    SDL_Surface *surface = platform_ptr_err(TTF_RenderText_Shaded(font->font, text, strlen(text), sdl_fg, sdl_bg));
    SDL_Texture *texture = platform_ptr_err(SDL_CreateTextureFromSurface(renderer, surface));

    SDL_FRect sdl_rect = platform_translate_rect(rect);

    platform_val_err(SDL_RenderTexture(renderer, texture, NULL, &sdl_rect));

    SDL_DestroySurface(surface);
    SDL_DestroyTexture(texture);
}

b32 platform_point_in_rect(V2f point, Rect rect)
{
    SDL_FPoint sdl_point = platform_translate_point(point);
    SDL_FRect sdl_rect = platform_translate_rect(rect);
    return SDL_PointInRectFloat(&sdl_point, &sdl_rect);
}

internal void platform_process_key(Key *key, b32 repeat)
{
    key->was_down = repeat;
    key->is_down = true;
}

global SDL_Cursor *cursor_arrow = NULL;
global SDL_Cursor *cursor_hand = NULL;

void platform_set_cursor(Cursor_Kind cursor)
{
    switch (cursor) {
        default: {} break;

        case CURSOR_KIND_ARROW: {
            platform_val_err(SDL_SetCursor(cursor_arrow));
        } break;

        case CURSOR_KIND_HAND: {
            platform_val_err(SDL_SetCursor(cursor_hand));
        } break;
    }
}

global i32 audio_device;
global Audio_Streams audio_streams;

void platform_load_wav(Sound *sound)
{
    local_persist u64 stream_index = 0;
    SDL_AudioSpec spec;
    platform_val_err(SDL_LoadWAV(sound->file_path, &spec, &sound->data, &sound->count));


    SDL_AudioStream *stream = platform_ptr_err(SDL_CreateAudioStream(&spec, NULL));
    platform_val_err(SDL_BindAudioStream(audio_device, stream));

    LIST_PUSH(audio_streams, stream);
    sound->stream_index = stream_index++;
}

void platform_play_wav(Sound sound)
{
    SDL_AudioStream *stream = LIST_GET(audio_streams, sound.stream_index);
    i32 queued_output = SDL_GetAudioStreamQueued(stream);
    if (queued_output < 0) {
        fprintf(stderr, "SDL ERROR: %s\n", SDL_GetError());
    }

    if (queued_output < (i32)sound.count) {
        platform_val_err(SDL_PutAudioStreamData(stream, sound.data, sound.count));
    }
}

extern Game game;

i32 main(void)
{
    // platform_val_err(SDL_Init());
    platform_val_err(TTF_Init());

    platform_val_err(SDL_CreateWindowAndRenderer("Raycas", WINDOW_WIDTH, WINDOW_HEIGHT, 0, &window, &renderer));

    platform_val_err(SDL_Init(SDL_INIT_AUDIO));

    audio_device = platform_val_err(SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, NULL));
    const char *audio_device_name = platform_ptr_err((void *)SDL_GetAudioDeviceName(audio_device));
    printf("INFO: audio device: %s, %s\n", audio_device_name, SDL_IsAudioDevicePhysical(audio_device) ? "physical" : "not physical");

    SDL_Event event = {0};
    const bool *keystate = NULL;

    game_init();
    overlay_init();
    player_init();

    frame_texture = platform_ptr_err(SDL_CreateTexture(
            renderer,
            SDL_PIXELFORMAT_ARGB8888,
            SDL_TEXTUREACCESS_STREAMING,
            game.window_width,
            game.window_height
    ));

    Frame_Time frame_time = {0};

    cursor_arrow = platform_ptr_err(SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_DEFAULT));
    cursor_hand = platform_ptr_err(SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_POINTER));

    while (!game.quit) {
        frame_time.start = time_in_seconds();

        // reset keyboard keys
        for (u32 i = 0; i < ARRAY_COUNT(game.keyboard_state.v); i++) {
            Key *key = &game.keyboard_state.v[i];

            key->was_down = key->is_down;
            key->is_down = false;
            key->active = false;
        }

        // handle events
        while (SDL_PollEvent(&event)) {
            switch (event.type) {
                default: {} break;

                case SDL_EVENT_QUIT: {
                    game.quit = true;
                } break;

                case SDL_EVENT_KEY_DOWN: {
                    SDL_KeyboardEvent key = event.key;

                    switch (key.key) {
                        default: {} break;
                        case SDLK_O: {
                            platform_process_key(&game.keyboard_state.key_o, key.repeat);
                        } break;
                        case SDLK_M: {
                            platform_process_key(&game.keyboard_state.key_m, key.repeat);
                        } break;
                        case SDLK_ESCAPE: {
                            platform_process_key(&game.keyboard_state.key_escape, key.repeat);
                        } break;
                        case SDLK_C: {
                            platform_process_key(&game.keyboard_state.key_c, key.repeat);
                        } break;
                        case SDLK_N: {
                            platform_process_key(&game.keyboard_state.key_n, key.repeat);
                        } break;
                    }
                } break;
            }
        }

        keystate = SDL_GetKeyboardState(NULL);

        // set movement keys
        if (keystate[SDL_SCANCODE_W]) {
            game.keyboard_state.key_w.active = true;
        }
        if (keystate[SDL_SCANCODE_A]) {
            game.keyboard_state.key_a.active = true;
        }
        if (keystate[SDL_SCANCODE_S]) {
            game.keyboard_state.key_s.active = true;
        }
        if (keystate[SDL_SCANCODE_D]) {
            game.keyboard_state.key_d.active = true;
        }

        platform_update_mouse_state(&game.mouse_state);

        // update
        game_update(frame_time.dt);

        // render
        game_render(frame_time.dt);

        platform_val_err(SDL_RenderPresent(renderer));

        // compute delta time
        frame_time.end = time_in_seconds();
        frame_time.dt = frame_time.end - frame_time.start;
    }

    TTF_Quit();
    SDL_Quit();

    return 0;
}

