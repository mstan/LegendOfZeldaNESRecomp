/* Original cycle CPU and guest input; Zelda's voxel profile changes only the
 * displayed scene and, in first-person, the player's direction mapping. */
#include "cyc_host_extras.h"
#include "cyc_input.h"
#include "cyc_render.h"
#include "cyc_video.h"
#include "cyc_tcp.h"
#include "cyc_recomp.h"
#include "cycle_bridge.h"
#include "zelda_voxel.h"
#include "zelda_world.h"
#include "zelda_save_menu.h"
#include "keybinds.h"
#include "mod_runtime.h"
#include "voxel_renderer.h"
#if defined(NESRECOMP_CYCLE_HDPACK) && !defined(NESRECOMP_CYCLE_HDPACK_MODS)
#include "cyc_hdpack.h"
#endif
#include <string.h>
#include <stdio.h>

static uint32_t picture[CYC_VIDEO_MAX_WIDTH * 240];
/* Frame-end owns preparation; present consumes the same owned picture. Core
 * revisions cover completed frames and loads, while host input/events/options
 * can change the view without advancing the guest. Never serialize this cache. */
static bool picture_valid;
static uint64_t picture_generation,picture_builds,picture_hits;
static int picture_video_width,picture_width=256;
static void power_on(void *ctx) {
    (void)ctx;
    picture_valid=false;picture_builds=picture_hits=0;
    cyc_presentation_sync();
    char path[1024];char *base=SDL_GetBasePath();
    snprintf(path,sizeof path,"%sLegendOfZeldaNESRecomp.exe",base?base:"");SDL_free(base);
    keybinds_init_readonly(path);
    zelda_voxel_init();
    zelda_world_reset();
#if defined(NESRECOMP_CYCLE_HDPACK) && !defined(NESRECOMP_CYCLE_HDPACK_MODS)
    cyc_hdpack_power_on();
#endif
}
static void input(void *ctx, uint8_t buttons[2]) {
    (void)ctx;
    picture_valid=false;
    cyc_presentation_sync();
    g_controller1_buttons=buttons[0];
    zelda_voxel_update_hotkey();
    buttons[0]=g_controller1_buttons;
    zelda_save_menu_input(buttons);
}
static void event(void *ctx, const void *ev, int player) {
    (void)ctx;
    picture_valid=false;
    cyc_presentation_event((const SDL_Event *)ev,player);
    zelda_voxel_handle_event((const SDL_Event *)ev);
    zelda_world_event((const SDL_Event *)ev);
}
static void frame_end(void *ctx) {
    (void)ctx;
    uint64_t generation=cyc_render_generation();
    int video_width=cyc_video_width();
    if(picture_valid && picture_generation==generation && picture_video_width==video_width) {
        picture_hits++;return;
    }
    zelda_world_frame_end();
    cyc_presentation_sync();
    int width,height;const uint32_t *native=cyc_render_present(&width,&height);
    memcpy(picture,native,(size_t)width*height*sizeof(*picture));
    zelda_voxel_post_render(picture);
    picture_width=width;picture_video_width=cyc_video_width();
    picture_generation=cyc_render_generation();picture_valid=true;picture_builds++;
}
static void state_loaded(void *ctx) {
    (void)ctx;
    picture_valid=false;
    zelda_world_state_loaded();
}
static const uint32_t *present(void *ctx,int *width,int *height) {
    /* Rebuild only if the core or presentation state changed since preparation.
     * State loads always discard this derived picture. */
    frame_end(ctx);
    const uint32_t *world=zelda_world_present(width,height);
    if(world)return world;
#if defined(NESRECOMP_CYCLE_HDPACK) && !defined(NESRECOMP_CYCLE_HDPACK_MODS)
    return cyc_hdpack_present(picture,width,height);
#endif
    *width=picture_width;*height=240;
    return picture;
}
static bool option(void *ctx,const char *name,const char *value) {
    (void)ctx;
    picture_valid=false;
    if(!strncmp(name,"--world-",8))return zelda_world_option(name,value);
#ifdef NESRECOMP_CYCLE_HDPACK_MODS
    if(nes_mod_hd_pack() && strcmp(value,"stock")) {
        fprintf(stderr,"HD textures and voxel views require separate display selections\n");return false;
    }
#endif
#if defined(NESRECOMP_CYCLE_HDPACK) && !defined(NESRECOMP_CYCLE_HDPACK_MODS)
    if(!strcmp(name,"--hdpack")){cyc_hdpack_config(strcmp(value,"off")!=0,!strcmp(value,"off")?"":value);return true;}
    if(strcmp(value,"stock"))return false;
#endif
    if(!strcmp(value,"stock"))zelda_voxel_set_mod_enabled(0);
    else if(!strcmp(value,"diorama") || !strcmp(value,"first-person")) {
        int fp=!strcmp(value,"first-person");
        zelda_voxel_configure_mod(fp,fp?0:35,fp?0:-20,0,100,fp?115:135);
        zelda_voxel_set_mod_enabled(1);
    } else return false;
    zelda_voxel_init();return true;
}
static void state(int id,const char *line) {
    (void)line;cyc_presentation_sync();
    char out[1000];
    snprintf(out,sizeof out,"\"mode\":%u,\"room\":%u,\"link_x\":%u,\"link_y\":%u,\"direction\":%u,\"link_state\":%u,\"hearts\":%u,\"sword\":%u,\"paused\":%u,\"submenu\":%u,\"voxel\":%d,\"width\":%d",
        g_ram[0x12],g_ram[0xeb],g_ram[0x70],g_ram[0x84],g_ram[0x98],g_ram[0xac],g_ram[0x66f],g_ram[0x657],g_ram[0xe0],g_ram[0xe1],zelda_voxel_cycle_mode(),g_render_width);
    size_t used=strlen(out);
    snprintf(out+used,sizeof out-used,",\"game_mode\":%u,\"hp\":%u,\"sub_mode\":%u",g_ram[0x12],g_ram[0x66f],g_ram[0x13]);
    cyc_tcp_ok(id,out);
}
static void entities(int id,const char *line) {
    (void)line;cyc_presentation_sync();char out[3000];
    int n=snprintf(out,sizeof out,"\"frame\":%llu,\"mode\":%u,\"sub\":%u,\"slots\":[",(unsigned long long)g_frame_count,g_ram[0x12],g_ram[0x11]);
    for(int i=0;i<12;i++)n+=snprintf(out+n,sizeof out-(size_t)n,"%s{\"i\":%d,\"type\":%u,\"x\":%u,\"y\":%u,\"dir\":%u,\"state\":%u,\"meta\":%u,\"timer\":%u,\"uninit\":%u}",
        i?",":"",i,g_ram[0x34f+i],g_ram[0x70+i],g_ram[0x84+i],g_ram[0x98+i],g_ram[0xac+i],g_ram[0x405+i],g_ram[0x28+i],g_ram[0x492+i]);
    snprintf(out+n,sizeof out-(size_t)n,"]");cyc_tcp_ok(id,out);
}
static void entity(int id,const char *line) {
    long slot=1;cyc_tcp_long(line,"slot",&slot);if(slot<0 || slot>11)slot=1;
    cyc_presentation_sync();char out[1000];
    snprintf(out,sizeof out,"\"frame\":%llu,\"slot\":%ld,\"type\":\"0x%02X\",\"x\":%u,\"y\":%u,\"dir\":%u,\"state\":\"0x%02X\",\"meta\":%u,\"timer\":%u,\"uninit\":\"0x%02X\",\"stun_cycle\":%u,\"paused\":%u,\"menu_state\":%u,\"mode\":%u,\"sub\":%u",
        (unsigned long long)g_frame_count,slot,g_ram[0x34f+slot],g_ram[0x70+slot],g_ram[0x84+slot],g_ram[0x98+slot],g_ram[0xac+slot],g_ram[0x405+slot],g_ram[0x28+slot],g_ram[0x492+slot],g_ram[0x26],g_ram[0xe0],g_ram[0xe1],g_ram[0x12],g_ram[0x11]);cyc_tcp_ok(id,out);
}
static void presentation_state(int id,const char *line) {
    (void)line;char out[512];
    uint64_t terrain_builds=0,terrain_hits=0;
    nes_voxel_retained_stats(&terrain_builds,&terrain_hits);
    snprintf(out,sizeof out,"\"valid\":%s,\"builds\":%llu,\"hits\":%llu,\"generation\":%llu,\"core_generation\":%llu,\"width\":%d,\"terrain_builds\":%llu,\"terrain_hits\":%llu,\"terrain_bytes\":%llu",
        picture_valid?"true":"false",(unsigned long long)picture_builds,(unsigned long long)picture_hits,
        (unsigned long long)picture_generation,(unsigned long long)cyc_render_generation(),picture_width,
        (unsigned long long)terrain_builds,(unsigned long long)terrain_hits,
        (unsigned long long)nes_voxel_retained_bytes());
    cyc_tcp_ok(id,out);
}
static void tcp_setup(void *ctx) {
    (void)ctx;cyc_tcp_register("zelda_state","Guest state and voxel view",state);
    cyc_tcp_register("entity_snapshot","Original Zelda entity slots",entities);
    cyc_tcp_register("entity_slot","Detailed original entity slot",entity);
    cyc_tcp_register("zelda_presentation","Prepared picture revisions and reuse counters",presentation_state);
    zelda_world_tcp_setup();
}
static const CycHostOption options[]={
    {"--world-view",true,"World view: off, follow, atlas, seamless or seamless-atlas"},
    {"--world-size",true,"Development world viewport WxH (128..4096 x 128..2048)"},
    {"--voxel",true,"stock, diorama or first-person"},
#if defined(NESRECOMP_CYCLE_HDPACK) && !defined(NESRECOMP_CYCLE_HDPACK_MODS)
    {"--hdpack",true,"Remastered texture pack directory, or off"},
#endif
};
static bool function_hook_supported(void *ctx, const char *id) {
    (void)ctx; (void)id;
    /* The separately compiled USA Revision A program has no qualified
     * enhancement hook map yet. Preserve the existing primary/legacy maps;
     * normal guarded runtime mods remain available on every image. */
    return cyc_native_prg_hash != 0x1068041fu;
}
static const CycInputProfile input_profile={
    .id="zelda-1",.game_label={"Save menu"},.game_key={"F9"},.game_pad={"leftstick+rightstick"},
};
const CycHostExtras *cyc_host_extras(void) {
    static const CycHostExtras extras={.present=present,.power_on=power_on,.frame_end=frame_end,
        .input=input,.event=event,.options=options,.option_count=sizeof(options)/sizeof(options[0]),.option=option,.tcp_setup=tcp_setup,.state_loaded=state_loaded,.input_profile=&input_profile,
        .function_hook_supported=function_hook_supported};
    return &extras;
}

/* One executable for several cartridge images: the accepted table lives in the
 * generated zelda_accepted_images.c, built by CMakeLists.txt from NESRECOMP_ROM
 * plus ZELDA_EXTRA_ROMS (see docs/ROM_HEADERS.md). The translation and font-mod
 * images change the cartridge's data banks, not its executable layout, so code
 * generated from the retail image is valid for them; an image other than the
 * compiled one runs on the cycle-accurate interpreter, because the compiler
 * bakes ROM bytes into constants. */
