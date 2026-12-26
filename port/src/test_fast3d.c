#include <ultra64.h>
#include "gfx_pc.h"
#include "gfx_soft.h"
#include "gfx_window_manager_api.h"
#include <assert.h>
#include <stdio.h>
static void init(const char*n,bool f){(void)n;(void)f;}
static void get(uint32_t*w,uint32_t*h){*w=176;*h=132;}
static bool yes(void){return true;}
static void nop(void){}
static struct GfxWindowManagerAPI api={.init=init,.get_dimensions=get,.handle_events=nop,.start_frame=yes,.swap_buffers_begin=nop,.swap_buffers_end=nop,.shutdown=nop};
void gfx_sdl_upscale_to_fullscreen(void){}
int main(void) {
    static uint16_t color_img,z_img;
    Gfx cmds[10];Gfx *p=cmds;
    gfx_init(&api,&gfx_soft_api,"host-test",false);
    gfx_start_frame();
    gDPSetColorImage(p++,G_IM_FMT_RGBA,G_IM_SIZ_16b,320,&color_img);
    gDPSetDepthImage(p++,&z_img);
    gDPSetCycleType(p++,G_CYC_FILL);
    gDPSetFillColor(p++,0x07c107c1);
    gDPFillRectangle(p++,0,0,319,239);
    gDPSetFillColor(p++,0xf801f801);
    gDPFillRectangle(p++,80,70,239,169);
    gSPEndDisplayList(p++);
    gfx_run(cmds);gfx_end_frame();
    printf("Fast3D display list: corners %04x %04x %04x %04x center %04x\n",gfx_output[0],gfx_output[175],gfx_output[131*176],gfx_output[132*176-1],gfx_output[66*176+88]);
    assert(gfx_output[0]==0x07e0);
    assert(gfx_output[175]==0x07e0);
    assert(gfx_output[131*176]==0x07e0);
    assert(gfx_output[132*176-1]==0x07e0);
    assert(gfx_output[66*176+88]==0xf800);
    gfx_shutdown();return 0;
}
