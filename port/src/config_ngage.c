/* Initial settings for the N-Gage platform. */
#include "pc/configfile.h"
bool configFullscreen=true,configDrawSky=true,configFiltering=false,configEnableSound=false,configEnableFog=true;
unsigned int configFrameskip=0,configScreenWidth=176,configScreenHeight=132;
unsigned int configKeyA=0x26,configKeyB=0x33,configKeyStart=0x39,configKeyR=0x36,configKeyZ=0x25;
unsigned int configKeyCUp=0x148,configKeyCDown=0x150,configKeyCLeft=0x14b,configKeyCRight=0x14d;
unsigned int configKeyStickUp=0x11,configKeyStickDown=0x1f,configKeyStickLeft=0x1e,configKeyStickRight=0x20;
void configfile_load(const char *filename){(void)filename;}
void configfile_save(const char *filename){(void)filename;}
