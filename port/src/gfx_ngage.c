/* SDL3 presentation and input for a 176x208 Nokia N-Gage. No assets. */
#include <SDL3/SDL.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include "gfx_window_manager_api.h"
#include "gfx_soft.h"
extern void gfx_update_dimensions(void);
#include <stdio.h>
#include <string.h>

enum { SCREEN_W=176, SCREEN_H=208, GAME_W=176, GAME_H=132 };
static SDL_Window *window;
static SDL_Renderer *renderer;
static SDL_Texture *texture;
static uint32_t *rgba_fallback;
/* Only the game is rasterized at reduced resolution; output remains 176x208. */
static uint16_t *scaled;
static int rw=128, rh=96;
static uint16_t xmap[GAME_W], ymap[GAME_H];
static unsigned profile_frames;
static Uint64 profile_start, profile_present;
static bool clear_pending=true;
static void setup_maps(void) {
    for(int x=0;x<GAME_W;x++) xmap[x]=(uint16_t)(x*rw/GAME_W);
    for(int y=0;y<GAME_H;y++) ymap[y]=(uint16_t)(y*rh/GAME_H);
}
static bool running, active;
static bool (*key_down)(int), (*key_up)(int);
static void (*all_up)(void);
static Uint64 deadline;
static unsigned error_count;

static int map_key(SDL_Keycode k) {
    switch(k) {
      case SDLK_UP: return 0x11;
      case SDLK_DOWN: return 0x1f;
      case SDLK_LEFT: return 0x1e;
      case SDLK_RIGHT: return 0x20;
      case SDLK_5: return 0x26;   /* A */
      case SDLK_7: return 0x33;   /* B */
      case SDLK_0: return 0x39;   /* Start */
      case SDLK_9: return 0x36;   /* R */
      case SDLK_1: return 0x25;   /* Z */
      case SDLK_2: return 0x148;  /* C up */
      case SDLK_8: return 0x150;  /* C down */
      case SDLK_4: return 0x14b;  /* C left */
      case SDLK_6: return 0x14d;  /* C right */
      default: return -1;
    }
}
static void shutdown_ngage(void) {
    free(scaled); scaled=NULL;
    free(rgba_fallback); rgba_fallback=NULL;
    SDL_DestroyTexture(texture); texture=NULL;
    SDL_DestroyRenderer(renderer); renderer=NULL;
    SDL_DestroyWindow(window); window=NULL;
    SDL_Quit(); running=false;
}
static void init_ngage(const char *name, bool fs) {
    (void)fs;
    SDL_SetHint("SDL_RENDER_VSYNC", "0");
    if (!SDL_Init(SDL_INIT_VIDEO)) goto fail;
    if (!SDL_CreateWindowAndRenderer(name,SCREEN_W,SCREEN_H,0,&window,&renderer)) goto fail;
    texture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGB565,SDL_TEXTUREACCESS_STREAMING,GAME_W,GAME_H);
    if(!texture) {
        texture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,GAME_W,GAME_H);
        rgba_fallback=malloc(GAME_W*GAME_H*4);
        if(!texture || !rgba_fallback) goto fail;
    }
    SDL_SetTextureBlendMode(texture,SDL_BLENDMODE_NONE);
    SDL_SetTextureScaleMode(texture,SDL_SCALEMODE_NEAREST);
    scaled=malloc(GAME_W*GAME_H*sizeof(*scaled));
    if(!scaled) goto fail;
    setup_maps();
    SDL_Log("SM64 0.3: 128x96 default, Y cycles 88x66 / 176x132 / 128x96");
    active=running=true; deadline=0; return;
