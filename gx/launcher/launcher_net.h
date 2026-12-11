#ifndef GX_LAUNCHER_NET_H
#define GX_LAUNCHER_NET_H

/* HTTPS (curl + libnx sockets). Waits for NIFM when needed. */
int gx_launcher_net_init(void);
void gx_launcher_net_shutdown(void);

#endif