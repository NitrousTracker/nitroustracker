// SPDX-License-Identifier: Zlib
// SPDX-FileNotice: Modified from the original version by the BlocksDS project.
//
// Copyright (C) 2005 Michael Noland (joat)
// Copyright (C) 2005 Jason Rogers (Dovoto)
// Copyright (C) 2005-2015 Dave Murphy (WinterMute)
// Copyright (C) 2023 Antonio Niño Díaz
// Copyright (C) 2026 Adrian "asie" Siekierka

// NitrousTracker ARM7 core

#include "nds/interrupts.h"
#include <nds.h>
#include <ntxm/ntxm7.h>
#ifdef MIDI
#include <dswifi7.h>
#endif

NTXM7 *ntxm7 = 0;
volatile bool exit_loop = false;
extern bool ntxm_recording;

void powerButtonCallback(void)
{
    exit_loop = true;
}

void vcountHandler(void)
{
	if (ntxm_recording)
		return;
    inputGetAndSend();
}

// This is the callback for the timer
void ntxmTimerHandler(void)
{
	ntxm7->timerHandler();
}

int main(void)
{
#ifdef DEBUG
    // The ARM9 exception handler can trap data aborts and undefined instruction
    // exceptions. However, the ARM7 handler can only trap undefined
    // instructions. When an exception happens, a message is sent to the ARM9 to
    // display the crash information.
    defaultExceptionHandler();
#endif

    // Initialize sound hardware
    // Required for some functions within libnds
    enableSound();

    // Read user information from the firmware (name, birthday, etc)
    readUserSettings();

    // Stop LED blinking
    ledBlink(LED_ALWAYS_ON);

    // Using the calibration values read from the firmware with
    // readUserSettings(), calculate some internal values to convert raw
    // coordinates into screen coordinates.
    touchInit();

    irqInit();
    fifoInit();

    // Enable the system counter
    systemCounterSetup();

#ifdef MIDI
    installWifiFIFO();
#endif

    installSystemFIFO(); // Sleep mode, storage, firmware...

    // This sets a callback that is called when the power button in a DSi
    // console is pressed. It has no effect in a DS.
    setPowerButtonCB(powerButtonCallback);

    // Read current date from the RTC and setup a task to update the time
    // regularly. The task simply adds one second every time, it doesn't read
    // the date. Reading the RTC is very slow, so it's a bad idea to do it
    // frequently.
    initClockIRQSystemTask();

    // Now that the FIFO is setup we can start sending input data to the ARM9.
    SetYtrigger(80);
	irqSet(IRQ_VCOUNT, vcountHandler);
    irqEnable(IRQ_VCOUNT | IRQ_VBLANK);

    // Create and initialize NTXM player
	ntxm7 = new NTXM7(ntxmTimerHandler);
	irqSet(IRQ_TIMER0, ntxmTimerHandler);
	irqEnable(IRQ_TIMER0);

    while (!exit_loop)
    {
        const uint16_t key_mask = KEY_SELECT | KEY_START | KEY_L | KEY_R;
        uint16_t keys_pressed = ~REG_KEYINPUT;

        if ((keys_pressed & key_mask) == key_mask)
            exit_loop = true;

        cothread_yield_irq(IRQ_VBLANK);
    }

    return 0;
}
