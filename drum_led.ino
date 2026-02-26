#include <Adafruit_NeoPixel.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>
// Определяем пины
#define LED_PIN_1 0
#define LED_PIN_2 1
#define MIC_DIGITAL_PIN 4
#define BUTTON_PIN 9
// BLE настройки
#define BLE_DEVICE_NAME "LED Strip Controller"
#define SERVICE_UUID "4fafc201-1fb5-459e-8fcc-c5c9c331914b"
#define CHARACTERISTIC_UUID_MODE "beb5483e-36e1-4688-b7f5-ea07361b26a8"
#define CHARACTERISTIC_UUID_COLOR "beb5483e-36e1-4688-b7f5-ea07361b26a9"
#define CHARACTERISTIC_UUID_SPEED "beb5483e-36e1-4688-b7f5-ea07361b26aa"
#define CHARACTERISTIC_UUID_BRIGHTNESS "beb5483e-36e1-4688-b7f5-ea07361b26ab"
BLEServer *pServer = nullptr;
BLECharacteristic *pCharacteristicMode = nullptr;
BLECharacteristic *pCharacteristicColor = nullptr;
BLECharacteristic *pCharacteristicSpeed = nullptr;
BLECharacteristic *pCharacteristicBrightness = nullptr;
bool deviceConnected = false;
bool oldDeviceConnected = false;
// Callback для подключения/отключения
class MyServerCallbacks: public BLEServerCallbacks {
    void onConnect(BLEServer* pServer) {
        deviceConnected = true;
    }
    void onDisconnect(BLEServer* pServer) {
        deviceConnected = false;
    }
};
// Настройки светодиодных лент (нужны до strip1/strip2 и MyCallbacks)
#define NUM_LEDS_1 41
#define NUM_LEDS_2 41
// Режимы работы (нужны до MyCallbacks и volatile currentMode)
enum Mode {
    AURORA_MODE, // 0: Режим северного сияния
    AUTO_MODE, // 1: Авторежим
    BPM_MODE, // 2: Режим по BPM
    MIC_RAINBOW_WAVE, // 4
    MIC_RAINBOW_PULSE, // 5
    MIC_RAINBOW_RUNNING, // 6
    MIC_STROBE_WHITE, // 7
    MIC_WAVE_AND_PULSE, // 8
    CONST_COLOR_CYCLE, // 9
    CONST_RAINBOW_BREATHE, // 10
    NUM_MODES
};
// Объекты NeoPixel (нужны в MyCallbacks)
Adafruit_NeoPixel strip1(NUM_LEDS_1, LED_PIN_1, NEO_GRB + NEO_KHZ800);
Adafruit_NeoPixel strip2(NUM_LEDS_2, LED_PIN_2, NEO_GRB + NEO_KHZ800);
// Переменные для пользовательских настроек (volatile для BLE колбэка)
volatile uint32_t customColor = 0;
volatile uint32_t customColorTo = 0;
volatile bool useCustomColor = false;
volatile bool useColorRange = false;
volatile int auroraSpeed = 2; // 1–8: чем меньше, тем медленнее северное сияние
volatile int WAVE_SPEED = 80;
volatile int BRIGHTNESS = 150;
volatile Mode currentMode = AURORA_MODE;
// Флаг для централизованного обновления лент
bool needsUpdate = false;
// Объявление функции Wheel (определена позже)
uint32_t Wheel(int WheelPos);
// Callback для получения данных
class MyCallbacks: public BLECharacteristicCallbacks {
    void onWrite(BLECharacteristic *pCharacteristic) {
        String valueStr = pCharacteristic->getValue();
        valueStr.trim();
        if (valueStr.length() == 0) return;
        BLEUUID uuid = pCharacteristic->getUUID();
        if (uuid.equals(BLEUUID(CHARACTERISTIC_UUID_MODE))) {
            int mode = 0;
            for (int i = 0; i < (int)valueStr.length(); i++) {
                char c = valueStr.charAt(i);
                if (c >= '0' && c <= '9') mode = mode * 10 + (c - '0');
                else break;
            }
            if (mode >= 0 && mode < NUM_MODES) {
                currentMode = (Mode)mode;
                strip1.setBrightness(BRIGHTNESS);
                strip2.setBrightness(BRIGHTNESS);
                strip1.clear();
                strip2.clear();
                needsUpdate = true;
                strip1.show();
                strip2.show();
            }
        }
        else if (uuid.equals(BLEUUID(CHARACTERISTIC_UUID_COLOR))) {
            if (valueStr.length() > 0 && valueStr.length() < 35) {
                    int firstComma = valueStr.indexOf(',');
                    if (firstComma > 0 && firstComma < (int)valueStr.length() - 1) {
                        int secondComma = valueStr.indexOf(',', firstComma + 1);
                        if (secondComma > firstComma && secondComma < (int)valueStr.length() - 1) {
                            int thirdComma = valueStr.indexOf(',', secondComma + 1);
                            if (thirdComma > secondComma && thirdComma < (int)valueStr.length() - 1) {
                                int fourthComma = valueStr.indexOf(',', thirdComma + 1);
                                int fifthComma = (fourthComma > 0) ? valueStr.indexOf(',', fourthComma + 1) : -1;
                                if (fifthComma > fourthComma && fifthComma < (int)valueStr.length() - 1) {
                                    int r1 = constrain(valueStr.substring(0, firstComma).toInt(), 0, 255);
                                    int g1 = constrain(valueStr.substring(firstComma + 1, secondComma).toInt(), 0, 255);
                                    int b1 = constrain(valueStr.substring(secondComma + 1, thirdComma).toInt(), 0, 255);
                                    int r2 = constrain(valueStr.substring(thirdComma + 1, fourthComma).toInt(), 0, 255);
                                    int g2 = constrain(valueStr.substring(fourthComma + 1, fifthComma).toInt(), 0, 255);
                                    int b2 = constrain(valueStr.substring(fifthComma + 1).toInt(), 0, 255);
                                    customColor = strip1.Color(r1, g1, b1);
                                    customColorTo = strip1.Color(r2, g2, b2);
                                    useCustomColor = true;
                                    useColorRange = true;
                                    needsUpdate = true;
                                }
                            } else {
                                int r = constrain(valueStr.substring(0, firstComma).toInt(), 0, 255);
                                int g = constrain(valueStr.substring(firstComma + 1, secondComma).toInt(), 0, 255);
                                int b = constrain(valueStr.substring(secondComma + 1).toInt(), 0, 255);
                                customColor = strip1.Color(r, g, b);
                                useCustomColor = true;
                                useColorRange = false;
                                needsUpdate = true;
                            }
                        }
                    } else {
                        int h = constrain(valueStr.toInt(), 0, 360);
                        customColor = Wheel(h);
                        useCustomColor = true;
                        useColorRange = false;
                        needsUpdate = true;
                    }
            }
        }
        else if (uuid.equals(BLEUUID(CHARACTERISTIC_UUID_SPEED))) {
            int speed = 0;
            for (int i = 0; i < (int)valueStr.length(); i++) {
                char c = valueStr.charAt(i);
                if (c >= '0' && c <= '9') speed = speed * 10 + (c - '0');
                else break;
            }
            if (speed > 0 && speed <= 1000) {
                WAVE_SPEED = speed;
                auroraSpeed = map(speed, 1, 1000, 1, 8);
                needsUpdate = true;
            }
        }
        else if (uuid.equals(BLEUUID(CHARACTERISTIC_UUID_BRIGHTNESS))) {
            int brightness = 0;
            for (int i = 0; i < (int)valueStr.length(); i++) {
                char c = valueStr.charAt(i);
                if (c >= '0' && c <= '9') brightness = brightness * 10 + (c - '0');
                else break;
            }
            brightness = constrain(brightness, 0, 255);
            BRIGHTNESS = brightness;
            strip1.setBrightness(BRIGHTNESS);
            strip2.setBrightness(BRIGHTNESS);
            needsUpdate = true;
        }
    }
};
// Настройки эффекта "радужной волны" (под 41 LED: было 12/13 при 150)
#define WAVE_WIDTH 4
#define START_WAVE_WIDTH 4
#define START_WAVE_SPEED 80
// Настройки для режима северного сияния
#define AURORA_LAYERS 3
#define AURORA_BASE_HUE 160 // Базовый оттенок (зелено-синий)
// Настройки определения ударов
#define DEBOUNCE_DELAY 30
#define BUTTON_DEBOUNCE_DELAY 20
// Максимальное количество одновременных волн (под 41 LED: меньше волн)
#define MAX_WAVES 4
// Интервал шага волны (мс)
#define WAVE_STEP_INTERVAL 25
#define BPM_SAMPLES 8
Mode internalMode = MIC_RAINBOW_WAVE; // Для AUTO_MODE и BPM_MODE
// Переменные для пошаговой волны
bool runningWaveActive[2][MAX_WAVES] = {{false}, {false}};
float runningWavePosition[2][MAX_WAVES] = {{0.0f}, {0.0f}};
uint32_t runningLastUpdateTime[2][MAX_WAVES] = {{0}, {0}};
uint8_t runningWaveHueShift[2][MAX_WAVES] = {{0}, {0}};
// Переменные для AUTO_MODE
uint32_t lastAutoSwitchTime = 0;
uint32_t autoSwitchInterval = 0;
// Переменные для BPM_MODE
uint32_t beatTimes[BPM_SAMPLES] = {0};
int beatIndex = 0;
float averageBPM = 0;
// Функция для преобразования HSV в RGB (исправлена для значений > 255)
uint32_t Wheel(int WheelPos) {
    // Нормализуем значение в диапазон 0-255
    WheelPos = WheelPos % 256;
    if (WheelPos < 0) WheelPos += 256;
   
    WheelPos = 255 - WheelPos;
    if (WheelPos < 85) {
        return Adafruit_NeoPixel::Color(255 - WheelPos * 3, 0, WheelPos * 3);
    }
    if (WheelPos < 170) {
        WheelPos -= 85;
        return Adafruit_NeoPixel::Color(0, WheelPos * 3, 255 - WheelPos * 3);
    }
    WheelPos -= 170;
    return Adafruit_NeoPixel::Color(WheelPos * 3, 255 - WheelPos * 3, 0);
}
// Интерполяция между двумя цветами (t 0..1)
static inline uint32_t lerpColor(uint32_t c1, uint32_t c2, float t) {
    if (t < 0) t = 0;
    if (t > 1) t = 1;
    uint8_t r1 = (c1 >> 16) & 0xFF, g1 = (c1 >> 8) & 0xFF, b1 = c1 & 0xFF;
    uint8_t r2 = (c2 >> 16) & 0xFF, g2 = (c2 >> 8) & 0xFF, b2 = c2 & 0xFF;
    uint8_t r = (uint8_t)((int)r1 + ((int)r2 - (int)r1) * t);
    uint8_t g = (uint8_t)((int)g1 + ((int)g2 - (int)g1) * t);
    uint8_t b = (uint8_t)((int)b1 + ((int)b2 - (int)b1) * t);
    return strip1.Color(r, g, b);
}
// Цвет для импульса/волны: из диапазона (разные цвета) или один
static inline uint32_t getCustomPulseColor() {
    if (!useCustomColor) return Wheel((int)random(256));
    if (useColorRange) return lerpColor(customColor, customColorTo, (float)random(256) / 255.0f);
    return customColor;
}
// Оптимизированная функция для вычисления интенсивности (замена exp/pow)
// Используем квадратичную аппроксимацию вместо exp(-0.5 * pow(x, 2))
inline float fastIntensity(float distance, float width) {
    float ratio = distance / (width / 3.0f);
    if (ratio >= 1.0f) return 0.0f;
    // Квадратичная аппроксимация: 1 - ratio^2 вместо exp(-0.5 * ratio^2)
    float intensity = 1.0f - ratio * ratio;
    return intensity > 0.0f ? intensity : 0.0f;
}
// Lookup table для sin (256 значений для периода 0-2π)
const uint8_t sinTable256[256] PROGMEM = {
    128, 131, 134, 137, 140, 143, 146, 149, 152, 155, 158, 162, 165, 167, 170, 173,
    176, 179, 182, 185, 188, 190, 193, 196, 198, 201, 203, 206, 208, 211, 213, 215,
    218, 220, 222, 224, 226, 228, 230, 232, 234, 235, 237, 238, 240, 241, 243, 244,
    245, 246, 247, 248, 249, 250, 251, 251, 252, 252, 253, 253, 253, 254, 254, 254,
    254, 254, 254, 254, 253, 253, 253, 252, 252, 251, 251, 250, 249, 248, 247, 246,
    245, 244, 243, 241, 240, 238, 237, 235, 234, 232, 230, 228, 226, 224, 222, 220,
    218, 215, 213, 211, 208, 206, 203, 201, 198, 196, 193, 190, 188, 185, 182, 179,
    176, 173, 170, 167, 165, 162, 158, 155, 152, 149, 146, 143, 140, 137, 134, 131,
    128, 124, 121, 118, 115, 112, 109, 106, 103, 100, 97, 93, 90, 88, 85, 82,
    79, 76, 73, 70, 67, 65, 62, 59, 57, 54, 52, 49, 47, 44, 42, 40,
    37, 35, 33, 31, 29, 27, 25, 23, 21, 20, 18, 17, 15, 14, 12, 11,
    10, 9, 8, 7, 6, 5, 4, 4, 3, 3, 2, 2, 2, 1, 1, 1,
    1, 1, 1, 1, 2, 2, 2, 3, 3, 4, 4, 5, 6, 7, 8, 9,
    10, 11, 12, 14, 15, 17, 18, 20, 21, 23, 25, 27, 29, 31, 33, 35,
    37, 40, 42, 44, 47, 49, 52, 54, 57, 59, 62, 65, 67, 70, 73, 76,
    79, 82, 85, 88, 90, 93, 97, 100, 103, 106, 109, 112, 115, 118, 121, 124
};
// Быстрая функция sin (0-255 соответствует 0-2π)
inline float fastSin(float angle) {
    // Нормализуем угол к 0-2π
    while (angle < 0) angle += 6.28318530718f;
    while (angle >= 6.28318530718f) angle -= 6.28318530718f;
   
    // Преобразуем в индекс таблицы (0-255)
    int index = (int)(angle * 40.743665f) & 255; // 255 / 2π ≈ 40.743665
    return (pgm_read_byte(&sinTable256[index]) - 128) / 128.0f;
}
// Функция для отрисовки волны (без вызова show) - оптимизирована
void renderWave(int stripIndex, float position, int width, uint8_t hueShift) {
    Adafruit_NeoPixel *strip = (stripIndex == 0) ? &strip1 : &strip2;
    int numLeds = (stripIndex == 0) ? NUM_LEDS_1 : NUM_LEDS_2;
    for (int i = 0; i < numLeds; i++) {
        float distance = fabs(i - position);
        if (distance < width) {
            float intensity = fastIntensity(distance, width);
            uint32_t waveColor;
            if (useCustomColor) {
                waveColor = useColorRange ? lerpColor(customColor, customColorTo, (float)hueShift / 255.0f) : customColor;
            } else {
                waveColor = Wheel((hueShift + (i * 255 / numLeds) + (int)position) & 255);
                if (stripIndex == 1) {
                    waveColor = Wheel((hueShift + ((numLeds - i) * 255 / numLeds) + (int)position) & 255);
                }
            }
            uint8_t r = (uint8_t)(waveColor >> 16) * intensity;
            uint8_t g = (uint8_t)(waveColor >> 8) * intensity;
            uint8_t b = (uint8_t)waveColor * intensity;
            strip->setPixelColor(i, strip->Color(r, g, b));
        } else {
            strip->setPixelColor(i, 0);
        }
    }
}
// Функция для запуска волны
void startWave(int stripIndex, int width, uint32_t color = 0, bool isStartup = false) {
    static float wavePosition[2] = {0, 0};
    static uint8_t randomHueShift[2] = {0, 0};
    uint32_t now = millis();
    static uint32_t lastUpdateTime[2] = {0, 0};
    if (isStartup || wavePosition[stripIndex] == 0) {
        randomHueShift[stripIndex] = random(256);
    }
    float pixelsPerMs = isStartup ? (float)START_WAVE_SPEED / 1000.0f : (float)WAVE_SPEED / 1000.0f;
    wavePosition[stripIndex] += pixelsPerMs * (now - lastUpdateTime[stripIndex]);
    lastUpdateTime[stripIndex] = now;
    if (wavePosition[stripIndex] > (stripIndex == 0 ? NUM_LEDS_1 : NUM_LEDS_2) + width) {
        if (isStartup) return;
        wavePosition[stripIndex] = 0;
    }
    Adafruit_NeoPixel *strip = (stripIndex == 0) ? &strip1 : &strip2;
    int numLeds = (stripIndex == 0) ? NUM_LEDS_1 : NUM_LEDS_2;
    for (int i = 0; i < numLeds; i++) {
        float distance = fabs(i - wavePosition[stripIndex]);
        if (distance < width) {
            float intensity = fastIntensity(distance, width);
            uint32_t waveColor;
            if (color) {
                waveColor = color;
            } else if (useCustomColor) {
                waveColor = useColorRange ? lerpColor(customColor, customColorTo, (float)(randomHueShift[stripIndex]) / 255.0f) : customColor;
            } else {
                waveColor = Wheel((randomHueShift[stripIndex] + (i * 255 / numLeds) + (int)wavePosition[stripIndex]) & 255);
                if (stripIndex == 1) {
                    waveColor = Wheel((randomHueShift[stripIndex] + ((numLeds - i) * 255 / numLeds) + (int)wavePosition[stripIndex]) & 255);
                }
            }
            uint8_t r = (uint8_t)(waveColor >> 16) * intensity;
            uint8_t g = (uint8_t)(waveColor >> 8) * intensity;
            uint8_t b = (uint8_t)waveColor * intensity;
            strip->setPixelColor(i, strip->Color(r, g, b));
        } else {
            strip->setPixelColor(i, 0);
        }
    }
    needsUpdate = true;
}
// Функция для режима "импульс всей лентой" (без show)
void pulse(uint32_t color, bool on) {
    if (on) {
        strip1.fill(color);
        strip2.fill(color);
    } else {
        strip1.clear();
        strip2.clear();
    }
    needsUpdate = true;
}
// Функция для режима "стробоскоп" (без show и delay)
void strobe(uint32_t color) {
    static bool strobeState = false;
    static uint32_t lastStrobeTime = 0;
    uint32_t now = millis();
   
    if (now - lastStrobeTime > 30) {
        lastStrobeTime = now;
        strobeState = !strobeState;
    }
   
    if (strobeState) {
        strip1.fill(color);
        strip2.fill(color);
    } else {
        strip1.clear();
        strip2.clear();
    }
    needsUpdate = true;
}
// Функция для режима "циклическая смена цветов" (без show)
void colorCycle() {
    static uint8_t hue = 0;
    static uint32_t lastUpdateTime = 0;
    uint32_t now = millis();
    if (now - lastUpdateTime > 50) {
        lastUpdateTime = now;
        if (!useCustomColor) {
            hue++;
        }
        uint32_t color = useCustomColor ? customColor : Wheel(hue);
        strip1.fill(color);
        strip2.fill(color);
        needsUpdate = true;
    }
}
// Функция для "дыхания" радугой (без show)
void breatheRainbow() {
    static uint8_t hue = 0;
    static uint8_t brightness = 0;
    static bool increasing = true;
    static uint32_t lastUpdateTime = 0;
    uint32_t now = millis();
    if (now - lastUpdateTime > 10) {
        lastUpdateTime = now;
        if (!useCustomColor) {
            hue += 3;
        }
        if (increasing) {
            brightness += 5;
            if (brightness >= 255) {
                brightness = 255;
                increasing = false;
            }
        } else {
            brightness -= 5;
            if (brightness <= 0) {
                brightness = 0;
                increasing = true;
            }
        }
        uint32_t color = useCustomColor ? customColor : Wheel(hue);
        strip1.fill(color);
        strip2.fill(color);
        uint8_t effectiveBrightness = (brightness * BRIGHTNESS) / 255;
        strip1.setBrightness(effectiveBrightness);
        strip2.setBrightness(effectiveBrightness);
        needsUpdate = true;
    }
}
// Функция для режима северного сияния (замедленная под 41 LED)
void auroraMode() {
    static float time = 0;
    static float layerOffset[AURORA_LAYERS] = {0, 0, 0};
    static float layerSpeed[AURORA_LAYERS] = {0.004f, 0.0033f, 0.0053f};
    static float layerHue[AURORA_LAYERS] = {0, 20, 40}; // для Wheel: красный-жёлтый диапазон по умолчанию
   
    time += 0.002f * auroraSpeed;
   
    for (int i = 0; i < AURORA_LAYERS; i++) {
        layerOffset[i] += layerSpeed[i] * auroraSpeed;
        if (layerOffset[i] > 1.0f) layerOffset[i] -= 1.0f;
    }
   
    static uint32_t lastTwinkle = 0;
    if (millis() - lastTwinkle > 5200) {
        lastTwinkle = millis();
        if (!useCustomColor) {
            for (int i = 0; i < AURORA_LAYERS; i++) {
                layerHue[i] = AURORA_BASE_HUE + random(-30, 50);
                if (layerHue[i] > 255) layerHue[i] -= 255;
                if (layerHue[i] < 0) layerHue[i] += 255;
            }
        }
    }
   
    strip1.clear();
    strip2.clear();
   
    uint8_t cr = (uint8_t)(customColor >> 16);
    uint8_t cg = (uint8_t)(customColor >> 8);
    uint8_t cb = (uint8_t)customColor;
   
    for (int i = 0; i < NUM_LEDS_1; i++) {
        float pos = (float)i / NUM_LEDS_1;
        uint32_t finalColor = 0;
        for (int layer = 0; layer < AURORA_LAYERS; layer++) {
            float wave = fastSin((pos + layerOffset[layer]) * 6.28318530718f + time) * 0.5 + 0.5;
            float brightness = wave * (1.0 - layer * 0.2);
            brightness = brightness * sqrt(brightness);
            float twinkle = fastSin(time * 1.33f + layer * 1.0f) * 0.1f + 0.9f;
            brightness *= twinkle;
            uint8_t r, g, b;
            if (useCustomColor) {
                uint32_t layerColor = useColorRange ? lerpColor(customColor, customColorTo, (float)layer / (float)(AURORA_LAYERS - 1)) : customColor;
                uint8_t lr = (uint8_t)(layerColor >> 16), lg = (uint8_t)(layerColor >> 8), lb = (uint8_t)layerColor;
                float k = 0.85f + layer * 0.08f;
                r = (uint8_t)min(255, (int)(lr * brightness * k));
                g = (uint8_t)min(255, (int)(lg * brightness * k));
                b = (uint8_t)min(255, (int)(lb * brightness * k));
            } else {
                uint32_t layerColor = Wheel((uint8_t)(layerHue[layer] + pos * 10 + time * 1.33f));
                r = (uint8_t)(layerColor >> 16);
                g = (uint8_t)(layerColor >> 8);
                b = (uint8_t)layerColor;
                r = (uint8_t)min(255, (int)(r * brightness));
                g = (uint8_t)min(255, (int)(g * brightness));
                b = (uint8_t)min(255, (int)(b * brightness));
            }
            if (finalColor == 0) {
                finalColor = strip1.Color(r, g, b);
            } else {
                uint8_t fr = (uint8_t)(finalColor >> 16);
                uint8_t fg = (uint8_t)(finalColor >> 8);
                uint8_t fb = (uint8_t)finalColor;
                fr = (uint8_t)min(255, (int)(fr + r));
                fg = (uint8_t)min(255, (int)(fg + g));
                fb = (uint8_t)min(255, (int)(fb + b));
                finalColor = strip1.Color(fr, fg, fb);
            }
        }
        strip1.setPixelColor(i, finalColor);
    }
   
    for (int i = 0; i < NUM_LEDS_2; i++) {
        float pos = (float)(NUM_LEDS_2 - i) / NUM_LEDS_2;
        uint32_t finalColor = 0;
        for (int layer = 0; layer < AURORA_LAYERS; layer++) {
            float wave = fastSin((pos + layerOffset[layer]) * 6.28318530718f + time) * 0.5 + 0.5;
            float brightness = wave * (1.0 - layer * 0.2);
            brightness = brightness * sqrt(brightness);
            float twinkle = fastSin(time * 1.33f + layer * 1.0f) * 0.1f + 0.9f;
            brightness *= twinkle;
            uint8_t r, g, b;
            if (useCustomColor) {
                uint32_t layerColor = useColorRange ? lerpColor(customColor, customColorTo, (float)layer / (float)(AURORA_LAYERS - 1)) : customColor;
                uint8_t lr = (uint8_t)(layerColor >> 16), lg = (uint8_t)(layerColor >> 8), lb = (uint8_t)layerColor;
                float k = 0.85f + layer * 0.08f;
                r = (uint8_t)min(255, (int)(lr * brightness * k));
                g = (uint8_t)min(255, (int)(lg * brightness * k));
                b = (uint8_t)min(255, (int)(lb * brightness * k));
            } else {
                uint32_t layerColor = Wheel((uint8_t)(layerHue[layer] + pos * 10 + time * 1.33f));
                r = (uint8_t)(layerColor >> 16);
                g = (uint8_t)(layerColor >> 8);
                b = (uint8_t)layerColor;
                r = (uint8_t)min(255, (int)(r * brightness));
                g = (uint8_t)min(255, (int)(g * brightness));
                b = (uint8_t)min(255, (int)(b * brightness));
            }
            if (finalColor == 0) {
                finalColor = strip2.Color(r, g, b);
            } else {
                uint8_t fr = (uint8_t)(finalColor >> 16);
                uint8_t fg = (uint8_t)(finalColor >> 8);
                uint8_t fb = (uint8_t)finalColor;
                fr = (uint8_t)min(255, (int)(fr + r));
                fg = (uint8_t)min(255, (int)(fg + g));
                fb = (uint8_t)min(255, (int)(fb + b));
                finalColor = strip2.Color(fr, fg, fb);
            }
        }
        strip2.setPixelColor(i, finalColor);
    }
   
    needsUpdate = true;
}
// Функция стартовой волны (упрощена, без delay)
void startupWave() {
    // Просто очищаем ленты при старте
    strip1.clear();
    strip2.clear();
    needsUpdate = true;
}
// Функция для индикации номера режима (без delay)
void showModeIndicator() {
    static uint32_t indicatorStartTime = 0;
    static bool indicatorShown = false;
    uint32_t now = millis();
   
    if (!indicatorShown) {
        indicatorStartTime = now;
        indicatorShown = true;
        strip1.clear();
        strip2.clear();
        for (int i = 0; i < (int)currentMode + 1 && i < NUM_LEDS_1; i++) {
            strip1.setPixelColor(i, strip1.Color(255, 255, 255));
        }
        for (int i = 0; i < (int)currentMode + 1 && i < NUM_LEDS_2; i++) {
            strip2.setPixelColor(i, strip2.Color(255, 255, 255));
        }
        needsUpdate = true;
    } else if (now - indicatorStartTime > 1000) {
        strip1.clear();
        strip2.clear();
        needsUpdate = true;
    }
}
// Функция переключения режимов (кнопка на устройстве)
void switchMode() {
    currentMode = (Mode)((currentMode + 1) % NUM_MODES);
    strip1.setBrightness(BRIGHTNESS);
    strip2.setBrightness(BRIGHTNESS);
    showModeIndicator();
    strip1.clear();
    strip2.clear();
    for (int s = 0; s < 2; s++)
        for (int w = 0; w < 4; w++)
            runningWaveActive[s][w] = false;
    needsUpdate = true;
}
// Функция для переключения режима в AUTO_MODE
void autoSwitchMode() {
    internalMode = (Mode)(random(MIC_RAINBOW_WAVE, MIC_WAVE_AND_PULSE + 1)); // Только микрофонные режимы
    autoSwitchInterval = random(10000, 40000); // 10-40 секунд
    lastAutoSwitchTime = millis();
}
// Функция для вычисления BPM
// Исправленная функция calculateBPM - принимает время предыдущего удара
void calculateBPM(uint32_t now, uint32_t previousBeatTime) {
    if (previousBeatTime != 0 && (now - previousBeatTime > 100)) { // Минимальный интервал 100 мс
        uint32_t interval = now - previousBeatTime;
        beatTimes[beatIndex] = interval;
        beatIndex = (beatIndex + 1) % BPM_SAMPLES;
        float totalInterval = 0;
        int validSamples = 0;
        for (int i = 0; i < BPM_SAMPLES; i++) {
            if (beatTimes[i] != 0) { // Учитываем только ненулевые значения
                totalInterval += beatTimes[i];
                validSamples++;
            }
        }
        if (validSamples > 0) {
            averageBPM = 60000.0 / (totalInterval / validSamples);
        } else {
            averageBPM = 0; // Если нет валидных данных, BPM = 0
        }
    }
}
void setup() {
    pinMode(MIC_DIGITAL_PIN, INPUT);
    pinMode(BUTTON_PIN, INPUT_PULLUP);
    strip1.begin();
    strip2.begin();
    strip1.setBrightness(BRIGHTNESS);
    strip2.setBrightness(BRIGHTNESS);
    strip1.show();
    strip2.show();
    // Инициализация BLE
    BLEDevice::init(BLE_DEVICE_NAME);
    pServer = BLEDevice::createServer();
    pServer->setCallbacks(new MyServerCallbacks());
    BLEService *pService = pServer->createService(SERVICE_UUID);
    // Характеристика для режима
    pCharacteristicMode = pService->createCharacteristic(
        CHARACTERISTIC_UUID_MODE,
        BLECharacteristic::PROPERTY_READ |
        BLECharacteristic::PROPERTY_WRITE |
        BLECharacteristic::PROPERTY_NOTIFY
    );
    pCharacteristicMode->setCallbacks(new MyCallbacks());
    pCharacteristicMode->addDescriptor(new BLE2902());
    // Характеристика для цвета
    pCharacteristicColor = pService->createCharacteristic(
        CHARACTERISTIC_UUID_COLOR,
        BLECharacteristic::PROPERTY_READ |
        BLECharacteristic::PROPERTY_WRITE |
        BLECharacteristic::PROPERTY_NOTIFY
    );
    pCharacteristicColor->setCallbacks(new MyCallbacks());
    pCharacteristicColor->addDescriptor(new BLE2902());
    // Характеристика для скорости
    pCharacteristicSpeed = pService->createCharacteristic(
        CHARACTERISTIC_UUID_SPEED,
        BLECharacteristic::PROPERTY_READ |
        BLECharacteristic::PROPERTY_WRITE |
        BLECharacteristic::PROPERTY_NOTIFY
    );
    pCharacteristicSpeed->setCallbacks(new MyCallbacks());
    pCharacteristicSpeed->addDescriptor(new BLE2902());
    // Характеристика для яркости
    pCharacteristicBrightness = pService->createCharacteristic(
        CHARACTERISTIC_UUID_BRIGHTNESS,
        BLECharacteristic::PROPERTY_READ |
        BLECharacteristic::PROPERTY_WRITE |
        BLECharacteristic::PROPERTY_NOTIFY
    );
    pCharacteristicBrightness->setCallbacks(new MyCallbacks());
    pCharacteristicBrightness->addDescriptor(new BLE2902());
    pService->start();
    BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
    pAdvertising->addServiceUUID(SERVICE_UUID);
    pAdvertising->setScanResponse(true);
    pAdvertising->setMinPreferred(0x06);
    pAdvertising->setMaxPreferred(0x12);
    BLEDevice::startAdvertising();
    startupWave(); // Стартовая анимация при включении
    showModeIndicator(); // Индикация текущего режима при старте
}
void loop() {
    static uint32_t lastBeatTime = 0;
    static uint32_t lastButtonPressTime = 0;
    uint32_t now = millis();
    // Обработка кнопки
    if (digitalRead(BUTTON_PIN) == LOW && (now - lastButtonPressTime > BUTTON_DEBOUNCE_DELAY)) {
        lastButtonPressTime = now;
        switchMode();
    }
    // Обработка микрофона
    if (digitalRead(MIC_DIGITAL_PIN) == LOW && (now - lastBeatTime > DEBOUNCE_DELAY)) {
        // Сохраняем предыдущее время удара перед обновлением
        uint32_t previousBeatTime = lastBeatTime;
        lastBeatTime = now;
       
        // Передаем предыдущее время удара для правильного расчета интервала
        calculateBPM(now, previousBeatTime);
        // Вычисление BPM для BPM_MODE
        if (currentMode == BPM_MODE) {
            Mode previousInternalMode = internalMode;
            if (averageBPM < 123 && averageBPM > 0) { // Учитываем только положительный BPM
                internalMode = MIC_RAINBOW_RUNNING;
            } else {
                internalMode = MIC_RAINBOW_PULSE;
            }
            if (previousInternalMode == MIC_RAINBOW_RUNNING && internalMode == MIC_RAINBOW_PULSE) {
                strip1.clear();
                strip2.clear();
                // Сбрасываем волны
                for (int stripIndex = 0; stripIndex < 2; stripIndex++) {
                    for (int wave = 0; wave < MAX_WAVES; wave++) {
                        runningWaveActive[stripIndex][wave] = false;
                    }
                }
                needsUpdate = true;
            }
        }
        // Обработка удара в зависимости от режима
        switch (currentMode) {
            case MIC_RAINBOW_WAVE:
                startWave(random(0, 2), WAVE_WIDTH);
                break;
            case MIC_RAINBOW_PULSE:
                {
                    uint32_t pcolor = getCustomPulseColor();
                    static uint32_t pulseStartTime = 0;
                    static bool pulseActive = false;
                    if (!pulseActive) {
                        pulseStartTime = now;
                        pulseActive = true;
                        pulse(pcolor, true);
                    } else if (now - pulseStartTime > 10) {
                        pulseActive = false;
                        pulse(0, false);
                    }
                }
                break;
            case MIC_RAINBOW_RUNNING:
                for (int stripIndex = 0; stripIndex < 2; stripIndex++) {
                    for (int wave = 0; wave < MAX_WAVES; wave++) {
                        if (!runningWaveActive[stripIndex][wave]) {
                            runningWaveActive[stripIndex][wave] = true;
                            runningWavePosition[stripIndex][wave] = 0.0f;
                            runningLastUpdateTime[stripIndex][wave] = now;
                            runningWaveHueShift[stripIndex][wave] = random(256);
                            break;
                        }
                    }
                }
                break;
            case MIC_STROBE_WHITE:
                {
                    uint32_t scolor = useCustomColor ? (useColorRange ? lerpColor(customColor, customColorTo, (float)random(256) / 255.0f) : customColor) : strip1.Color(255, 255, 255);
                    strobe(scolor);
                }
                break;
            case MIC_WAVE_AND_PULSE:
                for (int stripIndex = 0; stripIndex < 2; stripIndex++) {
                    for (int wave = 0; wave < MAX_WAVES; wave++) {
                        if (!runningWaveActive[stripIndex][wave]) {
                            runningWaveActive[stripIndex][wave] = true;
                            runningWavePosition[stripIndex][wave] = 0.0f;
                            runningLastUpdateTime[stripIndex][wave] = now;
                            runningWaveHueShift[stripIndex][wave] = random(256);
                            break;
                        }
                    }
                }
                {
                    uint32_t pcolor = getCustomPulseColor();
                    static uint32_t pulseStartTime = 0;
                    static bool pulseActive = false;
                    if (!pulseActive) {
                        pulseStartTime = now;
                        pulseActive = true;
                        pulse(pcolor, true);
                    } else if (now - pulseStartTime > 50) {
                        pulseActive = false;
                        pulse(0, false);
                    }
                }
                break;
            case AUTO_MODE:
                switch (internalMode) {
                    case MIC_RAINBOW_WAVE:
                        startWave(random(0, 2), WAVE_WIDTH);
                        break;
                    case MIC_RAINBOW_PULSE:
                        {
                            uint32_t pcolor = getCustomPulseColor();
                            static uint32_t pulseStartTime = 0;
                            static bool pulseActive = false;
                            if (!pulseActive) {
                                pulseStartTime = now;
                                pulseActive = true;
                                pulse(pcolor, true);
                            } else if (now - pulseStartTime > 10) {
                                pulseActive = false;
                                pulse(0, false);
                            }
                        }
                        break;
                    case MIC_RAINBOW_RUNNING:
                        for (int stripIndex = 0; stripIndex < 2; stripIndex++) {
                            for (int wave = 0; wave < MAX_WAVES; wave++) {
                                if (!runningWaveActive[stripIndex][wave]) {
                                    runningWaveActive[stripIndex][wave] = true;
                                    runningWavePosition[stripIndex][wave] = 0.0f;
                                    runningLastUpdateTime[stripIndex][wave] = now;
                                    runningWaveHueShift[stripIndex][wave] = random(256);
                                    break;
                                }
                            }
                        }
                        break;
                    case MIC_STROBE_WHITE:
                        {
                            uint32_t scolor = useCustomColor ? (useColorRange ? lerpColor(customColor, customColorTo, (float)random(256) / 255.0f) : customColor) : strip1.Color(255, 255, 255);
                            strobe(scolor);
                        }
                        break;
                    case MIC_WAVE_AND_PULSE:
                        for (int stripIndex = 0; stripIndex < 2; stripIndex++) {
                            for (int wave = 0; wave < MAX_WAVES; wave++) {
                                if (!runningWaveActive[stripIndex][wave]) {
                                    runningWaveActive[stripIndex][wave] = true;
                                    runningWavePosition[stripIndex][wave] = 0.0f;
                                    runningLastUpdateTime[stripIndex][wave] = now;
                                    runningWaveHueShift[stripIndex][wave] = random(256);
                                    break;
                                }
                            }
                        }
                        {
                            uint32_t pcolor = getCustomPulseColor();
                            static uint32_t pulseStartTime = 0;
                            static bool pulseActive = false;
                            if (!pulseActive) {
                                pulseStartTime = now;
                                pulseActive = true;
                                pulse(pcolor, true);
                            } else if (now - pulseStartTime > 50) {
                                pulseActive = false;
                                pulse(0, false);
                            }
                        }
                        break;
                }
                break;
            case BPM_MODE:
                switch (internalMode) {
                    case MIC_RAINBOW_RUNNING:
                        for (int stripIndex = 0; stripIndex < 2; stripIndex++) {
                            for (int wave = 0; wave < MAX_WAVES; wave++) {
                                if (!runningWaveActive[stripIndex][wave]) {
                                    runningWaveActive[stripIndex][wave] = true;
                                    runningWavePosition[stripIndex][wave] = 0.0f;
                                    runningLastUpdateTime[stripIndex][wave] = now;
                                    runningWaveHueShift[stripIndex][wave] = random(256);
                                    break;
                                }
                            }
                        }
                        break;
                    case MIC_RAINBOW_PULSE:
                        {
                            uint32_t pcolor = getCustomPulseColor();
                            static uint32_t pulseStartTime = 0;
                            static bool pulseActive = false;
                            if (!pulseActive) {
                                pulseStartTime = now;
                                pulseActive = true;
                                pulse(pcolor, true);
                            } else if (now - pulseStartTime > 10) {
                                pulseActive = false;
                                pulse(0, false);
                            }
                        }
                        break;
                }
                break;
        }
    }
    // Обновление волн для MIC_RAINBOW_RUNNING, MIC_WAVE_AND_PULSE и других режимов
    if (currentMode == MIC_RAINBOW_RUNNING || currentMode == MIC_WAVE_AND_PULSE ||
        (currentMode == AUTO_MODE && internalMode == MIC_RAINBOW_RUNNING) ||
        (currentMode == AUTO_MODE && internalMode == MIC_WAVE_AND_PULSE) ||
        (currentMode == BPM_MODE && internalMode == MIC_RAINBOW_RUNNING)) {
        int maxStrips = 2;
        // Очищаем ленты
        strip1.clear();
        strip2.clear();
        // Обрабатываем все волны
        for (int stripIndex = 0; stripIndex < maxStrips; stripIndex++) {
            for (int wave = 0; wave < MAX_WAVES; wave++) {
                if (runningWaveActive[stripIndex][wave]) {
                    uint32_t delta = now - runningLastUpdateTime[stripIndex][wave];
                    runningLastUpdateTime[stripIndex][wave] = now;
                    float speedMul = (currentMode == BPM_MODE) ? 0.35f : 1.0f;
                    runningWavePosition[stripIndex][wave] += delta * ((float)WAVE_SPEED / 1000.0f) * speedMul;
                    int numLeds = (stripIndex == 0) ? NUM_LEDS_1 : NUM_LEDS_2;
                    if (runningWavePosition[stripIndex][wave] > numLeds + WAVE_WIDTH) {
                        runningWaveActive[stripIndex][wave] = false;
                    } else {
                        renderWave(stripIndex, runningWavePosition[stripIndex][wave], WAVE_WIDTH, runningWaveHueShift[stripIndex][wave]);
                    }
                }
            }
        }
        // Помечаем для обновления
        needsUpdate = true;
    }
    // Постоянные режимы
    switch (currentMode) {
        case AURORA_MODE:
            auroraMode();
            break;
        case CONST_COLOR_CYCLE:
            colorCycle();
            break;
        case CONST_RAINBOW_BREATHE:
            breatheRainbow();
            break;
        case AUTO_MODE:
            if (now - lastAutoSwitchTime > autoSwitchInterval) {
                autoSwitchMode();
            }
            if (internalMode == CONST_COLOR_CYCLE) {
                colorCycle();
            } else if (internalMode == CONST_RAINBOW_BREATHE) {
                breatheRainbow();
            }
            break;
    }
    // Обработка BLE подключения/отключения (без delay)
    static uint32_t lastBLEAdvertiseTime = 0;
    if (!deviceConnected && oldDeviceConnected) {
        if (now - lastBLEAdvertiseTime > 500) {
            lastBLEAdvertiseTime = now;
            pServer->startAdvertising();
        }
        oldDeviceConnected = deviceConnected;
    }
    if (deviceConnected && !oldDeviceConnected) {
        oldDeviceConnected = deviceConnected;
    }
    // Централизованное обновление лент (вызывается только один раз за цикл)
    if (needsUpdate) {
        strip1.show();
        strip2.show();
        needsUpdate = false;
    }
   
    // Обновление индикатора режима (только один раз при старте)
    static bool modeIndicatorShown = false;
    if (!modeIndicatorShown) {
        showModeIndicator();
        if (now > 2000) { // После 2 секунд считаем, что индикатор показан
            modeIndicatorShown = true;
        }
    }
}