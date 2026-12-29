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

#include "display_manager.h"
#include "ntxm/ntxmtools.h"
#include <SDL3/SDL.h>
#include <SDL3/SDL_stdinc.h>
#include <SDL3/SDL_video.h>

#if !SDL_VERSION_ATLEAST(3, 4, 0)
#define SDL_SCALEMODE_PIXELART SDL_SCALEMODE_NEAREST
#endif

Screen *main_screen, *sub_screen;

static bool IsDualScreenShapePlatform(int monitorCount,
                                      SDL_DisplayID *monitorList)
{
	bool isAndroid = !strcmp("Android", SDL_GetPlatform());
	bool isLinux = !strcmp("Linux", SDL_GetPlatform());
	bool isWindows = !strcmp("Windows", SDL_GetPlatform());

	// Dual-screen handhelds generally run either Android or Linux, sometimes Windows.
	if (!isAndroid && !isLinux && !isWindows) {
		return false;
	}

	bool isDualScreen = false;
	if (monitorCount == 2) {
		ntxm_dprintf("Detected potential dual-screen platform\n");
		int nonWideScreenCount = 0;
		for (int i = 0; i < monitorCount; i++) {
			SDL_Rect bounds;
			if (SDL_GetDisplayBounds(monitorList[i], &bounds) && bounds.w &&
			    bounds.h) {
				float ratio = (float)bounds.w / bounds.h;
				if (ratio < 1.59f && ratio > (1.f / 1.59f)) {
					nonWideScreenCount++;
				}
			}
		}
		if (nonWideScreenCount > 0) {
			ntxm_dprintf("Marked as dual-screen platform\n");
			isDualScreen = true;
		}
	}
	return isDualScreen;
}

