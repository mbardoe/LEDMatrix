
#include <Adafruit_GFX.h>
#include <Adafruit_HT1632.h>
#include <SoftwareSerial.h>

#define DATA 2
#define WR   3
#define CS   4

#define SCREEN_INTERVAL 30000UL

Adafruit_HT1632LEDMatrix matrix(DATA, WR, CS);
SoftwareSerial picoSerial(8, 9);

int temperature = -999;
int humidity = -1;

int hour = -1;
int minute = 0;
int month = 0;
int day = 0;

bool weatherScreen = true;
bool needsRefresh = true;

unsigned long lastSwitch = 0;

char inputBuffer[64];
int inputIndex = 0;

// Compact 3x5 digit font
const byte digits[10][5] = {
    {7, 5, 5, 5, 7}, // 0
    {2, 6, 2, 2, 7}, // 1
    {7, 1, 7, 4, 7}, // 2
    {7, 1, 7, 1, 7}, // 3
    {5, 5, 7, 1, 1}, // 4
    {7, 4, 7, 1, 7}, // 5
    {7, 4, 7, 5, 7}, // 6
    {7, 1, 1, 1, 1}, // 7
    {7, 5, 7, 5, 7}, // 8
    {7, 5, 7, 1, 7}  // 9
};

void drawSmallChar(char c, int x, int y) {
    byte rows[5];

    if (c >= '0' && c <= '9') {
        for (int r = 0; r < 5; r++) {
            rows[r] = digits[c - '0'][r];
        }
    } else if (c == 'A') {
        byte pattern[] = {2, 5, 7, 5, 5};
        memcpy(rows, pattern, 5);
    } else if (c == 'P') {
        byte pattern[] = {6, 5, 6, 4, 4};
        memcpy(rows, pattern, 5);
    } else if (c == 'M') {
        byte pattern[] = {5, 7, 7, 5, 5};
        memcpy(rows, pattern, 5);
    } else if (c == '/') {
        byte pattern[] = {1, 1, 2, 4, 4};
        memcpy(rows, pattern, 5);
    } else {
        return;
    }

    for (int r = 0; r < 5; r++) {
        for (int col = 0; col < 3; col++) {
            if (rows[r] & (1 << (2 - col))) {
                matrix.drawPixel(x + col, y + r, 1);
            }
        }
    }
}

void drawSmallText(const char* text, int x, int y) {
    while (*text) {
        drawSmallChar(*text, x, y);
        x += 4;
        text++;
    }
}

void drawCenteredText(const char* text, int y) {
    int width = strlen(text) * 6 - 1;

    matrix.setCursor((matrix.width() - width) / 2, y);
    matrix.print(text);
}

void displayWeather() {
    char text[10];

    if (temperature == -999) {
        drawCenteredText("WAIT", 4);
        return;
    }

    snprintf(text, sizeof(text), "%dF", temperature);
    drawCenteredText(text, 0);

    snprintf(text, sizeof(text), "%d%%", humidity);
    drawCenteredText(text, 8);
}

void displayClock() {
    if (hour < 0) {
        drawCenteredText("SYNC", 4);
        return;
    }

    int hour12 = hour % 12;
    if (hour12 == 0) hour12 = 12;

    // Hours
    if (hour12 >= 10) {
        drawSmallChar('0' + hour12 / 10, 0, 1);
    }

    drawSmallChar('0' + hour12 % 10, 4, 1);

    // Colon
    matrix.drawPixel(8, 2, 1);
    matrix.drawPixel(8, 4, 1);

    // Minutes
    drawSmallChar('0' + minute / 10, 9, 1);
    drawSmallChar('0' + minute % 10, 13, 1);

    // AM or PM
    drawSmallChar(hour < 12 ? 'A' : 'P', 17, 1);
    drawSmallChar('M', 21, 1);

    // Date
    char dateText[6];
    snprintf(dateText, sizeof(dateText),
             "%02d/%02d", month, day);

    drawSmallText(dateText, 2, 10);
}

void refreshDisplay() {
    matrix.clearScreen();

    if (weatherScreen) {
        displayWeather();
    } else {
        displayClock();
    }

    matrix.writeScreen();
}

void processMessage(char* message) {
    int h, m, mo, d, t, rh;

    // Expected format:
    // hour,minute,month,day,temp,humidity

    if (sscanf(message, "%d,%d,%d,%d,%d,%d",
               &h, &m, &mo, &d, &t, &rh) == 6) {

        if (h != hour || m != minute ||
            mo != month || d != day ||
            t != temperature || rh != humidity) {
            needsRefresh = true;
        }

        hour = h;
        minute = m;
        month = mo;
        day = d;
        temperature = t;
        humidity = rh;

        Serial.println(message);
    }
}

void readPico() {
    while (picoSerial.available()) {
        char c = picoSerial.read();

        if (c == '\n') {
            inputBuffer[inputIndex] = '\0';
            processMessage(inputBuffer);
            inputIndex = 0;
        } else if (c != '\r') {
            if (inputIndex < sizeof(inputBuffer) - 1) {
                inputBuffer[inputIndex++] = c;
            }
        }
    }
}

void setup() {
    Serial.begin(9600);
    picoSerial.begin(9600);
    digitalWrite(8, LOW);

    matrix.begin(ADA_HT1632_COMMON_16NMOS);
    matrix.setBrightness(1);
    matrix.setTextSize(1);
    matrix.setTextColor(1);
    matrix.setTextWrap(false);

    lastSwitch = millis();
    refreshDisplay();
}

void loop() {
    readPico();

    // Change screens every 30 seconds
    if (millis() - lastSwitch >= SCREEN_INTERVAL) {
        weatherScreen = !weatherScreen;
        lastSwitch = millis();
        needsRefresh = true;
    }

    if (needsRefresh) {
        refreshDisplay();
        needsRefresh = false;
    }
}
