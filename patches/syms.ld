/* The natives the patches call: each address is a dummy N64Recomp turns into a call of the C function of that name
   (the runtime's <libultra function>_recomp, or src/game's). patches.h renames the libultra calls. */
__start = 0x80000000;

recomp_load_overlays = 0x8F000000;
osRecvMesg_recomp = 0x8F000004;
osEPiStartDma_recomp = 0x8F000008;
recomp_prc_resume = 0x8F00000C;
recomp_prc_yield = 0x8F000010;
recomp_prc_exit = 0x8F000014;
recomp_prc_reset = 0x8F000018;
recomp_survey_register = 0x8F00001C;
osSendMesg_recomp = 0x8F000020;
osJamMesg_recomp = 0x8F000024;
osCreateMesgQueue_recomp = 0x8F000028;
osCreateThread_recomp = 0x8F00002C;
osStartThread_recomp = 0x8F000030;
recomp_hud_widest = 0x8F000034;
mp_aspect_ratio = 0x8F000038;
recomp_hud_sprite_nudge = 0x8F00003C;
recomp_zoom_2d_backgrounds = 0x8F000040;
recomp_hud_picture_sides = 0x8F000044;
mp_play_aspect_ratio = 0x8F000048;
mp_netplay_loader_sent = 0x8F00004C;
