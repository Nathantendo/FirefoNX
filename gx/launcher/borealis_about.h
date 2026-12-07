/*
 * About tab for the Borealis launcher (credits and open-source licenses).
 */
#ifndef GX_BOREALIS_ABOUT_H
#define GX_BOREALIS_ABOUT_H

#ifdef __cplusplus
namespace brls {
class AppletFrame;
class View;
}
void gx_borealis_about_set_applet_frame(brls::AppletFrame *frame);
brls::View *gx_borealis_make_about_tab();
#endif

#endif