fail:
    SDL_Log("N-Gage graphics initialization: %s",SDL_GetError());
    shutdown_ngage(); exit(1);
}
static void set_callbacks(bool (*d)(int),bool (*u)(int),void (*a)(void)) {
    key_down=d; key_up=u; all_up=a;
}
static void set_full_cb(void (*f)(bool)) {(void)f;}
static void set_full(bool v) {(void)v;}
static void dimensions(uint32_t *w,uint32_t *h) {*w=rw; *h=rh;}
void ngage_event(SDL_Event e) {
        if(e.type==SDL_EVENT_QUIT) running=false;
        if(e.type==SDL_EVENT_WINDOW_FOCUS_LOST) {active=false;if(all_up)all_up();}
        if(e.type==SDL_EVENT_WINDOW_FOCUS_GAINED) {active=true;deadline=0;clear_pending=true;}
        if(e.type==SDL_EVENT_KEY_DOWN || e.type==SDL_EVENT_KEY_UP) {
            if(e.type==SDL_EVENT_KEY_DOWN && (e.key.key==SDLK_SOFTRIGHT||e.key.key==SDLK_ESCAPE)) running=false;
            if (e.type==SDL_EVENT_KEY_DOWN && !e.key.repeat && e.key.key==SDLK_3) {
                if(rw==128) {rw=88;rh=66;} else if(rw==88) {rw=176;rh=132;} else {rw=128;rh=96;}
                setup_maps(); gfx_update_dimensions(); clear_pending=true;
                profile_frames=0; profile_start=0; profile_present=0;
                SDL_Log("SM64 render resolution %dx%d",rw,rh);
                return;
            }
            int k=map_key(e.key.key);
            if(k>=0 && e.type==SDL_EVENT_KEY_DOWN && !e.key.repeat && key_down) key_down(k);
            if(k>=0 && e.type==SDL_EVENT_KEY_UP && key_up) key_up(k);
        }
}
static void events(void) {}
bool ngage_running(void) {return running;}
static bool start_frame(void) {return running && active;}
static void present(void) {
    if (!running || !active || !gfx_output) return;
    SDL_FRect dst={0, (SCREEN_H-GAME_H)/2, GAME_W,GAME_H};
    Uint64 begin=SDL_GetTicksNS();
    const uint16_t *source=gfx_output;
    if(rw!=GAME_W || rh!=GAME_H) {
        if(rw==88 && rh==66) {
            /* Exact 2x nearest: duplicate pairs in one aligned 32-bit store. */
            for(int y=0;y<rh;y++) {
                uint32_t *d=(uint32_t*)(scaled+(y*2)*GAME_W);
                const uint16_t *src=gfx_output+y*rw;
                for(int x=0;x<rw;x++) {uint32_t v=src[x];d[x]=v|(v<<16);}
                memcpy(d+rw,d,GAME_W*sizeof(uint16_t));
            }
        } else {
            for(int y=0;y<GAME_H;y++) {
                uint16_t *d=scaled+y*GAME_W;
                const uint16_t *src=gfx_output+ymap[y]*rw;
                for(int x=0;x<GAME_W;x++) d[x]=src[xmap[x]];
            }
        }
        source=scaled;
    }
    const void *pixels=source; int pitch=GAME_W*2;
    if(rgba_fallback) {
        for(int i=0;i<GAME_W*GAME_H;i++) {
            uint32_t v=source[i],r=(v>>11)&31,g=(v>>5)&63,b=v&31;
            rgba_fallback[i]=0xff000000u|((r<<3|r>>2)<<16)|((g<<2|g>>4)<<8)|(b<<3|b>>2);
        }
        pixels=rgba_fallback; pitch=GAME_W*4;
    }
    if(!SDL_UpdateTexture(texture,NULL,pixels,pitch)
      || (clear_pending && (!SDL_SetRenderDrawColor(renderer,0,0,0,255) || !SDL_RenderClear(renderer)))
      || !SDL_RenderTexture(renderer,texture,NULL,&dst)
      || !SDL_RenderPresent(renderer)) {
      if((error_count++ & 63)==0) SDL_Log("Present: %s",SDL_GetError());
    } else clear_pending=false;
    profile_present+=SDL_GetTicksNS()-begin;
}
static void end_present(void) {}
static double seconds(void) {return (double)SDL_GetTicksNS()/1e9;}
static void loop(void (*step)(void)) {
    const Uint64 ns=1000000000ULL/30;
    if(!running)return;
    if(!active) {SDL_Delay(20);return;}
    Uint64 now=SDL_GetTicksNS();
    if(!deadline || now>deadline+ns*2) deadline=now;
    if(deadline>now) SDL_DelayNS(deadline-now);
    if(!profile_start) profile_start=SDL_GetTicksNS();
    step(); deadline+=ns;
    if(++profile_frames==90) {
        Uint64 elapsed=SDL_GetTicksNS()-profile_start;
        SDL_Log("SM64 PERF %dx%d frames=%u elapsed_ms=%u present_ms=%u",rw,rh,
                profile_frames,(unsigned)(elapsed/1000000ULL),(unsigned)(profile_present/1000000ULL));
        profile_frames=0;profile_start=0;profile_present=0;
    }
}
struct GfxWindowManagerAPI gfx_sdl={
    init_ngage,set_callbacks,set_full_cb,set_full,loop,dimensions,events,
    start_frame,present,end_present,seconds,shutdown_ngage
};
/* The FunKey HUD switches resolutions mid-list. Our viewport is fixed. */
void gfx_sdl_upscale_to_fullscreen(void) {}