DisplayManager::DisplayManager(int width, int height, float _scale,
                               bool multiWindow)
{
	bool autoArrange = !width && !height;

	scale = _scale;
	if (scale <= 0.01f) {
		scale = 2.0f;
	}
	if (!width || !height) {
		width = 256;
		height = 192;
	}

	widthTop = width;
	heightTop = height;
	widthBottom = width;
	heightBottom = height;

	main_screen = new Screen(nullptr, widthTop, heightTop, widthTop);
	sub_screen = new Screen(nullptr, widthBottom, heightBottom, widthBottom);

	windowTop = nullptr;
	if (autoArrange) {
		// Auto-arrange windows
		int monitorCount = 0;
		SDL_DisplayID *monitorList = SDL_GetDisplays(&monitorCount);
		if (IsDualScreenShapePlatform(monitorCount, monitorList)) {
			SDL_Rect boundsTop, boundsBottom;
			int monIdxTop = 0;
			int monIdxBottom = 1;
			if (SDL_GetDisplayBounds(monitorList[monIdxTop], &boundsTop) &&
			    SDL_GetDisplayBounds(monitorList[monIdxBottom],
			                         &boundsBottom)) {
				scale = 1.0f;
				while ((boundsTop.h / scale) > 300 &&
				       (boundsBottom.h / scale) > 300) {
					scale += 1.0f;
				}
				widthTop = boundsTop.w / scale;
				heightTop = boundsTop.h / scale;
				widthBottom = boundsBottom.w / scale;
				heightBottom = boundsBottom.h / scale;
				multiWindow = true;

				windowTop = SDL_CreateWindow("NitrousTracker (top screen)",
				                             (int)(scale * widthTop),
				                             (int)(scale * heightTop), 0);
				windowBottom = SDL_CreateWindow(
				    "NitrousTracker (bottom screen)",
				    (int)(scale * widthBottom), (int)(scale * heightBottom), 0);

				if (SDL_SetWindowPosition(
				        windowTop,
				        SDL_WINDOWPOS_CENTERED_DISPLAY(monitorList[monIdxTop]),
				        SDL_WINDOWPOS_CENTERED_DISPLAY(
				            monitorList[monIdxTop])) &&
				    SDL_SetWindowPosition(windowBottom,
				                          SDL_WINDOWPOS_CENTERED_DISPLAY(
				                              monitorList[monIdxBottom]),
				                          SDL_WINDOWPOS_CENTERED_DISPLAY(
				                              monitorList[monIdxBottom]))) {
					SDL_SetWindowFullscreen(windowTop, true);
					SDL_SetWindowFullscreen(windowBottom, true);
				} else {
					// The above code snippet doesn't work on Wayland, so we have to do it
					// the hard way...
					int displayModeTopCount, displayModeBottomCount;
					SDL_DisplayMode **displayModesTop =
					    SDL_GetFullscreenDisplayModes(monitorList[monIdxTop],
						                              &displayModeTopCount);
					SDL_DisplayMode **displayModesBottom =
					    SDL_GetFullscreenDisplayModes(monitorList[monIdxBottom],
						                              &displayModeBottomCount);
					if (displayModesTop != nullptr &&
					    displayModesBottom != nullptr &&
					    displayModeTopCount > 0 && displayModeBottomCount > 0) {
						SDL_SetWindowFullscreenMode(windowTop,
						                            displayModesTop[0]);
						SDL_SetWindowFullscreenMode(windowBottom,
						                            displayModesBottom[0]);
						SDL_SetWindowFullscreen(windowTop, true);
						SDL_SetWindowFullscreen(windowBottom, true);
					}
					SDL_free(displayModesTop);
					SDL_free(displayModesBottom);
				}
			}
		}
		SDL_free(monitorList);
	}

	if (windowTop == nullptr) {
		if (multiWindow) {
			windowTop = SDL_CreateWindow("NitrousTracker (top screen)",
			                             (int)(scale * widthTop),
			                             (int)(scale * heightTop), 0);
			windowBottom = SDL_CreateWindow("NitrousTracker (bottom screen)",
			                                (int)(scale * widthBottom),
			                                (int)(scale * heightBottom), 0);
		} else {
			windowTop =
			    SDL_CreateWindow("NitrousTracker", (int)(scale * getMaxWidth()),
				                 (int)(scale * (heightTop + heightBottom)), 0);
			windowBottom = windowTop;
		}
	}

	if (windowTop == nullptr || windowBottom == nullptr) {
		SDL_Log("SDL_CreateWindow failed: %s", SDL_GetError());
		exit(1);
	}

	rendererTop = SDL_CreateRenderer(windowTop, nullptr);
	rendererBottom =
	    multiWindow ? SDL_CreateRenderer(windowBottom, nullptr) : rendererTop;

	if (rendererTop == nullptr || rendererBottom == nullptr) {
		SDL_Log("SDL_CreateRenderer failed: %s", SDL_GetError());
		exit(1);
	}

	textureTop =
	    SDL_CreateTexture(rendererTop, SDL_PIXELFORMAT_ABGR1555,
		                  SDL_TEXTUREACCESS_STREAMING, widthTop, heightTop);
	textureBottom = SDL_CreateTexture(rendererBottom, SDL_PIXELFORMAT_ABGR1555,
	                                  SDL_TEXTUREACCESS_STREAMING, widthBottom,
	                                  heightBottom);

	if (textureTop == nullptr || textureBottom == nullptr) {
		SDL_Log("SDL_CreateTexture failed: %s", SDL_GetError());
		exit(1);
	}

	SDL_SetTextureScaleMode(textureTop, SDL_SCALEMODE_PIXELART);
	SDL_SetTextureScaleMode(textureBottom, SDL_SCALEMODE_PIXELART);

	lockScreens();
}

DisplayManager::~DisplayManager()
{
	SDL_DestroyTexture(textureBottom);
	SDL_DestroyTexture(textureTop);
	if (isMultiWindow())
		SDL_DestroyRenderer(rendererBottom);
	SDL_DestroyRenderer(rendererTop);
	if (isMultiWindow())
		SDL_DestroyWindow(windowBottom);
	SDL_DestroyWindow(windowTop);
}

