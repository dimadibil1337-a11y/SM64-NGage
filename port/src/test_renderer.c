/* Host-only exact pixel sanity checks of the actual port's renderer. */
#include <PR/gbi.h>
#include "gfx_pc.h"
#include "gfx_soft.h"
#include <assert.h>
#include <stdio.h>
#include <stdint.h>
struct GfxDimensions gfx_current_dimensions={176,132,4.f/3.f};
#define W 176
#define H 132
int main(void) {
    gfx_soft_api.init(); gfx_soft_api.start_frame();
    gfx_soft_api.set_viewport(0,0,W,H);gfx_soft_api.set_scissor(0,0,W,H);
    uint8_t c[4]={18,40,61,255};
    gfx_soft_api.fill_rect(0,0,W,H,c);
    uint16_t expected=((18>>3)<<11)|((40>>2)<<5)|(61>>3);
    for(int i=0;i<W*H;i++)assert(gfx_output[i]==expected);
    uint8_t red[4]={255,0,0,255};
    gfx_soft_api.fill_rect(-5,3,7,9,red);
    assert(gfx_output[3*W]==0xf800);
    assert(gfx_output[3*W+7]==expected);
    struct ShaderProgram *sp=gfx_soft_api.create_and_load_new_shader(512);
    assert(sp!=NULL);gfx_soft_api.load_shader(sp);
    float v[]={-0.8f,-0.8f,0.5f,1.f,255.f,0.f,0.f,
                0.8f,-0.8f,0.5f,1.f,0.f,255.f,0.f,
                0.0f,0.8f,0.5f,1.f,0.f,0.f,255.f};
    gfx_soft_api.draw_triangles(v,21,1);
    unsigned changed=0, left=0, right=0;
    for(int y=12;y<H;y++)for(int x=0;x<W;x++)if(gfx_output[y*W+x]!=expected){
       ++changed; if(x<22)++left; if(x>=154)++right;
    }
    printf("RGB565 fill+clip OK; triangle pixels=%u left=%u right=%u center=%04x\n",changed,left,right,gfx_output[(H/2)*W+W/2]);
    assert(gfx_output[(H/2)*W+W/2]!=0);assert(changed>6000 && changed<9000);assert(left>0 && right>0);
    gfx_soft_api.shutdown();
    return 0;
}
