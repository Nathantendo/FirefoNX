/*
    Copyright 2019 natinusala
    Copyright 2019 WerWolv
    Copyright 2019 p-sam

    Licensed under the Apache License, Version 2.0 (the "License");
    you may not use this file except in compliance with the License.
    You may obtain a copy of the License at

        http://www.apache.org/licenses/LICENSE-2.0

    Unless required by applicable law or agreed to in writing, software
    distributed under the License is distributed on an "AS IS" BASIS,
    WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
    See the License for the specific language governing permissions and
    limitations under the License.
*/

#include <stdio.h>
#include <switch.h>
#include <unistd.h>

static int nxlink_sock = -1;

void userAppInit()
{
    printf("userAppInit\n");
    appletLockExit();

    /* Sockets are initialized in gx/host_nx.c net_add() (browser) or
     * gx/launcher/update.c (update checks). Initializing here prevented net_add
     * from applying its larger session/buffer settings. */

#ifdef DEBUG
    nxlink_sock = nxlinkStdio();
#endif

    romfsInit();
    hidsysInitialize();
    inssInitialize();
    plInitialize(PlServiceType_User);
    setsysInitialize();
    setInitialize();
    psmInitialize();
    nifmInitialize(NifmServiceType_User);
    lblInitialize();
}

void userAppExit()
{
    printf("userAppExit\n");

    // backlight
    lblExit();
    // network state
    nifmExit();
    // power state
    psmExit();
    // system language...
    setExit();
    // system theme, system version...
    setsysExit();
    // system font
    plExit();

    inssExit();
    hidsysExit();
    romfsExit();

    if (nxlink_sock != -1)
        close(nxlink_sock);

    appletUnlockExit();
}
