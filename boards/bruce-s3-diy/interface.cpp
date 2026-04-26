#include "core/powerSave.h"
#include <globals.h>
#include <interface.h>

#include <esp_sleep.h>
#include <esp_system.h>

static bool selWasPressed = false;
static bool selLongPressSent = false;
static unsigned long selPressedAt = 0;

/***************************************************************************************
** Function name: _setup_gpio()
** Location: main.cpp
** Description: initial setup for the device
***************************************************************************************/
void _setup_gpio() {
    // Joystick buttons are active LOW to GND -> use internal pullups
    pinMode(UP_BTN, INPUT_PULLUP);
    pinMode(SEL_BTN, INPUT_PULLUP);
    pinMode(DW_BTN, INPUT_PULLUP);
    pinMode(R_BTN, INPUT_PULLUP);
    pinMode(L_BTN, INPUT_PULLUP);

    // Keep SPI slaves deselected on boot
    pinMode(CC1101_SS_PIN, OUTPUT);
    pinMode(NRF24_SS_PIN, OUTPUT);
    pinMode(TFT_CS, OUTPUT);
    pinMode(SDCARD_CS, OUTPUT);
    pinMode(SS, OUTPUT);

    digitalWrite(CC1101_SS_PIN, HIGH);
    digitalWrite(NRF24_SS_PIN, HIGH);
    digitalWrite(TFT_CS, HIGH);
    digitalWrite(SDCARD_CS, HIGH);
    digitalWrite(SS, HIGH);

    // NRF24 CE should start LOW
    pinMode(NRF24_CE_PIN, OUTPUT);
    digitalWrite(NRF24_CE_PIN, LOW);

    // Backlight
    pinMode(TFT_BL, OUTPUT);
    analogWrite(TFT_BL, 255);
}

/***************************************************************************************
** Function name: _post_setup_gpio()
** Location: main.cpp
** Description: second stage gpio setup
***************************************************************************************/
void _post_setup_gpio() {}

/***************************************************************************************
** Function name: getBattery()
** location: display.cpp
** Description: no battery gauge wired in this hardware
***************************************************************************************/
int getBattery() { return 0; }

/***************************************************************************************
** Function name: isCharging()
** Description: no charge-status line wired to MCU
***************************************************************************************/
bool isCharging() { return false; }

/*********************************************************************
** Function: setBrightness
** location: settings.cpp
** set brightness value
**********************************************************************/
void _setBrightness(uint8_t brightval) {
    if (brightval == 0) {
        analogWrite(TFT_BL, 0);
    } else {
        int bl = MINBRIGHT + ((255 - MINBRIGHT) * brightval) / 100;
        analogWrite(TFT_BL, bl);
    }
}

/*********************************************************************
** Function: InputHandler
** Handles the variables PrevPress, NextPress, SelPress, AnyKeyPress and EscPress

** Mapping for your hardware:
** LEFT   -> PrevPress
** RIGHT  -> NextPress
** UP     -> UpPress / PrevPagePress
** DOWN   -> DownPress / NextPagePress
** PRESS short -> SelPress
** PRESS long  -> EscPress
**********************************************************************/
void InputHandler(void) {
    static unsigned long tm = 0;

    if (millis() - tm < 120 && !LongPress) return;

    bool up    = (digitalRead(UP_BTN)  == BTN_ACT);
    bool down  = (digitalRead(DW_BTN)  == BTN_ACT);
    bool left  = (digitalRead(L_BTN)   == BTN_ACT);
    bool right = (digitalRead(R_BTN)   == BTN_ACT);
    bool sel   = (digitalRead(SEL_BTN) == BTN_ACT);

    if (up || down || left || right || sel) {
        tm = millis();
        if (!wakeUpScreen()) AnyKeyPress = true;
        else return;
    }

    if (left)  PrevPress = true;
    if (right) NextPress = true;

    if (up) {
        UpPress = true;
        PrevPagePress = true;
    }

    if (down) {
        DownPress = true;
        NextPagePress = true;
    }

    unsigned long now = millis();

    // Short press on center = Select
    // Long press on center = Esc/Back
    if (sel) {
        if (!selWasPressed) {
            selWasPressed = true;
            selLongPressSent = false;
            selPressedAt = now;
        } else {
            if (!selLongPressSent && (now - selPressedAt >= 700)) {
                EscPress = true;
                selLongPressSent = true;
            }
        }
    } else {
        if (selWasPressed) {
            if (!selLongPressSent && (now - selPressedAt < 700)) {
                SelPress = true;
            }
            selWasPressed = false;
            selLongPressSent = false;
        }
    }
}

/*********************************************************************
** Function: powerOff
** location: mykeyboard.cpp
** On your hardware there is no PMIC under MCU control,
** so software "power off" can only enter deep sleep.
**********************************************************************/
void powerOff() {
    analogWrite(TFT_BL, 0);
    delay(50);
    esp_deep_sleep_start();
}

/*********************************************************************
** Function: checkReboot
** location: mykeyboard.cpp
** No dedicated power button on this hardware
**********************************************************************/
void checkReboot() {}