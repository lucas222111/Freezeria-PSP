#include "runtime.h"
#include "game.h"
#include "stations.h"
#include "views.h"
/* One Flash tick is two PSP display refreshes. Late draws can skip a
   picture, never a meter crossing or scripted event. Discard suspend gaps. */
static int dueSteps(unsigned now, unsigned *last) {
    unsigned elapsed = now - *last;
    if (elapsed < 2)
        return 0;
    int steps = elapsed > 12 ? 1 : min(3, elapsed / 2);
    *last = now - (elapsed & 1);
    return steps;
}
#ifdef __PSP__
int main(void) {
    thread("Home", callbacks);
    scePowerSetClockFrequency(333, 333, 166);
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    sceDisplaySetMode(0, 480, 272);
    pspDebugScreenInit();
    pspDebugScreenPrintf("\n   Papa's Freezeria\n\n   Opening the shop...\n");
    if (!loadData()) {
        pspDebugScreenPrintf("\n   Cannot load shop.dat. Copy the complete game folder.\n");
        while (running)
            sceKernelDelayThread(100000);
        sceKernelExitGame();
        return 1;
    }
    loadSaves();
    thread("FreezeriaAudio", audioThread);
    unsigned last = sceDisplayGetVcount() - 2;
    while (running) {
        int due = dueSteps(sceDisplayGetVcount(), &last);
        if (!due) {
            sceDisplayWaitVblankStart();
            continue;
        }
        SceCtrlData pad = {0};
        sceCtrlPeekBufferPositive(&pad, 1);
        for (int i = 0; i < due; i++) {
            int prev = state;
            stickY = (int)pad.Ly - 128;
            input(pad.Buttons, (int)pad.Lx - 128);
            update();
            if (prev != state)
                break;
        }
        render();
        present();
    }
    sceKernelDelayThread(55000);
    sceKernelExitGame();
    return 0;
}
#else
#include "../tools/test.h"
#endif
