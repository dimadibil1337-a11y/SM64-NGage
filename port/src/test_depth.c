#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <PR/gbi.h>
#include "gfx_pc.h"
#include "gfx_soft.h"
#include "gfx_cc.h"
#include <assert.h>
#include <time.h>
struct GfxDimensions gfx_current_dimensions={176,132,4.f/3.f};
#define W 176
#define H 132
int main(void){
  const uint32_t ids[]={0x00000045,0x01a00045,0x03200045,0x00000551,0x00000a00,0x01200200,0x01081081,0x00200200,0x0120038d,0x0920038d,0x03200a00,0x01200a00,0x01a00a00,0x01141045};
  uint8_t tex[16*16*4]; for(int i=0;i<(int)sizeof(tex);i++)tex[i]=(uint8_t)(i*19+37);
  gfx_soft_api.init();gfx_soft_api.set_viewport(0,0,W,H);gfx_soft_api.set_scissor(0,0,W,H);
  for(int tile=0;tile<2;tile++){uint32_t t=gfx_soft_api.new_texture();gfx_soft_api.select_texture(tile,t);gfx_soft_api.upload_texture(tex,16,16);gfx_soft_api.set_sampler_parameters(tile,false,G_TX_WRAP,G_TX_WRAP);}
  uint64_t hash=1469598103934665603ULL;
  for(unsigned j=0;j<sizeof(ids)/sizeof(*ids);j++){
    struct CCFeatures f;gfx_cc_get_features(ids[j],&f);int n=4+(f.opt_fog?1:0)+(f.used_textures[0]?2:0)+f.num_inputs*(f.opt_alpha?4:3);
    if(n<6||n>14||f.used_textures[1])continue;
    struct ShaderProgram *sp=gfx_soft_api.create_and_load_new_shader(ids[j]);
    gfx_soft_api.load_shader(sp);gfx_soft_api.set_depth_mask(true);gfx_soft_api.set_depth_test(true);gfx_soft_api.set_fog_color((uint8_t[]){25,80,92});
    for(int k=0;k<8;k++){
      gfx_soft_api.start_frame();gfx_soft_api.fill_rect(0,0,W,H,(uint8_t[]){10,20,30,255});
      gfx_soft_api.set_sampler_parameters(0,k&1,G_TX_WRAP,G_TX_CLAMP);
      for(int pass=0;pass<15;pass++){
        float v[3*14]={0};for(int i=0;i<3;i++){float *p=v+i*n; p[0]=i==0?-0.95f:i==1?0.93f:0.01f;p[1]=i==2?0.95f:-0.8f;p[2]=pass==0?0.2f:0.3f+0.02f*pass;p[3]=0.7f+0.15f*i;
          int t=4;if(f.used_textures[0]){p[t++]=i*0.43f;p[t++]=(2-i)*0.41f;}if(f.opt_fog)p[t++]=40+i*40;
          for(;t<n;t++)p[t]=(float)(40+(t*11+i*23+pass*3)%170)*p[3];
        }gfx_soft_api.draw_triangles(v,n*3,1);
      }
      for(int i=0;i<W*H;i++){hash^=gfx_output[i];hash*=1099511628211ULL;}
    }
  }
  printf("shader/depth RGB565 hash %016llx\n",(unsigned long long)hash);
  gfx_soft_api.shutdown();return 0;
}
