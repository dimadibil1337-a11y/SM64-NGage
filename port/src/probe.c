/* Original synthetic exercise of the upstream renderer, not a game. */
#define SDL_MAIN_USE_CALLBACKS 1
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <ultra64.h>
#include "gfx_pc.h"
#include "gfx_soft.h"
#include "gfx_window_manager_api.h"
#include "gfx_cc.h"
extern struct GfxWindowManagerAPI gfx_sdl;

static unsigned frame;
static void tick(void) {
    if(!gfx_sdl.start_frame())return;
    static uint16_t color_img,z_img;
    Gfx cmds[10];Gfx *p=cmds;
    gfx_start_frame();
    gDPSetColorImage(p++,G_IM_FMT_RGBA,G_IM_SIZ_16b,320,&color_img);
    gDPSetDepthImage(p++,&z_img);
    gDPSetCycleType(p++,G_CYC_FILL);
    gDPSetFillColor(p++,0x07c107c1);
    gDPFillRectangle(p++,0,0,319,239);
    gDPSetFillColor(p++,0xf801f801);
    int x=(int)(frame++%256);
    gDPFillRectangle(p++,x,70,x+63,169);
    gSPEndDisplayList(p++);
    gfx_run(cmds);gfx_end_frame();
}
extern void ngage_event(SDL_Event e);
extern bool ngage_running(void);
SDL_AppResult SDL_AppInit(void **state,int argc,char **argv) {
    (void)state;(void)argc;(void)argv;
    gfx_init(&gfx_sdl,&gfx_soft_api,"SM64 platform preview (not game)",false);
    return SDL_APP_CONTINUE;
}
SDL_AppResult SDL_AppEvent(void *state,SDL_Event *e) {
    (void)state; ngage_event(*e);
    return ngage_running()?SDL_APP_CONTINUE:SDL_APP_SUCCESS;
}
SDL_AppResult SDL_AppIterate(void *state) {
    (void)state; gfx_sdl.main_loop(tick);
    return ngage_running()?SDL_APP_CONTINUE:SDL_APP_SUCCESS;
}
void SDL_AppQuit(void *state,SDL_AppResult result) {
    (void)state;(void)result;
    gfx_shutdown();
}
