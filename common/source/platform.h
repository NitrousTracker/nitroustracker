/*
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, either version 3 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef NT_PLATFORM_H_
#define NT_PLATFORM_H_

#include "settings.h"

#include "tobkit/screen.h"
using namespace tobkit;

#ifdef NT_PLATFORM_NDS
typedef u16 PlatformKeyMask;
#else
typedef u32 PlatformKeyMask;
#endif

extern Screen *main_screen, *sub_screen;

/**
 * Start recording input from microphone.
 * @param size Size of sample buffer, in bytes.
 * @param freuqency Pointer to requested recording frequency; overwritten with actual recording frequency.
 * @return bool True on success.
 */
bool PlatformMicStartRecording(uint32_t size, uint32_t *frequency);
/**
 * Stop recording input from microphone.
 * @param size Returned size of sample buffer, in bytes.
 * @return void* Ppointer to sample buffer; transfers ownership.
 */
void *PlatformMicStopRecording(uint32_t *size);
/**
 * Get the current approximate recording position, in bytes.
 */
uint32_t PlatformMicGetRecordingPosition(void);

bool PlatformInitFilesystem(void);
bool PlatformInit(int argc, char *argv[]);
void PlatformExit(void);
void PlatformClearMainScreen(tobkit_pixel_t color);
void PlatformClearSubScreen(tobkit_pixel_t color);
void PlatformFlipMainScreen(void);
void PlatformDrawSubScreen(void);
bool PlatformWaitVBlank(void);
void PlatformVideoFadeIn(void);
bool PlatformVideoAreScreensSwapped(void);
bool PlatformVideoSwapScreens(void);

extern PlatformKeyMask PlatformKey_LEFT, PlatformKey_UP, PlatformKey_RIGHT,
    PlatformKey_DOWN;
extern PlatformKeyMask PlatformKey_A, PlatformKey_B, PlatformKey_X,
    PlatformKey_Y, PlatformKey_L, PlatformKey_R;
extern PlatformKeyMask PlatformKey_START, PlatformKey_SELECT, PlatformKey_TOUCH;
extern PlatformKeyMask PlatformKeysDown, PlatformKeysUp, PlatformKeysHeld;
extern u16 PlatformTouchX, PlatformTouchY;
extern u8 PlatformTouchScreen;

#define TOUCH_SCREEN_TOP 0
#define TOUCH_SCREEN_BOTTOM 1

void PlatformSetInputLayout(Handedness handedness);
void PlatformInputUpdate(void);
void PlatformInputSetRepeat(int delay, int rate_delay);

#endif
