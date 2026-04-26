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
void _post_setup_gpio() {
    // После инициализации дисплея и SD ещё раз принудительно
    // отпускаем все устройства на общей SPI-шине.

    pinMode(CC1101_SS_PIN, OUTPUT);
    pinMode(NRF24_SS_PIN, OUTPUT);
    pinMode(TFT_CS, OUTPUT);
    pinMode(SDCARD_CS, OUTPUT);
    pinMode(SS, OUTPUT);
    pinMode(NRF24_CE_PIN, OUTPUT);

    digitalWrite(CC1101_SS_PIN, HIGH);
    digitalWrite(NRF24_SS_PIN, HIGH);
    digitalWrite(TFT_CS, HIGH);
    digitalWrite(SDCARD_CS, HIGH);
    digitalWrite(SS, HIGH);

    // NRF24 CE должен стартовать LOW
    digitalWrite(NRF24_CE_PIN, LOW);

    // NRF24L01+PA+LNA иногда не успевает нормально стартовать сразу после питания
    delay(200);
}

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
    // Настройки под механический 5-позиционный джойстик
    // DEBOUNCE_MS убирает дребезг контактов
    // NAV_COOLDOWN_MS не даёт одному нажатию сработать два раза
    // SEL_LONG_MS — удержание центральной кнопки для Back/Esc
    static const uint16_t DEBOUNCE_MS = 45;
    static const uint16_t NAV_COOLDOWN_MS = 280;
    static const uint16_t SEL_LONG_MS = 700;

    static bool lastRawUp = false;
    static bool lastRawDown = false;
    static bool lastRawLeft = false;
    static bool lastRawRight = false;
    static bool lastRawSel = false;

    static bool stableUp = false;
    static bool stableDown = false;
    static bool stableLeft = false;
    static bool stableRight = false;
    static bool stableSel = false;

    static bool prevUp = false;
    static bool prevDown = false;
    static bool prevLeft = false;
    static bool prevRight = false;

    static unsigned long changedUpAt = 0;
    static unsigned long changedDownAt = 0;
    static unsigned long changedLeftAt = 0;
    static unsigned long changedRightAt = 0;
    static unsigned long changedSelAt = 0;

    static unsigned long lastNavEventAt = 0;

    unsigned long now = millis();

    bool rawUp = (digitalRead(UP_BTN) == BTN_ACT);
    bool rawDown = (digitalRead(DW_BTN) == BTN_ACT);
    bool rawLeft = (digitalRead(L_BTN) == BTN_ACT);
    bool rawRight = (digitalRead(R_BTN) == BTN_ACT);
    bool rawSel = (digitalRead(SEL_BTN) == BTN_ACT);

    // Debounce UP
    if (rawUp != lastRawUp) {
        lastRawUp = rawUp;
        changedUpAt = now;
    }
    if (now - changedUpAt >= DEBOUNCE_MS) { stableUp = rawUp; }

    // Debounce DOWN
    if (rawDown != lastRawDown) {
        lastRawDown = rawDown;
        changedDownAt = now;
    }
    if (now - changedDownAt >= DEBOUNCE_MS) { stableDown = rawDown; }

    // Debounce LEFT
    if (rawLeft != lastRawLeft) {
        lastRawLeft = rawLeft;
        changedLeftAt = now;
    }
    if (now - changedLeftAt >= DEBOUNCE_MS) { stableLeft = rawLeft; }

    // Debounce RIGHT
    if (rawRight != lastRawRight) {
        lastRawRight = rawRight;
        changedRightAt = now;
    }
    if (now - changedRightAt >= DEBOUNCE_MS) { stableRight = rawRight; }

    // Debounce CENTER / SELECT
    if (rawSel != lastRawSel) {
        lastRawSel = rawSel;
        changedSelAt = now;
    }
    if (now - changedSelAt >= DEBOUNCE_MS) { stableSel = rawSel; }

    uint8_t navCount =
        (stableUp ? 1 : 0) + (stableDown ? 1 : 0) + (stableLeft ? 1 : 0) + (stableRight ? 1 : 0);

    bool anyKey = stableUp || stableDown || stableLeft || stableRight || stableSel;

    if (anyKey) {
        // Если экран спал/приглушён — первое нажатие только будит экран,
        // но не двигает меню.
        if (wakeUpScreen()) {
            prevUp = stableUp;
            prevDown = stableDown;
            prevLeft = stableLeft;
            prevRight = stableRight;
            return;
        }

        AnyKeyPress = true;
    }

    // Навигация: только одно событие на одно физическое нажатие.
    // Если джойстик на мгновение нажал 2 направления сразу — игнорируем,
    // чтобы не было двойного пролистывания.
    if (navCount == 1 && (now - lastNavEventAt >= NAV_COOLDOWN_MS)) {
        if (stableLeft && !prevLeft) {
            PrevPress = true;
            lastNavEventAt = now;
        } else if (stableRight && !prevRight) {
            NextPress = true;
            lastNavEventAt = now;
        } else if (stableUp && !prevUp) {
            UpPress = true;
            PrevPagePress = true;
            lastNavEventAt = now;
        } else if (stableDown && !prevDown) {
            DownPress = true;
            NextPagePress = true;
            lastNavEventAt = now;
        }
    }

    // Обновляем предыдущее состояние только когда нет "диагонали".
    // Это помогает, если механика джойстика кратко замыкает два направления.
    if (navCount <= 1) {
        prevUp = stableUp;
        prevDown = stableDown;
        prevLeft = stableLeft;
        prevRight = stableRight;
    }

    // Центральная кнопка:
    // короткое нажатие = Select
    // удержание = Esc / Back
    if (stableSel) {
        if (!selWasPressed) {
            selWasPressed = true;
            selLongPressSent = false;
            selPressedAt = now;
        } else {
            if (!selLongPressSent && (now - selPressedAt >= SEL_LONG_MS)) {
                EscPress = true;
                selLongPressSent = true;
            }
        }
    } else {
        if (selWasPressed) {
            if (!selLongPressSent && (now - selPressedAt < SEL_LONG_MS)) { SelPress = true; }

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