void DisplayManager::draw()
{
	SDL_FRect src, dest;
	Screen *screen;

	// TODO: textureTop and textureBottom swapping doesn't work in multi-window mode

	unlockScreens();
	SDL_SetRenderDrawColor(rendererTop, 0, 0, 0, SDL_ALPHA_OPAQUE);
	SDL_RenderClear(rendererTop);

	screen = screensSwapped ? sub_screen : main_screen;
	src = {0, 0, (float)screen->getWidth(), (float)screen->getHeight()};
	dest = {0, 0, scale * screen->getWidth(), scale * screen->getHeight()};
	if (isMultiWindow()) {
		dest.x += scale * (widthTop - screen->getWidth()) / 2.0f;
	} else {
		dest.x += scale * ((getMaxWidth() - screen->getWidth()) / 2.0f);
	}
	SDL_RenderTexture(rendererTop, textureTop, &src, &dest);

	if (isMultiWindow()) {
		SDL_RenderPresent(rendererTop);
		SDL_SetRenderDrawColor(rendererBottom, 0, 0, 0, SDL_ALPHA_OPAQUE);
		SDL_RenderClear(rendererBottom);
	}

	int secondWindowYOffset = screen->getHeight();
	screen = !screensSwapped ? sub_screen : main_screen;
	src = {0, 0, (float)screen->getWidth(), (float)screen->getHeight()};
	dest = {0, 0, scale * screen->getWidth(), scale * screen->getHeight()};
	if (isMultiWindow()) {
		dest.x += scale * (widthBottom - screen->getWidth()) / 2.0f;
	} else {
		dest.x += scale * ((getMaxWidth() - screen->getWidth()) / 2.0f);
		dest.y += scale * secondWindowYOffset;
	}
	SDL_RenderTexture(rendererBottom, textureBottom, &src, &dest);

	SDL_RenderPresent(rendererBottom);
	lockScreens();
}

bool DisplayManager::swapScreens()
{
	unlockScreens();
	screensSwapped = !screensSwapped;
	lockScreens();
	return true;
}

void DisplayManager::convertTouchCoords(SDL_WindowID windowId, float x, float y)
{
	bool isBottomScreen;

	x /= scale;
	y /= scale;

	if (isMultiWindow()) {
		isBottomScreen = windowId == SDL_GetWindowID(windowBottom);
	} else {
		isBottomScreen = y >= main_screen->getHeight();
		if (isBottomScreen)
			y -= main_screen->getHeight();
	}

	Screen *screen = isBottomScreen ? sub_screen : main_screen;
	if (isMultiWindow()) {
		x -= ((isBottomScreen ? widthBottom : widthTop) - screen->getWidth()) /
		     2.0f;
	} else {
		x -= (getMaxWidth() - screen->getWidth()) / 2.0f;
	}

	if (x >= 0.0f && y >= 0.0f && x < screen->getWidth() &&
	    y < screen->getHeight()) {
		PlatformTouchScreen =
		    isBottomScreen ? TOUCH_SCREEN_BOTTOM : TOUCH_SCREEN_TOP;
		PlatformTouchX = x;
		PlatformTouchY = y;
	}
}

void DisplayManager::lockScreens(void)
{
	int widthMain, heightMain, widthSub, heightSub;

	if (!screensSwapped) {
		widthMain = widthTop;
		heightMain = heightTop;
		widthSub = widthBottom;
		heightSub = heightBottom;
	} else {
		widthMain = widthSub = getMinWidth();
		heightMain = heightSub = getMinHeight();
	}

	SDL_Rect rectMain = {0, 0, widthMain, heightMain};
	SDL_Rect rectSub = {0, 0, widthSub, heightSub};
	int pitchMain, pitchSub;

	SDL_Texture *textureMain = screensSwapped ? textureBottom : textureTop;
	SDL_Texture *textureSub = !screensSwapped ? textureBottom : textureTop;

	SDL_LockTexture(textureMain, &rectMain, (void **)&main_screen->pixels,
	                &pitchMain);
	SDL_LockTexture(textureSub, &rectSub, (void **)&sub_screen->pixels,
	                &pitchSub);

	main_screen->setSize(widthMain, heightMain, pitchMain >> 1);
	sub_screen->setSize(widthSub, heightSub, pitchSub >> 1);
}

void DisplayManager::unlockScreens(void)
{
	SDL_UnlockTexture(textureTop);
	SDL_UnlockTexture(textureBottom);
}
