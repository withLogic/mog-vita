#include <arm_neon.h>
#include "string.h"
#include "math.h"
#include "MOGtypes.h"
#include "SDL2/SDL.h"

#include "drawing.h"
#include "bitmaps.h"
#include "sprites.h"
#include "tiles.h"

#include "mog.h"

#define MAX_VIEWS	4

int logic_dx[MAX_VIEWS] = {640, 0, 0, 0};
int logic_dy[MAX_VIEWS] = {400, 0, 0, 0};
int logic_x[MAX_VIEWS] = {0, 0, 0, 0};
int logic_y[MAX_VIEWS] = {0, 0, 0, 0};

int physic_dx[MAX_VIEWS] = {640, 0, 0, 0};
int physic_dy[MAX_VIEWS] = {400, 0, 0, 0};
int physic_x[MAX_VIEWS] = {0, 0, 0, 0};
int physic_y[MAX_VIEWS] = {0, 0, 0, 0};

extern int SCREEN_X;
extern int SCREEN_Y;
extern SDL_Renderer *renderer;
extern SDL_Texture *screen_texture;
extern Uint32 palette_32[256];

BYTE *buffer_screen = NULL;

extern int pers_x, pers_y;
extern int n_fired_arrows;

// Allocate these once at startup, not inside Render()
//static BYTE   *buffer_screen = NULL;
static Uint32 *rgb_buffer    = NULL;

void InitRenderBuffers() {
    buffer_screen = new BYTE[SCREEN_X * SCREEN_Y];
    memset(buffer_screen, 0, SCREEN_X * SCREEN_Y);
    rgb_buffer = new Uint32[SCREEN_X * SCREEN_Y];
    memset(rgb_buffer, 0, SCREEN_X * SCREEN_Y);
}

void Render() {
    if (buffer_screen == NULL || rgb_buffer == NULL) return;
    if (screen_texture == NULL) return;

    GameCycle(buffer_screen, SCREEN_X, SCREEN_Y);

    for (int i = 0; i < MAX_VIEWS; i++) {
        if (logic_dx[i] == 0) continue;
        for (int y = 0; y < physic_dy[i]; y++) {
            BYTE   *src = buffer_screen + logic_x[i] + (logic_y[i] + y) * SCREEN_X;
            Uint32 *dst = rgb_buffer    + physic_x[i] + (physic_y[i] + y) * SCREEN_X;
            for (int x = 0; x < physic_dx[i]; x++) {
                dst[x] = palette_32[src[x]];
            }
        }
    }

    void *pixels_raw;
    int pitch;
    if (SDL_LockTexture(screen_texture, NULL, &pixels_raw, &pitch) == 0) {
        Uint32 *pixels = (Uint32*)pixels_raw;
        int row_stride = pitch / sizeof(Uint32);
        if (row_stride == SCREEN_X) {
            memcpy(pixels, rgb_buffer, SCREEN_X * SCREEN_Y * sizeof(Uint32));
        } else {
            for (int y = 0; y < SCREEN_Y; y++) {
                memcpy(pixels + y * row_stride,
                       rgb_buffer + y * SCREEN_X,
                       SCREEN_X * sizeof(Uint32));
            }
        }
        SDL_UnlockTexture(screen_texture);
    }

    SDL_RenderClear(renderer);
    SDL_RenderCopy(renderer, screen_texture, NULL, NULL);
    SDL_RenderPresent(renderer);
}
