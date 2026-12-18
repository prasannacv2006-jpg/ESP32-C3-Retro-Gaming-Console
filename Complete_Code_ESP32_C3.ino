#include <Arduino.h>
#include "splash.h"
struct SS_Enemy {
  float x, y;
  float speed;
  uint16_t color;
  bool active;
};

struct SS_Bullet {
  float x, y, speed;
  int damage;
  bool active;
};

struct FB_PipePair {
  float x;
  int gapY;
  bool scored;
};

#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <Preferences.h>
#include <string.h>

// ESP32-C3 SuperMini display pins
#define TFT_CS 5
#define TFT_DC 7
#define TFT_RST 10
#define TFT_SCK 4
#define TFT_MOSI 6

Adafruit_ST7789 tft(&SPI, TFT_CS, TFT_DC, TFT_RST);

// Six buttons: each switch connects its GPIO to GND
#define BTN_UP 0
#define BTN_DOWN 1
#define BTN_LEFT 3
#define BTN_RIGHT 2
#define BTN_SELECT 20
#define BTN_BACK 21

const uint8_t buttonPins[6] = {
  BTN_UP, BTN_DOWN, BTN_LEFT, BTN_RIGHT, BTN_SELECT, BTN_BACK
};

enum {
  KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT, KEY_SELECT, KEY_BACK
};

struct ButtonState {
  bool stable, previousReading, pressed;
  unsigned long changedAt;
};

ButtonState buttonState[6];
const unsigned long DEBOUNCE_MS = 35;

// Menu colours
#define BG 0x0009
#define CARD 0x086B
#define CYAN 0x07FF
#define BLUE 0x035F
#define WHITE 0xFFFF
#define GREEN 0x07E0
#define YELLOW 0xFFE0
#define RED 0xF800
#define PURPLE 0xC01F
#define ORANGE 0xFD20

enum ScreenState {
  HOME_SCREEN,
  MAIN_MENU,
  SNAKE_MENU,
  HIGH_SCORE_SCREEN,
  SNAKE_GAME,
  GAME_OVER,

  FLAPPY_MENU,
  FLAPPY_HIGH_SCORE,
  FLAPPY_TITLE,
  FLAPPY_GAME,
  FLAPPY_OVER,

  SPACE_MENU,
  SPACE_HIGH_SCORE,
  SPACE_GAME,
  SPACE_OVER,

  BREAKO_MENU,
  BREAKO_HIGH_SCORE,
  BREAKO_GAME,
  BREAKO_OVER,

  SETTINGS_MENU,
  ABOUT_CONSOLE,
  RESET_CONFIRM
};

ScreenState currentScreen = HOME_SCREEN;

Preferences preferences;

// ================= BATTERY MONITOR =================

// Battery monitoring is temporarily disabled until a verified free ADC pin is assigned.

// Battery percentage (placeholder until battery is connected)
int batteryPercent = 100;

// Battery voltage
float batteryVoltage = 0.0f;

// ================= CONSOLE SETTINGS =================

// Sensitivity: 0 = LOW, 1 = NORMAL, 2 = HIGH
uint8_t settingSensitivity = 1;

// Screen timeout: 0 = OFF, 1 = 1 MIN,
//                  2 = 3 MIN, 3 = 5 MIN
uint8_t settingScreenTimeout = 0;

// Settings menu selection
int settingsSelection = 0;

// Settings menu item count
const int SETTINGS_ITEM_COUNT = 4;

// Display names
const char* sensitivityNames[] = {
  "LOW", "NORMAL", "HIGH"
};

const char* timeoutNames[] = {
  "OFF", "1 MIN", "3 MIN", "5 MIN"
};

// ================= LOAD CONSOLE SETTINGS =================

void loadConsoleSettings() {

  settingSensitivity = preferences.getUChar("sensitivity", 1);
  settingScreenTimeout = preferences.getUChar("timeout", 0);

  // Validate saved values
  if (settingSensitivity > 2) {
    settingSensitivity = 1;
  }

  if (settingScreenTimeout > 3) {
    settingScreenTimeout = 0;
  }
}

// ================= SAVE CONSOLE SETTINGS =================

void saveConsoleSettings() {

  preferences.putUChar("sensitivity", settingSensitivity);
  preferences.putUChar("timeout", settingScreenTimeout);
}



uint32_t highScore = 0;
uint32_t fbBestScore = 0;

int snakeMenuSelection = 0;
int flappyMenuSelection = 0;
int mainMenuSelection = 0;

// ---------------- MAIN MENU GRAPHICS ----------------

void drawStars() {
  randomSeed(42);

  for (int i = 0; i < 75; i++) {
    int x = random(0, 280);
    int y = random(0, 240);

    tft.drawPixel(x, y, (i % 3 == 0) ? CYAN : WHITE);
  }
}

void drawPlanets() {
  tft.fillCircle(5, 190, 18, 0x3018);
  tft.drawCircle(5, 190, 18, BLUE);

  tft.fillCircle(273, 183, 15, 0x401F);
  tft.drawCircle(273, 183, 15, PURPLE);

  tft.fillCircle(140, 270, 75, 0x021F);
  tft.drawCircle(140, 270, 75, CYAN);
}

// ================= BATTERY VOLTAGE READING =================


void drawBattery() {

  

  // Choose percentage colour
  uint16_t batteryColor;

  if (batteryPercent >= 50) {
    batteryColor = GREEN;
  } else if (batteryPercent >= 20) {
    batteryColor = YELLOW;
  } else {
    batteryColor = RED;
  }

  // Display percentage to the left of the battery icon
  tft.fillRect(198, 8, 40, 16, BG);
  tft.setTextSize(2);
  tft.setTextColor(batteryColor, BG);
  tft.setCursor(190, 12);
  tft.print(batteryPercent);
  tft.print("%");

  // Draw battery outline and terminal
  tft.drawRect(242, 9, 27, 15, WHITE);
  tft.fillRect(269, 13, 3, 7, WHITE);

  // Clear battery interior
  tft.fillRect(244, 11, 23, 11, BG);

  // Calculate number of battery bars
  int bars = 0;

  if (batteryPercent > 10) bars = 1;
  if (batteryPercent >= 34) bars = 2;
  if (batteryPercent >= 67) bars = 3;

  // Draw battery bars
  for (int i = 0; i < bars; i++) {
    tft.fillRect(245 + i * 7, 12, 5, 9, batteryColor);
  }
}

void drawHeader() {
  tft.setTextSize(2);
  tft.setTextColor(CYAN);
  tft.setCursor(116, 8);
  tft.print("MENU");

  drawBattery();
}

void drawSnakeIcon(int x, int y) {
  tft.fillCircle(x + 13, y + 27, 8, GREEN);
  tft.fillCircle(x + 23, y + 24, 8, GREEN);
  tft.fillCircle(x + 32, y + 18, 8, GREEN);
  tft.fillCircle(x + 38, y + 10, 9, GREEN);

  tft.fillCircle(x + 15, y + 29, 4, YELLOW);
  tft.fillCircle(x + 24, y + 26, 4, YELLOW);
  tft.fillCircle(x + 32, y + 20, 4, YELLOW);

  tft.fillCircle(x + 43, y + 8, 10, GREEN);
  tft.fillCircle(x + 46, y + 5, 3, WHITE);
  tft.fillCircle(x + 47, y + 5, 1, BG);

  tft.drawLine(x + 43, y + 13, x + 48, y + 13, BG);
  tft.drawLine(x + 52, y + 10, x + 59, y + 13, RED);
  tft.drawLine(x + 59, y + 13, x + 62, y + 10, RED);
  tft.drawLine(x + 59, y + 13, x + 62, y + 16, RED);
}

void drawBird(int x, int y) {
  tft.fillTriangle(x + 12, y + 23, x + 1, y + 16,
                   x + 5, y + 30, YELLOW);

  tft.fillCircle(x + 25, y + 21, 13, 0x05BF);
  tft.fillCircle(x + 19, y + 22, 7, BLUE);
  tft.fillCircle(x + 23, y + 19, 6, 0x04DF);
  tft.fillCircle(x + 33, y + 11, 10, 0x05BF);

  tft.fillCircle(x + 36, y + 7, 4, WHITE);
  tft.fillCircle(x + 37, y + 7, 2, BG);

  tft.fillTriangle(x + 40, y + 12, x + 54, y + 16,
                   x + 40, y + 20, ORANGE);

  tft.drawLine(x + 22, y + 32, x + 19, y + 36, ORANGE);
  tft.drawLine(x + 30, y + 32, x + 28, y + 36, ORANGE);
}

void drawSpaceShip(int x, int y) {
  tft.fillTriangle(x + 27, y + 2, x + 10, y + 35,
                   x + 44, y + 35, YELLOW);

  tft.fillTriangle(x + 27, y + 8, x + 16, y + 31,
                   x + 38, y + 31, CYAN);

  tft.fillRect(x + 23, y + 12, 9, 12, BLUE);
  tft.fillCircle(x + 27, y + 17, 4, CYAN);

  tft.fillTriangle(x + 19, y + 28, x + 14, y + 39,
                   x + 23, y + 32, BLUE);

  tft.fillTriangle(x + 35, y + 28, x + 31, y + 32,
                   x + 40, y + 39, BLUE);
}

void drawBreakout(int x, int y) {
  uint16_t colors[] = {RED, GREEN, BLUE};

  for (int row = 0; row < 3; row++) {
    for (int col = 0; col < 5; col++) {
      tft.fillRect(x + col * 10, y + row * 9,
                   9, 7, colors[row]);
    }
  }

  tft.fillCircle(x + 25, y + 36, 3, WHITE);
  tft.fillRoundRect(x + 8, y + 43, 34, 6, 2, WHITE);
}

void drawCard(int x, int y, const char* name,
              int game, uint16_t border) {

  tft.fillRoundRect(x, y, 128, 74, 8, CARD);
  tft.drawRoundRect(x, y, 128, 74, 8, border);

  if (game == 0) {
    tft.drawRoundRect(x + 3, y + 3, 122, 68, 7, CYAN);
    tft.drawRoundRect(x + 6, y + 6, 116, 62, 7, BLUE);
    drawSnakeIcon(x + 38, y + 5);
  }

  if (game == 1) drawBird(x + 37, y + 5);
  if (game == 2) drawSpaceShip(x + 38, y + 1);
  if (game == 3) drawBreakout(x + 43, y + 3);

  tft.setTextSize(1);
  tft.setTextColor(WHITE);

  int width = strlen(name) * 6;
  tft.setCursor(x + (128 - width) / 2, y + 59);
  tft.print(name);
}

void drawSettings() {
  tft.fillRoundRect(10, 208, 260, 27, 8, 0x0015);
  tft.drawRoundRect(10, 208, 260, 27, 8, BLUE);

  tft.drawFastHLine(20, 222, 42, CYAN);
  tft.drawFastHLine(218, 222, 42, CYAN);

  tft.setTextSize(2);
  tft.setTextColor(YELLOW);
  tft.setCursor(72, 213);
  tft.print("*");

  tft.setCursor(96, 213);
  tft.print("SETTINGS");
}

// ================= SETTINGS MENU SCREEN =================

void drawSettingsMenu() {

  tft.fillScreen(ST77XX_BLACK);

  // Screen title
  tft.setTextColor(ST77XX_CYAN);
  tft.setTextSize(3);
  tft.setCursor(55, 15);
  tft.print("SETTINGS");

  // Settings options
  const char* settingNames[] = {
    "SENSITIVITY",
    "SCREEN TIMEOUT",
    "RESET HIGH SCORES",
    "ABOUT CONSOLE"
  };

  const char* settingValues[] = {
    sensitivityNames[settingSensitivity],
    timeoutNames[settingScreenTimeout],
    "",
    ""
  };

  for (int i = 0; i < SETTINGS_ITEM_COUNT; i++) {

    int y = 65 + (i * 43);

    // Highlight selected setting
    if (i == settingsSelection) {
      tft.fillRoundRect(12, y - 5, 216, 36, 6, ST77XX_BLUE);
      tft.drawRoundRect(12, y - 5, 216, 36, 6, ST77XX_CYAN);
    }

    tft.setTextSize(1);
    tft.setTextColor(ST77XX_WHITE);
    tft.setCursor(20, y + 5);
    tft.print(settingNames[i]);

    tft.setTextColor(ST77XX_YELLOW);
    tft.setCursor(155, y + 5);
    tft.print(settingValues[i]);
  }

  // Footer
  tft.setTextColor(ST77XX_WHITE);
  tft.setTextSize(1);
  tft.setCursor(25, 255);
  tft.print("UP/DOWN: MOVE  BACK: EXIT");
}

// ================= ABOUT CONSOLE SCREEN =================

void drawAboutConsole() {

  tft.fillScreen(ST77XX_BLACK);

  tft.setTextColor(ST77XX_CYAN);
  tft.setTextSize(3);
  tft.setCursor(55, 20);
  tft.print("ABOUT");

  tft.setTextColor(ST77XX_WHITE);
  tft.setTextSize(2);

  tft.setCursor(25, 85);
  tft.print("ESP32 CONSOLE");

  tft.setTextSize(1);

  tft.setCursor(25, 125);
  tft.print("Handheld Gaming Console");

  tft.setCursor(25, 150);
  tft.print("Games: 4");

  tft.setCursor(25, 175);
  tft.print("Display: ST7789");

  tft.setCursor(25, 200);
  tft.print("Controller: ESP32");

  tft.setTextColor(ST77XX_YELLOW);
  tft.setCursor(55, 255);
  tft.print("BACK: RETURN");
}

// ================= RESET HIGH SCORES CONFIRMATION =================

void drawResetConfirmation() {

  tft.fillScreen(ST77XX_BLACK);

  tft.setTextColor(ST77XX_RED);
  tft.setTextSize(2);
  tft.setCursor(25, 45);
  tft.print("RESET SCORES?");

  tft.setTextColor(ST77XX_WHITE);
  tft.setTextSize(1);

  tft.setCursor(35, 105);
  tft.print("This will erase all");

  tft.setCursor(35, 125);
  tft.print("game high scores!");

  tft.setTextColor(ST77XX_YELLOW);
  tft.setCursor(35, 175);
  tft.print("SELECT: CONFIRM");

  tft.setCursor(35, 195);
  tft.print("BACK: CANCEL");
}

void drawMenu() {
  tft.fillScreen(BG);

  drawStars();
  drawPlanets();
  drawHeader();

  drawCard(8, 49, "SNAKE", 0,
           mainMenuSelection == 0 ? YELLOW : CYAN);

  drawCard(144, 49, "FLAPPY BIRD", 1,
           mainMenuSelection == 1 ? YELLOW : BLUE);

  drawCard(8, 128, "SPACE SHOOTER", 2,
           mainMenuSelection == 2 ? YELLOW : CYAN);

  drawCard(144, 128, "BREAKOUT", 3,
           mainMenuSelection == 3 ? YELLOW : PURPLE);

  // SETTINGS - fifth menu option
  drawSettings();

  if (mainMenuSelection == 4) {
    tft.drawRoundRect(
      8, 207, 224, 35, 6, YELLOW
    );
    tft.drawRoundRect(
      9, 208, 222, 33, 5, YELLOW
    );
  }
}

void drawHomeScreen() {
  tft.drawRGBBitmap(0, 0, retroGamesSplash, 280, 240);
}

// ---------------- BUTTONS ----------------

void setupButtons() {
  for (int i = 0; i < 6; i++) {
    pinMode(buttonPins[i], INPUT_PULLUP);

    bool r = digitalRead(buttonPins[i]);
    buttonState[i] = {r, r, false, millis()};
  }
}

void updateButtons() {
  unsigned long now = millis();

  for (int i = 0; i < 6; i++) {
    buttonState[i].pressed = false;

    bool r = digitalRead(buttonPins[i]);

    if (r != buttonState[i].previousReading) {
      buttonState[i].previousReading = r;
      buttonState[i].changedAt = now;
    }

    if (now - buttonState[i].changedAt >= DEBOUNCE_MS &&
        r != buttonState[i].stable) {

      buttonState[i].stable = r;

      if (r == LOW) {
        buttonState[i].pressed = true;
      }
    }
  }
}

bool wasPressed(uint8_t i) {
  return buttonState[i].pressed;
}

// ---------------- SNAKE GAME ----------------

const int CELL = 11;
const int COLS = 23;
const int ROWS = 14;

const int FIELD_X = 13;
const int FIELD_Y = 53;
const int MAX_SNAKE = COLS * ROWS;

int snakeX[MAX_SNAKE];
int snakeY[MAX_SNAKE];

int snakeLength = 4;

int dirX = 1;
int dirY = 0;
int nextDirX = 1;
int nextDirY = 0;

int foodX = 15;
int foodY = 6;

uint32_t snakeScore = 0;

unsigned long lastMove = 0;
unsigned long moveInterval = 150;
bool snakePaused = false;

void drawSnakeGame();

void drawSnakeMenu() {
  tft.fillScreen(BG);
  tft.drawRoundRect(3, 3, 274, 234, 5, CYAN);

  tft.setTextSize(2);
  tft.setTextColor(CYAN);
  tft.setCursor(105, 20);
  tft.print("SNAKE");

  tft.drawFastHLine(20, 49, 240, BLUE);

  uint16_t c0 = snakeMenuSelection == 0 ? CYAN : WHITE;

  tft.fillRoundRect(35, 75, 210, 48, 8, CARD);
  tft.drawRoundRect(35, 75, 210, 48, 8, c0);

  tft.setTextColor(c0);
  tft.setCursor(75, 92);
  tft.print("START GAME");

  uint16_t c1 = snakeMenuSelection == 1 ? CYAN : WHITE;

  tft.fillRoundRect(35, 140, 210, 48, 8, CARD);
  tft.drawRoundRect(35, 140, 210, 48, 8, c1);

  tft.setTextColor(c1);
  tft.setCursor(75, 157);
  tft.print("HIGH SCORE");

  tft.setTextSize(1);
  tft.setTextColor(WHITE);
  tft.setCursor(45, 215);
  tft.print("UP/DOWN: SELECT  START: OK");
}

void drawHighScore() {
  tft.fillScreen(BG);
  tft.drawRoundRect(3, 3, 274, 234, 5, CYAN);

  tft.setTextSize(2);
  tft.setTextColor(CYAN);
  tft.setCursor(73, 35);
  tft.print("HIGH SCORE");

  tft.drawFastHLine(20, 65, 240, BLUE);

  tft.setTextColor(WHITE);
  tft.setCursor(70, 105);
  tft.print("BEST SCORE");

  tft.setTextSize(4);
  tft.setTextColor(YELLOW);
  tft.setCursor(105, 145);
  tft.print(highScore);

  tft.setTextSize(1);
  tft.setTextColor(WHITE);
  tft.setCursor(88, 210);
  tft.print("PRESS BACK TO RETURN");
}

void drawFlappyMenu() {
  tft.fillScreen(BG);
  tft.drawRoundRect(3, 3, 274, 234, 5, CYAN);

  tft.setTextSize(2);
  tft.setTextColor(CYAN);
  tft.setCursor(78, 20);
  tft.print("FLAPPY BIRD");

  tft.drawFastHLine(20, 49, 240, BLUE);

  uint16_t c0 = flappyMenuSelection == 0 ? CYAN : WHITE;

  tft.fillRoundRect(35, 75, 210, 48, 8, CARD);
  tft.drawRoundRect(35, 75, 210, 48, 8, c0);

  tft.setTextColor(c0);
  tft.setCursor(75, 92);
  tft.print("START GAME");

  uint16_t c1 = flappyMenuSelection == 1 ? CYAN : WHITE;

  tft.fillRoundRect(35, 140, 210, 48, 8, CARD);
  tft.drawRoundRect(35, 140, 210, 48, 8, c1);

  tft.setTextColor(c1);
  tft.setCursor(75, 157);
  tft.print("HIGH SCORE");

  tft.setTextSize(1);
  tft.setTextColor(WHITE);
  tft.setCursor(45, 215);
  tft.print("UP/DOWN: SELECT  START: OK");
}

void drawFlappyHighScore() {
  tft.fillScreen(BG);
  tft.drawRoundRect(3, 3, 274, 234, 5, CYAN);

  tft.setTextSize(2);
  tft.setTextColor(CYAN);
  tft.setCursor(48, 35);
  tft.print("FLAPPY SCORE");

  tft.drawFastHLine(20, 65, 240, BLUE);

  tft.setTextColor(WHITE);
  tft.setCursor(70, 105);
  tft.print("BEST SCORE");

  tft.setTextSize(4);
  tft.setTextColor(YELLOW);

  char bestText[12];

  snprintf(bestText, sizeof(bestText), "%lu",
           (unsigned long)fbBestScore);

  int16_t x1, y1;
  uint16_t w, h;

  tft.getTextBounds(bestText, 0, 0, &x1, &y1, &w, &h);
  tft.setCursor((280 - (int)w) / 2, 145);
  tft.print(bestText);

  tft.setTextSize(1);
  tft.setTextColor(WHITE);
  tft.setCursor(88, 210);
  tft.print("PRESS BACK TO RETURN");
}

bool spawnFood() {
  if (snakeLength >= MAX_SNAKE) {
    return false;
  }

  for (int attempt = 0; attempt < 500; attempt++) {
    int x = random(0, COLS);
    int y = random(0, ROWS);

    bool occupied = false;

    for (int i = 0; i < snakeLength; i++) {
      if (snakeX[i] == x && snakeY[i] == y) {
        occupied = true;
        break;
      }
    }

    if (!occupied) {
      foodX = x;
      foodY = y;
      return true;
    }
  }

  return false;
}

void startSnakeGame() {
  snakePaused = false;
  snakeLength = 4;

  for (int i = 0; i < snakeLength; i++) {
    snakeX[i] = 10 - i;
    snakeY[i] = 6;
  }

  dirX = 1;
  dirY = 0;
  nextDirX = 1;
  nextDirY = 0;

  snakeScore = 0;
  moveInterval =
    settingSensitivity == 0 ? 180 :
    settingSensitivity == 1 ? 150 : 120;

  spawnFood();

  lastMove = millis();
  currentScreen = SNAKE_GAME;

    // Clear the previous screen only when starting Snake.
  tft.fillScreen(BG);
  drawSnakeGame();
}

void drawSnakeGame() {
   // Clear only the Snake playfield, not the entire display.
  tft.fillRect(10, 50, 259, 160, BG);

  // Clear the score area before drawing the updated score.
  tft.fillRect(190, 8, 80, 25, BG);

  tft.setTextSize(2);
  tft.setTextColor(CYAN);
  tft.setCursor(12, 12);
  tft.print("SNAKE");

  char scoreText[18];

  snprintf(scoreText, sizeof(scoreText), "S:%lu",
           (unsigned long)snakeScore);

  tft.setTextColor(YELLOW);
  tft.setCursor(268 - (int)strlen(scoreText) * 12, 12);
  tft.print(scoreText);

  tft.drawRect(FIELD_X - 3, FIELD_Y - 3,
               COLS * CELL + 6, ROWS * CELL + 6, CYAN);

  int fx = FIELD_X + foodX * CELL;
  int fy = FIELD_Y + foodY * CELL;

  tft.fillCircle(fx + CELL / 2, fy + CELL / 2, 5, RED);
  tft.fillCircle(fx + 4, fy + 3, 1, WHITE);

  for (int i = snakeLength - 1; i >= 0; i--) {
    int x = FIELD_X + snakeX[i] * CELL;
    int y = FIELD_Y + snakeY[i] * CELL;

    tft.fillRoundRect(x, y, CELL - 1, CELL - 1, 4, GREEN);

    if (i == 0) {
      if (dirX == 1) {
        tft.fillCircle(x + 7, y + 3, 1, WHITE);
        tft.fillCircle(x + 7, y + 7, 1, WHITE);
      } else if (dirX == -1) {
        tft.fillCircle(x + 3, y + 3, 1, WHITE);
        tft.fillCircle(x + 3, y + 7, 1, WHITE);
      } else if (dirY == -1) {
        tft.fillCircle(x + 3, y + 3, 1, WHITE);
        tft.fillCircle(x + 7, y + 3, 1, WHITE);
      } else {
        tft.fillCircle(x + 3, y + 7, 1, WHITE);
        tft.fillCircle(x + 7, y + 7, 1, WHITE);
      }
    }
  }

  tft.setTextSize(1);
  tft.setTextColor(WHITE);
  tft.setCursor(12, 221);
  tft.print("BACK: EXIT");
}

void drawSnakePauseOverlay() {
  tft.fillRoundRect(65, 88, 150, 64, 8, ST77XX_BLACK);
  tft.drawRoundRect(65, 88, 150, 64, 8, ST77XX_CYAN);

  tft.setTextColor(ST77XX_WHITE);
  tft.setTextSize(2);
  tft.setCursor(105, 102);
  tft.print("PAUSED");

  tft.setTextSize(1);
  tft.setCursor(91, 130);
  tft.print("SELECT: RESUME");
}

void finishSnakeGame() {
  if (snakeScore > highScore) {
    highScore = snakeScore;
    preferences.putUInt("best", highScore);
  }

  currentScreen = GAME_OVER;

  tft.fillScreen(BG);
  tft.drawRoundRect(3, 3, 274, 234, 5, RED);

  tft.setTextSize(3);
  tft.setTextColor(RED);
  tft.setCursor(55, 55);
  tft.print("GAME OVER");

  tft.setTextSize(2);
  tft.setTextColor(WHITE);
  tft.setCursor(75, 110);
  tft.print("SCORE: ");
  tft.print(snakeScore);

  tft.setCursor(75, 145);
  tft.setTextColor(YELLOW);
  tft.print("BEST: ");
  tft.print(highScore);

  tft.setTextSize(1);
  tft.setTextColor(CYAN);
  tft.setCursor(45, 200);
  tft.print("SELECT: RESTART");

  tft.setCursor(45, 215);
  tft.print("BACK: SNAKE MENU");
}

void changeSnakeDirection() {
  if (wasPressed(KEY_UP) && dirY != 1) {
    nextDirX = 0;
    nextDirY = -1;
  } else if (wasPressed(KEY_DOWN) && dirY != -1) {
    nextDirX = 0;
    nextDirY = 1;
  } else if (wasPressed(KEY_LEFT) && dirX != 1) {
    nextDirX = -1;
    nextDirY = 0;
  } else if (wasPressed(KEY_RIGHT) && dirX != -1) {
    nextDirX = 1;
    nextDirY = 0;
  }
}

void updateSnakeGame() {
  if (millis() - lastMove < moveInterval) {
    return;
  }

  lastMove = millis();

  dirX = nextDirX;
  dirY = nextDirY;

  int nx = snakeX[0] + dirX;
  int ny = snakeY[0] + dirY;

  if (nx < 0 || nx >= COLS || ny < 0 || ny >= ROWS) {
    finishSnakeGame();
    return;
  }

  bool eating = (nx == foodX && ny == foodY);
  int checkLength = snakeLength - (eating ? 0 : 1);

  for (int i = 0; i < checkLength; i++) {
    if (snakeX[i] == nx && snakeY[i] == ny) {
      finishSnakeGame();
      return;
    }
  }

  if (eating && snakeLength < MAX_SNAKE) {
    snakeLength++;
  }

  for (int i = snakeLength - 1; i > 0; i--) {
    snakeX[i] = snakeX[i - 1];
    snakeY[i] = snakeY[i - 1];
  }

  snakeX[0] = nx;
  snakeY[0] = ny;

  if (eating) {
    snakeScore += 10;

    int minimumInterval =
    settingSensitivity == 0 ? 95 :
    settingSensitivity == 1 ? 65 : 50;

if (moveInterval > minimumInterval) {
  moveInterval -= 5;

  if (moveInterval < minimumInterval) {
    moveInterval = minimumInterval;
  }
}

    if (!spawnFood()) {
      finishSnakeGame();
      return;
    }
  }

  drawSnakeGame();
}

// ---------------- FLAPPY BIRD: PARTIAL FRAMEBUFFER ----------------

const int FB_SCREEN_W = 280;
const int FB_SCREEN_H = 240;
const int FB_BAND_H = 40;

const int FB_GROUND_Y = 222;
const int FB_BIRD_X = 72;
const int FB_BIRD_R = 13;

const int FB_PIPE_W = 42;
const int FB_PIPE_GAP = 68;
const int FB_PIPE_COUNT = 2;

const uint16_t FB_SKY       = 0x7DFF;
const uint16_t FB_CLOUD     = 0xFFFF;
const uint16_t FB_PIPE      = 0x07E0;
const uint16_t FB_PIPE_DARK = 0x04A0;
const uint16_t FB_PIPE_LITE = 0x87F0;
const uint16_t FB_GROUND    = 0xD5A5;
const uint16_t FB_GROUND2   = 0xB4A2;
const uint16_t FB_ORANGE    = 0xFD20;
const uint16_t FB_BLACK     = 0x0000;

GFXcanvas16 *fbCanvas = nullptr;
int fbBandY = 0;

FB_PipePair fbPipes[FB_PIPE_COUNT];

float fbBirdY = 110.0f;
float fbBirdVelocity = 0.0f;

const float FB_GRAVITY = 0.38f;
const float FB_FLAP_VELOCITY = -3.2f;
const float FB_MAX_FALL = 3.8f;

const unsigned long FB_FRAME_MS = 45;

float fbPipeSpeed = 3.5f;

int fbScore = 0;
unsigned long fbLastFrame = 0;
bool fbPaused = false;

int fbLocalY(int y) {
  return y - fbBandY;
}

void fbFillRect(int x, int y, int w, int h, uint16_t c) {
  fbCanvas->fillRect(x, fbLocalY(y), w, h, c);
}

void fbDrawRect(int x, int y, int w, int h, uint16_t c) {
  fbCanvas->drawRect(x, fbLocalY(y), w, h, c);
}

void fbFillCircle(int x, int y, int r, uint16_t c) {
  fbCanvas->fillCircle(x, fbLocalY(y), r, c);
}

void fbFillTriangle(int x0, int y0, int x1, int y1,
                    int x2, int y2, uint16_t c) {
  fbCanvas->fillTriangle(
    x0, fbLocalY(y0),
    x1, fbLocalY(y1),
    x2, fbLocalY(y2), c
  );
}

void fbDrawLine(int x0, int y0, int x1, int y1, uint16_t c) {
  fbCanvas->drawLine(
    x0, fbLocalY(y0),
    x1, fbLocalY(y1), c
  );
}

void fbDrawFastHLine(int x, int y, int w, uint16_t c) {
  fbCanvas->drawFastHLine(x, fbLocalY(y), w, c);
}

void fbFillRoundRect(int x, int y, int w, int h,
                     int r, uint16_t c) {
  fbCanvas->fillRoundRect(x, fbLocalY(y), w, h, r, c);
}

void fbDrawRoundRect(int x, int y, int w, int h,
                     int r, uint16_t c) {
  fbCanvas->drawRoundRect(x, fbLocalY(y), w, h, r, c);
}

void fbRenderBand(int bandY) {
  fbBandY = bandY;

  fbCanvas->fillScreen(FB_SKY);

  // Clouds
  fbFillCircle(18, 45, 8, FB_CLOUD);
  fbFillCircle(27, 41, 10, FB_CLOUD);
  fbFillCircle(37, 45, 8, FB_CLOUD);
  fbFillRoundRect(17, 45, 22, 8, 4, FB_CLOUD);

  fbFillCircle(178, 65, 8, FB_CLOUD);
  fbFillCircle(187, 61, 10, FB_CLOUD);
  fbFillCircle(197, 65, 8, FB_CLOUD);
  fbFillRoundRect(177, 65, 22, 8, 4, FB_CLOUD);

  fbFillCircle(112, 135, 8, FB_CLOUD);
  fbFillCircle(121, 131, 10, FB_CLOUD);
  fbFillCircle(131, 135, 8, FB_CLOUD);
  fbFillRoundRect(111, 135, 22, 8, 4, FB_CLOUD);

  // Ground
  fbFillRect(0, FB_GROUND_Y,
             FB_SCREEN_W, FB_SCREEN_H - FB_GROUND_Y,
             FB_GROUND);

  fbDrawFastHLine(0, FB_GROUND_Y, FB_SCREEN_W, WHITE);

  for (int x = 0; x < FB_SCREEN_W; x += 18) {
    fbDrawLine(x, FB_GROUND_Y + 7,
               x - 9, FB_SCREEN_H, FB_GROUND2);
  }

  // Pipes
  for (int i = 0; i < FB_PIPE_COUNT; i++) {
    const FB_PipePair &p = fbPipes[i];

    int x = (int)p.x;
    int topBottom = p.gapY - FB_PIPE_GAP / 2;
    int bottomTop = p.gapY + FB_PIPE_GAP / 2;

    fbFillRect(x, 0, FB_PIPE_W, topBottom, FB_PIPE);
    fbFillRect(x + 5, 0, 5, topBottom, FB_PIPE_LITE);

    fbFillRect(x - 3, topBottom - 13,
               FB_PIPE_W + 6, 13, FB_PIPE);

    fbDrawRect(x - 3, topBottom - 13,
               FB_PIPE_W + 6, 13, FB_PIPE_DARK);

    fbFillRect(x, bottomTop,
               FB_PIPE_W, FB_GROUND_Y - bottomTop,
               FB_PIPE);

    fbFillRect(x + 5, bottomTop,
               5, FB_GROUND_Y - bottomTop,
               FB_PIPE_LITE);

    fbFillRect(x - 3, bottomTop,
               FB_PIPE_W + 6, 13, FB_PIPE);

    fbDrawRect(x - 3, bottomTop,
               FB_PIPE_W + 6, 13, FB_PIPE_DARK);
  }

  // Bird
  int y = (int)fbBirdY;

  fbFillTriangle(
    FB_BIRD_X - 8, y,
    FB_BIRD_X - 22, y - 5,
    FB_BIRD_X - 21, y + 5,
    FB_ORANGE
  );

  fbFillCircle(FB_BIRD_X, y, FB_BIRD_R, YELLOW);

  fbFillTriangle(
    FB_BIRD_X - 7, y + 1,
    FB_BIRD_X + 1, y + 3,
    FB_BIRD_X - 4, y + 7,
    FB_ORANGE
  );

  fbFillTriangle(
    FB_BIRD_X + 7, y - 2,
    FB_BIRD_X + 22, y + 2,
    FB_BIRD_X + 7, y + 6,
    FB_ORANGE
  );

  fbFillCircle(FB_BIRD_X + 4, y - 4, 3, WHITE);
  fbFillCircle(FB_BIRD_X + 5, y - 4, 1, FB_BLACK);

  // Score
  char buf[10];

  snprintf(buf, sizeof(buf), "%d", fbScore);

  fbCanvas->setTextSize(3);
  fbCanvas->setTextColor(WHITE);

  int16_t x1, y1;
  uint16_t w, h;

  fbCanvas->getTextBounds(buf, 0, 0, &x1, &y1, &w, &h);

  fbCanvas->setCursor(
    (FB_SCREEN_W - (int)w) / 2,
    fbLocalY(12)
  );

  fbCanvas->print(buf);

  tft.drawRGBBitmap(
    0, bandY,
    fbCanvas->getBuffer(),
    FB_SCREEN_W,
    FB_BAND_H
  );
}

void fbRenderBufferedFrame() {
  if (!fbCanvas) return;

  for (int y = 0; y < FB_SCREEN_H; y += FB_BAND_H) {
    fbRenderBand(y);
  }
}

void fbDrawTitle() {
  tft.fillScreen(FB_SKY);

  tft.setTextColor(BLUE);
  tft.setTextSize(3);
  tft.setCursor(42, 48);
  tft.print("FLAPPY BIRD");

  tft.fillCircle(FB_BIRD_X, 119, FB_BIRD_R, YELLOW);

  tft.fillRoundRect(72, 157, 136, 35, 9, GREEN);
  tft.drawRoundRect(72, 157, 136, 35, 9, BLUE);

  tft.setTextColor(FB_BLACK);
  tft.setTextSize(2);
  tft.setCursor(91, 168);
  tft.print("SELECT: PLAY");

  tft.setTextSize(1);
  tft.setCursor(80, 205);
  tft.print("UP = FLAP   BACK = MENU");
}

void fbResetGame() {
  fbPaused = false;
  fbScore = 0;
  fbBirdY = 110;
  fbBirdVelocity = 0;
  fbPipeSpeed = 3.5f;

  fbPipes[0] = {205.0f, 105, false};
  fbPipes[1] = {350.0f, 145, false};

  currentScreen = FLAPPY_GAME;
  fbLastFrame = millis();

  fbRenderBufferedFrame();
}

bool fbBirdHitsPipe(const FB_PipePair &p) {
  float left = p.x - 3;
  float right = p.x + FB_PIPE_W + 3;

  float gapTop = p.gapY - FB_PIPE_GAP / 2;
  float gapBottom = p.gapY + FB_PIPE_GAP / 2;

  bool overlapsX =
    (FB_BIRD_X + FB_BIRD_R > left &&
     FB_BIRD_X - FB_BIRD_R < right);

  bool outsideGap =
    (fbBirdY - FB_BIRD_R < gapTop ||
     fbBirdY + FB_BIRD_R > gapBottom);

  return overlapsX && outsideGap;
}

void fbEndGame() {
  currentScreen = FLAPPY_OVER;

  if (fbScore > fbBestScore) {
    fbBestScore = fbScore;
    preferences.putUInt("fbBest", fbBestScore);
  }
}

void fbUpdateGame() {
  fbBirdVelocity += FB_GRAVITY;

  if (fbBirdVelocity > FB_MAX_FALL) {
    fbBirdVelocity = FB_MAX_FALL;
  }

  fbBirdY += fbBirdVelocity;

  for (int i = 0; i < FB_PIPE_COUNT; i++) {
    fbPipes[i].x -= fbPipeSpeed;

    if (!fbPipes[i].scored &&
        fbPipes[i].x + FB_PIPE_W < FB_BIRD_X) {

      fbPipes[i].scored = true;
      fbScore++;
    }

    if (fbPipes[i].x < -FB_PIPE_W - 5) {
      float farthest =
        fbPipes[0].x > fbPipes[1].x
        ? fbPipes[0].x
        : fbPipes[1].x;

      fbPipes[i].x = farthest + 145;
      fbPipes[i].gapY = random(82, 150);
      fbPipes[i].scored = false;
    }

    if (fbBirdHitsPipe(fbPipes[i])) {
      fbEndGame();
      return;
    }
  }

  if (fbBirdY - FB_BIRD_R <= 0 ||
      fbBirdY + FB_BIRD_R >= FB_GROUND_Y) {
    fbEndGame();
  }
}

void fbRenderScene() {
  fbRenderBufferedFrame();
}

void fbRenderGame() {
  fbRenderBufferedFrame();
}

void fbDrawPauseOverlay() {
  tft.fillRoundRect(65, 88, 150, 64, 8, ST77XX_BLACK);
  tft.drawRoundRect(65, 88, 150, 64, 8, ST77XX_CYAN);

  tft.setTextColor(ST77XX_WHITE);
  tft.setTextSize(2);
  tft.setCursor(105, 102);
  tft.print("PAUSED");

  tft.setTextSize(1);
  tft.setCursor(91, 130);
  tft.print("SELECT: RESUME");
}

void fbDrawGameOver() {
  fbRenderBufferedFrame();

  tft.fillRoundRect(38, 65, 204, 108, 12, BG);
  tft.drawRoundRect(38, 65, 204, 108, 12, WHITE);

  tft.setTextColor(RED);
  tft.setTextSize(2);
  tft.setCursor(82, 77);
  tft.print("GAME OVER");

  tft.setTextColor(WHITE);
  tft.setTextSize(1);

  tft.setCursor(87, 108);
  tft.print("SCORE: ");
  tft.print(fbScore);

  tft.setCursor(87, 123);
  tft.print("BEST:  ");
  tft.print(fbBestScore);

  tft.setCursor(58, 150);
  tft.print("SELECT: RETRY  BACK: MENU");
}

// ---------------- SPACE SHOOTER ----------------

enum SpaceScreenMode { SS_PLAYING, SS_UNUSED };

const int SS_W = 280, SS_H = 240;
const int SS_PLAYER_W = 42, SS_PLAYER_H = 42;
const int SS_MAX_ENEMIES = 5;
const int SS_MAX_PLAYER_BULLETS = 12;
const int SS_MAX_ENEMY_BULLETS = 12;

SS_Enemy ssEnemies[SS_MAX_ENEMIES];
SS_Bullet ssPlayerBullets[SS_MAX_PLAYER_BULLETS];
SS_Bullet ssEnemyBullets[SS_MAX_ENEMY_BULLETS];

int ssMenuSelection = 0;
uint32_t ssBestKills = 0;
int ssKills = 0;
int ssLevel = 0;
int ssNextBossAt = 10;
int ssPlayerHealth = 100;
int ssWeaponLevel = 0;

float ssPlayerX = 140, ssPlayerY = 190;

bool ssBossActive = false;
float ssBossX = 110, ssBossY = 35, ssBossDir = 1;
int ssBossHealth = 0, ssBossMaxHealth = 0;

unsigned long ssLastFrame = 0, ssLastPlayerShot = 0;
unsigned long ssLastMoveInput = 0;
unsigned long ssLastEnemySpawn = 0, ssLastEnemyShot = 0;

bool ssPaused = false;
bool ssRenderNeedsReset = true;

const uint16_t ssEnemyColors[] = {
  RED, GREEN, PURPLE, ORANGE, CYAN, YELLOW
};

void ssDrawPlayer(int x, int y) {
  tft.fillTriangle(x + 21, y + 1, x + 5, y + 36,
                   x + 37, y + 36, YELLOW);

  tft.fillTriangle(x + 21, y + 8, x + 11, y + 32,
                   x + 31, y + 32, CYAN);

  tft.fillRoundRect(x + 16, y + 12, 10, 17, 4, BLUE);
  tft.fillCircle(x + 21, y + 18, 4, CYAN);

  tft.fillTriangle(x + 12, y + 29, x + 7, y + 40,
                   x + 17, y + 34, BLUE);

  tft.fillTriangle(x + 30, y + 29, x + 25, y + 34,
                   x + 35, y + 40, BLUE);

  tft.fillRoundRect(x + 1, y + 17, 5, 13, 2, WHITE);
  tft.fillRoundRect(x + 7, y + 22, 4, 11, 2, YELLOW);
  tft.fillRoundRect(x + 36, y + 17, 5, 13, 2, WHITE);
  tft.fillRoundRect(x + 31, y + 22, 4, 11, 2, YELLOW);
}

void ssDrawEnemy(int x, int y, uint16_t c) {
  tft.fillTriangle(x + 18, y + 26, x + 2, y + 5,
                   x + 34, y + 5, c);

  tft.fillRoundRect(x + 9, y + 4, 18, 17, 5, c);

  tft.fillTriangle(x + 10, y + 15, x, y + 27,
                   x + 14, y + 22, c);

  tft.fillTriangle(x + 26, y + 15, x + 36, y + 27,
                   x + 22, y + 22, c);

  tft.fillRect(x + 14, y + 9, 8, 5, WHITE);
}

void ssDrawBoss(int x, int y) {
  tft.fillRoundRect(x, y + 8, 60, 30, 8, PURPLE);

  tft.fillTriangle(x + 30, y, x + 5, y + 27,
                   x + 55, y + 27, RED);

  tft.fillTriangle(x + 8, y + 20, x - 8, y + 42,
                   x + 20, y + 32, ORANGE);

  tft.fillTriangle(x + 52, y + 20, x + 68, y + 42,
                   x + 40, y + 32, ORANGE);

  tft.fillRoundRect(x + 20, y + 13, 20, 11, 4, CYAN);
  tft.fillCircle(x + 30, y + 18, 4, WHITE);

  tft.fillRect(x + 7, y + 31, 8, 5, YELLOW);
  tft.fillRect(x + 45, y + 31, 8, 5, YELLOW);
}

void ssDrawHealthBar(int x, int y, int w, int h,
                     int value, int maxValue, uint16_t fillColor) {
  tft.drawRect(x, y, w, h, WHITE);

  int inner = (w - 2) * value / maxValue;

  if (inner < 0) inner = 0;

  tft.fillRect(x + 1, y + 1, inner, h - 2, fillColor);

  if (inner < w - 2) {
    tft.fillRect(x + 1 + inner, y + 1,
                 w - 2 - inner, h - 2, BG);
  }
}

void ssDrawMenu() {
  tft.fillScreen(BG);
  tft.drawRoundRect(3, 3, 274, 234, 6, CYAN);

  tft.setTextColor(CYAN);
  tft.setTextSize(2);
  tft.setCursor(55, 22);
  tft.print("SPACE SHOOTER");

  tft.drawFastHLine(18, 52, 244, BLUE);

  uint16_t a = ssMenuSelection == 0 ? CYAN : WHITE;
  uint16_t b = ssMenuSelection == 1 ? CYAN : WHITE;

  tft.fillRoundRect(35, 78, 210, 48, 8, CARD);
  tft.drawRoundRect(35, 78, 210, 48, 8, a);

  tft.setTextColor(a);
  tft.setCursor(75, 95);
  tft.print("START GAME");

  tft.fillRoundRect(35, 143, 210, 48, 8, CARD);
  tft.drawRoundRect(35, 143, 210, 48, 8, b);

  tft.setTextColor(b);
  tft.setCursor(75, 160);
  tft.print("HIGH SCORE");

  tft.setTextSize(1);
  tft.setTextColor(WHITE);
  tft.setCursor(58, 215);
  tft.print("UP/DOWN: SELECT  SELECT: OK");
}

void ssDrawHighScore() {
  tft.fillScreen(BG);
  tft.drawRoundRect(3, 3, 274, 234, 6, CYAN);

  tft.setTextColor(CYAN);
  tft.setTextSize(2);
  tft.setCursor(65, 35);
  tft.print("SPACE SCORE");

  tft.drawFastHLine(20, 65, 240, BLUE);

  tft.setTextColor(WHITE);
  tft.setCursor(75, 105);
  tft.print("BEST KILLS");

  tft.setTextColor(YELLOW);
  tft.setTextSize(4);

  char s[12];
  snprintf(s, sizeof(s), "%lu", (unsigned long)ssBestKills);

  int16_t x1, y1;
  uint16_t w, h;

  tft.getTextBounds(s, 0, 0, &x1, &y1, &w, &h);
  tft.setCursor((280 - (int)w) / 2, 145);
  tft.print(s);

  tft.setTextSize(1);
  tft.setTextColor(WHITE);
  tft.setCursor(88, 210);
  tft.print("PRESS BACK TO RETURN");
}

void ssClearObjects() {
  for (int i = 0; i < SS_MAX_ENEMIES; ++i)
    ssEnemies[i].active = false;

  for (int i = 0; i < SS_MAX_PLAYER_BULLETS; ++i)
    ssPlayerBullets[i].active = false;

  for (int i = 0; i < SS_MAX_ENEMY_BULLETS; ++i)
    ssEnemyBullets[i].active = false;
}

void ssDrawGame();

void ssStartGame() {
  ssClearObjects();

  ssRenderNeedsReset = true;

  ssKills = 0;
  ssLevel = 0;
  ssNextBossAt = 10;

  ssPlayerHealth = 100;
  ssWeaponLevel = 0;

  ssPlayerX = 140;
  ssPlayerY = 190;

  ssBossActive = false;
  ssBossHealth = 0;

  ssPaused = false;

  ssLastFrame = millis();
  ssLastPlayerShot = 0;
  ssLastMoveInput = 0;

  ssLastEnemySpawn = millis();
  ssLastEnemyShot = millis();

  currentScreen = SPACE_GAME;
  ssDrawGame();
}

void ssSpawnEnemy() {
  for (int i = 0; i < SS_MAX_ENEMIES; ++i) {
    if (!ssEnemies[i].active) {
      ssEnemies[i].x = random(12, 232);
      ssEnemies[i].y = -30;
      ssEnemies[i].speed = 0.75f + random(0, 45) / 100.0f;
      ssEnemies[i].color = ssEnemyColors[random(0, 6)];
      ssEnemies[i].active = true;
      return;
    }
  }
}

void ssSpawnPlayerBullet(float x, float y, int damage) {
  for (int i = 0; i < SS_MAX_PLAYER_BULLETS; ++i) {
    if (!ssPlayerBullets[i].active) {
      ssPlayerBullets[i] = {x, y, 5.8f, damage, true};
      return;
    }
  }
}

void ssSpawnEnemyBullet(float x, float y, float speed) {
  for (int i = 0; i < SS_MAX_ENEMY_BULLETS; ++i) {
    if (!ssEnemyBullets[i].active) {
      ssEnemyBullets[i] = {x, y, speed, 1, true};
      return;
    }
  }
}

void ssStartBoss() {
  ssBossActive = true;

  ssBossX = 110;
  ssBossY = 28;
  ssBossDir = 1;

  ssBossMaxHealth = 80 + ssLevel * 30;
  ssBossHealth = ssBossMaxHealth;

  for (int i = 0; i < SS_MAX_ENEMIES; ++i) {
    ssEnemies[i].active = false;
  }
}

void ssRestoreSpaceArea(int x, int y, int w, int h) {
  int x0 = max(0, x);
  int y0 = max(0, y);
  int x1 = min(SS_W, x + w);
  int y1 = min(SS_H, y + h);

  if (x1 <= x0 || y1 <= y0) return;

  tft.fillRect(x0, y0, x1 - x0, y1 - y0, BG);

  for (int i = 0; i < 38; ++i) {
    int sx = (i * 73 + 19) % SS_W;
    int sy = (i * 47 + 11) % SS_H;

    if (sx >= x0 && sx < x1 && sy >= y0 && sy < y1) {
      tft.drawPixel(sx, sy, (i % 4 == 0) ? CYAN : WHITE);
    }
  }
}

void ssDrawHud() {
  ssRestoreSpaceArea(0, 0, SS_W, 20);

  tft.setTextSize(1);
  tft.setTextColor(WHITE);
  tft.setCursor(7, 5);
  tft.print("KILLS:");

  tft.setTextColor(YELLOW);
  tft.print(ssKills);

  tft.setTextColor(WHITE);
  tft.setCursor(95, 5);
  tft.print("LVL:");

  tft.setTextColor(CYAN);
  tft.print(ssLevel);

  tft.setTextColor(WHITE);
  tft.setCursor(165, 5);
  tft.print("HP");

  ssDrawHealthBar(
    185, 5, 88, 9,
    ssPlayerHealth, 100,
    ssPlayerHealth > 55 ? GREEN :
    (ssPlayerHealth > 25 ? YELLOW : RED)
  );
}

void ssDrawBossHud() {
  ssRestoreSpaceArea(60, 52, 160, 28);

  if (ssBossActive) {
    tft.setTextColor(WHITE);
    tft.setTextSize(1);
    tft.setCursor(95, 55);
    tft.print("BOSS");

    ssDrawHealthBar(
      65, 68, 150, 9,
      ssBossHealth, ssBossMaxHealth, RED
    );
  }
}

void ssDrawGame() {
  static bool initialized = false;

  static float oldPlayerX = 0, oldPlayerY = 0;
  static float oldBossX = 0, oldBossY = 0;

  static bool oldBossActive = false;

  static bool oldEnemyActive[SS_MAX_ENEMIES] = {};
  static int oldEnemyX[SS_MAX_ENEMIES] = {};
  static int oldEnemyY[SS_MAX_ENEMIES] = {};

  static bool oldPBActive[SS_MAX_PLAYER_BULLETS] = {};
  static int oldPBX[SS_MAX_PLAYER_BULLETS] = {};
  static int oldPBY[SS_MAX_PLAYER_BULLETS] = {};

  static bool oldEBActive[SS_MAX_ENEMY_BULLETS] = {};
  static int oldEBX[SS_MAX_ENEMY_BULLETS] = {};
  static int oldEBY[SS_MAX_ENEMY_BULLETS] = {};

  static int oldKills = -1;
  static int oldLevel = -1;
  static int oldHealth = -1;
  static int oldBossHealth = -1;
  static int oldBossMaxHealth = -1;

  static bool oldLowHealthWarning = false;
  static bool oldPaused = false;

  if (ssRenderNeedsReset) {
    initialized = false;
    ssRenderNeedsReset = false;
  }

  if (!initialized) {
    tft.fillScreen(BG);

    for (int i = 0; i < 38; ++i) {
      int x = (i * 73 + 19) % SS_W;
      int y = (i * 47 + 11) % SS_H;

      tft.drawPixel(x, y, (i % 4 == 0) ? CYAN : WHITE);
    }

    initialized = true;

    oldKills = oldLevel = oldHealth = -1;
    oldBossActive = false;
    oldBossHealth = -1;
  } else {
    ssRestoreSpaceArea(
      (int)oldPlayerX - 2,
      (int)oldPlayerY - 2,
      46, 46
    );

    for (int i = 0; i < SS_MAX_ENEMIES; ++i) {
      if (oldEnemyActive[i]) {
        ssRestoreSpaceArea(
          oldEnemyX[i] - 2,
          oldEnemyY[i] - 2,
          40, 34
        );
      }
    }

    for (int i = 0; i < SS_MAX_PLAYER_BULLETS; ++i) {
      if (oldPBActive[i]) {
        ssRestoreSpaceArea(
          oldPBX[i] - 4,
          oldPBY[i] - 6,
          8, 12
        );
      }
    }

    for (int i = 0; i < SS_MAX_ENEMY_BULLETS; ++i) {
      if (oldEBActive[i]) {
        ssRestoreSpaceArea(
          oldEBX[i] - 4,
          oldEBY[i] - 4,
          8, 8
        );
      }
    }

    if (oldBossActive) {
      ssRestoreSpaceArea(
        (int)oldBossX - 10,
        (int)oldBossY - 2,
        80, 48
      );
    }
  }

  oldKills = ssKills;
  oldLevel = ssLevel;
  oldHealth = ssPlayerHealth;

  if (oldBossActive != ssBossActive ||
      oldBossHealth != ssBossHealth ||
      oldBossMaxHealth != ssBossMaxHealth) {

    ssDrawBossHud();

    oldBossActive = ssBossActive;
    oldBossHealth = ssBossHealth;
    oldBossMaxHealth = ssBossMaxHealth;
  }

  if (oldPaused != ssPaused) {
    ssRestoreSpaceArea(65, 92, 150, 55);
    oldPaused = ssPaused;
  }

  for (int i = 0; i < SS_MAX_ENEMIES; ++i) {
    if (ssEnemies[i].active) {
      ssDrawEnemy(
        (int)ssEnemies[i].x,
        (int)ssEnemies[i].y,
        ssEnemies[i].color
      );
    }
  }

  for (int i = 0; i < SS_MAX_PLAYER_BULLETS; ++i) {
    if (ssPlayerBullets[i].active) {
      tft.fillRoundRect(
        (int)ssPlayerBullets[i].x - 2,
        (int)ssPlayerBullets[i].y - 5,
        4, 9, 2, CYAN
      );
    }
  }

  for (int i = 0; i < SS_MAX_ENEMY_BULLETS; ++i) {
    if (ssEnemyBullets[i].active) {
      tft.fillCircle(
        (int)ssEnemyBullets[i].x,
        (int)ssEnemyBullets[i].y,
        3, ORANGE
      );
    }
  }

  if (ssBossActive) {
    ssDrawBoss((int)ssBossX, (int)ssBossY);
  }

  ssDrawPlayer((int)ssPlayerX, (int)ssPlayerY);

  if (ssPaused) {
    tft.fillRoundRect(65, 92, 150, 55, 8, BG);
    tft.drawRoundRect(65, 92, 150, 55, 8, YELLOW);

    tft.setTextColor(YELLOW);
    tft.setTextSize(2);
    tft.setCursor(105, 112);
    tft.print("PAUSED");
  }

  bool lowWarning = ssPlayerHealth <= 25;

  if (lowWarning != oldLowHealthWarning) {
    ssRestoreSpaceArea(105, 225, 170, 14);

    if (lowWarning) {
      tft.setTextSize(1);
      tft.setTextColor(RED);
      tft.setCursor(110, 230);
      tft.print("WARNING: LOW HEALTH");
    }

    oldLowHealthWarning = lowWarning;
  }

  oldPlayerX = ssPlayerX;
  oldPlayerY = ssPlayerY;

  for (int i = 0; i < SS_MAX_ENEMIES; ++i) {
    oldEnemyActive[i] = ssEnemies[i].active;
    oldEnemyX[i] = (int)ssEnemies[i].x;
    oldEnemyY[i] = (int)ssEnemies[i].y;
  }

  for (int i = 0; i < SS_MAX_PLAYER_BULLETS; ++i) {
    oldPBActive[i] = ssPlayerBullets[i].active;
    oldPBX[i] = (int)ssPlayerBullets[i].x;
    oldPBY[i] = (int)ssPlayerBullets[i].y;
  }

  for (int i = 0; i < SS_MAX_ENEMY_BULLETS; ++i) {
    oldEBActive[i] = ssEnemyBullets[i].active;
    oldEBX[i] = (int)ssEnemyBullets[i].x;
    oldEBY[i] = (int)ssEnemyBullets[i].y;
  }

  oldBossActive = ssBossActive;
  oldBossX = ssBossX;
  oldBossY = ssBossY;

  ssDrawHud();
}

void ssGameOver() {
  if ((uint32_t)ssKills > ssBestKills) {
    ssBestKills = ssKills;
    preferences.putUInt("ssBest", ssBestKills);
  }

  currentScreen = SPACE_OVER;

  tft.fillScreen(BG);
  tft.drawRoundRect(3, 3, 274, 234, 6, RED);

  tft.setTextColor(RED);
  tft.setTextSize(3);
  tft.setCursor(55, 55);
  tft.print("GAME OVER");

  tft.setTextColor(WHITE);
  tft.setTextSize(2);
  tft.setCursor(75, 108);
  tft.print("KILLS: ");
  tft.print(ssKills);

  tft.setCursor(75, 140);
  tft.setTextColor(YELLOW);
  tft.print("BEST: ");
  tft.print(ssBestKills);

  tft.setTextSize(1);
  tft.setTextColor(CYAN);
  tft.setCursor(38, 200);
  tft.print("SELECT: RESTART  BACK: MENU");
}

void ssHandleMovementInput() {
  if (currentScreen != SPACE_GAME || ssPaused) return;

const unsigned long MOVE_REPEAT_MS =
    settingSensitivity == 0 ? 75 :
    settingSensitivity == 1 ? 55 : 35;

const int MOVE_STEP =
    settingSensitivity == 0 ? 4 :
    settingSensitivity == 1 ? 6 : 8;
  unsigned long now = millis();

  bool left  = (buttonState[KEY_LEFT].stable == LOW);
  bool right = (buttonState[KEY_RIGHT].stable == LOW);
  bool up    = (buttonState[KEY_UP].stable == LOW);
  bool down  = (buttonState[KEY_DOWN].stable == LOW);

  if (!(left || right || up || down)) return;
  if (now - ssLastMoveInput < MOVE_REPEAT_MS) return;

  ssLastMoveInput = now;

if (left)  ssPlayerX -= MOVE_STEP;
if (right) ssPlayerX += MOVE_STEP;
if (up)    ssPlayerY -= MOVE_STEP;
if (down)  ssPlayerY += MOVE_STEP;

  ssPlayerX = constrain(ssPlayerX, 4, SS_W - SS_PLAYER_W - 4);
  ssPlayerY = constrain(ssPlayerY, 82, SS_H - SS_PLAYER_H - 5);
}

void ssUpdateGame() {
  unsigned long now = millis();

  int damage = 1 + ssWeaponLevel;

  unsigned long fireInterval =
    max(105L, 230L - ssWeaponLevel * 22L);

  if (now - ssLastPlayerShot >= fireInterval) {
    ssLastPlayerShot = now;

    ssSpawnPlayerBullet(ssPlayerX + 3, ssPlayerY + 18, damage);
    ssSpawnPlayerBullet(ssPlayerX + 3, ssPlayerY + 27, damage);
    ssSpawnPlayerBullet(ssPlayerX + 38, ssPlayerY + 18, damage);
    ssSpawnPlayerBullet(ssPlayerX + 38, ssPlayerY + 27, damage);
  }

  if (!ssBossActive && ssKills >= ssNextBossAt) {
    ssStartBoss();
  }

  if (!ssBossActive && now - ssLastEnemySpawn >= 1250) {
    ssLastEnemySpawn = now;
    ssSpawnEnemy();
  }

  for (int i = 0; i < SS_MAX_ENEMIES; ++i) {
    SS_Enemy &e = ssEnemies[i];

    if (!e.active) continue;

    e.y += e.speed;

    if (e.y > SS_H + 30) {
      e.active = false;
    }

    if (now - ssLastEnemyShot >= 950 &&
        e.y > 0 && e.y < SS_H - 25) {

      ssSpawnEnemyBullet(e.x + 18, e.y + 25, 2.0f);
      ssLastEnemyShot = now;
    }
  }

  if (ssBossActive) {
    ssBossX += ssBossDir * 0.65f;

    if (ssBossX < 8 || ssBossX > SS_W - 68) {
      ssBossDir = -ssBossDir;
    }

    if (now - ssLastEnemyShot >= 720) {
      ssSpawnEnemyBullet(ssBossX + 30, ssBossY + 38, 2.2f);
      ssSpawnEnemyBullet(ssBossX + 12, ssBossY + 32, 2.0f);
      ssSpawnEnemyBullet(ssBossX + 48, ssBossY + 32, 2.0f);

      ssLastEnemyShot = now;
    }
  }

  for (int i = 0; i < SS_MAX_PLAYER_BULLETS; ++i) {
    SS_Bullet &b = ssPlayerBullets[i];

    if (!b.active) continue;

    b.y -= b.speed;

    if (b.y < -8) {
      b.active = false;
      continue;
    }

    if (ssBossActive &&
        b.x >= ssBossX && b.x <= ssBossX + 60 &&
        b.y >= ssBossY && b.y <= ssBossY + 42) {

      ssBossHealth -= b.damage;
      b.active = false;

      if (ssBossHealth <= 0) {
        ssBossActive = false;

        ssLevel++;
        ssWeaponLevel++;
        ssNextBossAt += 10;

        for (int j = 0; j < SS_MAX_ENEMY_BULLETS; ++j) {
          ssEnemyBullets[j].active = false;
        }
      }

      continue;
    }

    for (int j = 0; j < SS_MAX_ENEMIES; ++j) {
      SS_Enemy &e = ssEnemies[j];

      if (e.active &&
          b.x >= e.x && b.x <= e.x + 36 &&
          b.y >= e.y && b.y <= e.y + 28) {

        b.active = false;
        e.active = false;
        ssKills++;
        break;
      }
    }
  }

  for (int i = 0; i < SS_MAX_ENEMY_BULLETS; ++i) {
    SS_Bullet &b = ssEnemyBullets[i];

    if (!b.active) continue;

    b.y += b.speed;

    if (b.y > SS_H + 5) {
      b.active = false;
      continue;
    }

    if (b.x >= ssPlayerX &&
        b.x <= ssPlayerX + SS_PLAYER_W &&
        b.y >= ssPlayerY &&
        b.y <= ssPlayerY + SS_PLAYER_H) {

      b.active = false;
      ssPlayerHealth -= 8;

      if (ssPlayerHealth < 0) {
        ssPlayerHealth = 0;
      }

      if (ssPlayerHealth == 0) {
        ssGameOver();
        return;
      }
    }
  }
}

// ---------------- BREAKO: BRICK BREAKER ----------------

static const int BR_PADDLE_W = 54;
static const int BR_PADDLE_H = 7;
static const int BR_PADDLE_Y = 222;
static const int BR_BALL_R = 4;

static const int BR_COLS = 8;
static const int BR_ROWS = 5;

static const int BR_BRICK_W = 31;
static const int BR_BRICK_H = 11;
static const int BR_BRICK_GAP = 3;

static const int BR_BRICK_X = 8;
static const int BR_BRICK_Y = 43;

static const unsigned long BR_MOVE_INTERVAL = 35;
static const int BR_MOVE_STEP = 10;

bool brBricks[BR_ROWS][BR_COLS];

int brPaddleX = 113;
int brOldPaddleX = 113;

float brBallX = 140;
float brBallY = 195;

float brBallVX = 2.25f;
float brBallVY = -2.8f;

float brOldBallX = 140;
float brOldBallY = 195;

int brScore = 0;
int brLives = 3;
int brLevel = 1;
int brBest = 0;
int brRemaining = 0;

int brMenuSelection = 0;

unsigned long brLastFrame = 0;
unsigned long brLastMoveInput = 0;

bool brBallAttached = true;
bool brPaused = false;
bool brNeedsFullDraw = true;

// ================= RESET ALL HIGH SCORES =================

void resetAllHighScores() {

  // Reset Snake high score
  highScore = 0;
  preferences.putUInt("best", 0);

  // Reset Flappy Bird high score
  fbBestScore = 0;
  preferences.putUInt("fbBest", 0);

  // Reset Space Shooter best kills
  ssBestKills = 0;
  preferences.putUInt("ssBest", 0);

  // Reset Breako high score
  brBest = 0;
  preferences.putInt("brBest", 0);
}

uint16_t brBrickColor(int row) {
  const uint16_t colors[5] = {
    RED, ORANGE, YELLOW, GREEN, CYAN
  };

  return colors[row % 5];
}

// Breako main menu
void brDrawMenu() {
  tft.fillScreen(BG);
  tft.drawRoundRect(3, 3, 274, 234, 6, CYAN);

  tft.setTextColor(CYAN);
  tft.setTextSize(2);
  tft.setCursor(90, 22);
  tft.print("BREAKO");

  tft.drawFastHLine(18, 52, 244, BLUE);

  uint16_t startColor =
    brMenuSelection == 0 ? CYAN : WHITE;

  uint16_t scoreColor =
    brMenuSelection == 1 ? CYAN : WHITE;

  tft.fillRoundRect(35, 78, 210, 48, 8, CARD);
  tft.drawRoundRect(35, 78, 210, 48, 8, startColor);

  tft.setTextColor(startColor);
  tft.setCursor(75, 95);
  tft.print("START GAME");

  tft.fillRoundRect(35, 143, 210, 48, 8, CARD);
  tft.drawRoundRect(35, 143, 210, 48, 8, scoreColor);

  tft.setTextColor(scoreColor);
  tft.setCursor(75, 160);
  tft.print("HIGH SCORE");

  tft.setTextSize(1);
  tft.setTextColor(WHITE);
  tft.setCursor(58, 215);
  tft.print("UP/DOWN: SELECT  SELECT: OK");
}

// Breako high-score screen
void brDrawHighScore() {
  tft.fillScreen(BG);
  tft.drawRoundRect(3, 3, 274, 234, 6, CYAN);

  tft.setTextColor(CYAN);
  tft.setTextSize(2);
  tft.setCursor(75, 35);
  tft.print("BREAKO SCORE");

  tft.drawFastHLine(20, 65, 240, BLUE);

  tft.setTextColor(WHITE);
  tft.setCursor(75, 105);
  tft.print("BEST SCORE");

  tft.setTextColor(YELLOW);
  tft.setTextSize(4);

  char scoreText[12];
  snprintf(scoreText, sizeof(scoreText), "%d", brBest);

  int16_t x1, y1;
  uint16_t w, h;

  tft.getTextBounds(scoreText, 0, 0, &x1, &y1, &w, &h);
  tft.setCursor((280 - (int)w) / 2, 145);
  tft.print(scoreText);

  tft.setTextSize(1);
  tft.setTextColor(WHITE);
  tft.setCursor(88, 210);
  tft.print("PRESS BACK TO RETURN");
}

void brDrawHud() {
  tft.fillRect(0, 0, 280, 34, BG);
  tft.drawFastHLine(0, 34, 280, BLUE);

  tft.setTextSize(1);

  tft.setTextColor(CYAN);
  tft.setCursor(8, 9);
  tft.print("SCORE ");
  tft.print(brScore);

  tft.setTextColor(YELLOW);
  tft.setCursor(112, 9);
  tft.print("LEVEL ");
  tft.print(brLevel);

  tft.setTextColor(WHITE);
  tft.setCursor(218, 9);
  tft.print("LIFE ");
  tft.print(brLives);
}

void brDrawBrick(int row, int col) {
  int x = BR_BRICK_X + col * (BR_BRICK_W + BR_BRICK_GAP);
  int y = BR_BRICK_Y + row * (BR_BRICK_H + 5);

  uint16_t c = brBrickColor(row);

  tft.fillRoundRect(x, y, BR_BRICK_W, BR_BRICK_H, 3, c);
  tft.drawFastHLine(x + 3, y + 1, BR_BRICK_W - 6, WHITE);
}

void brDrawPaddle() {
  tft.fillRoundRect(
    brPaddleX, BR_PADDLE_Y,
    BR_PADDLE_W, BR_PADDLE_H,
    3, CYAN
  );

  tft.fillRoundRect(
    brPaddleX + 8, BR_PADDLE_Y + 2,
    BR_PADDLE_W - 16, 2,
    1, WHITE
  );
}

void brDrawBall() {
  tft.fillCircle(
    (int)brBallX, (int)brBallY,
    BR_BALL_R, WHITE
  );

  tft.drawPixel(
    (int)brBallX - 1,
    (int)brBallY - 1,
    CYAN
  );
}

void brDrawField() {
  tft.fillScreen(BG);

  brDrawHud();

  tft.drawFastHLine(0, 38, 280, 0x2124);

  for (int r = 0; r < BR_ROWS; r++) {
    for (int c = 0; c < BR_COLS; c++) {
      if (brBricks[r][c]) {
        brDrawBrick(r, c);
      }
    }
  }

  brDrawPaddle();
  brDrawBall();

  tft.setTextSize(1);
  tft.setTextColor(0x7BEF);
  tft.setCursor(63, 233);
  tft.print("L/R MOVE  UP LAUNCH  SEL PAUSE");

  if (brPaused) {
    tft.fillRoundRect(65, 91, 150, 58, 8, BG);
    tft.drawRoundRect(65, 91, 150, 58, 8, YELLOW);

    tft.setTextSize(2);
    tft.setTextColor(YELLOW);
    tft.setCursor(105, 101);
    tft.print("PAUSED");

    tft.setTextSize(1);
    tft.setTextColor(WHITE);
    tft.setCursor(86, 127);
    tft.print("SELECT TO RESUME");
  }
}

void brDrawPauseOverlay() {
  tft.fillRoundRect(65, 91, 150, 58, 8, BG);
  tft.drawRoundRect(65, 91, 150, 58, 8, YELLOW);

  tft.setTextSize(2);
  tft.setTextColor(YELLOW);
  tft.setCursor(105, 101);
  tft.print("PAUSED");

  tft.setTextSize(1);
  tft.setTextColor(WHITE);
  tft.setCursor(86, 127);
  tft.print("SELECT TO RESUME");
}

void brFillBricks() {
  brRemaining = 0;

  for (int r = 0; r < BR_ROWS; r++) {
    for (int c = 0; c < BR_COLS; c++) {
      brBricks[r][c] = true;
      brRemaining++;
    }
  }
}

void brResetBall() {
  brBallX = brPaddleX + BR_PADDLE_W / 2;
  brBallY = BR_PADDLE_Y - BR_BALL_R - 2;

  brBallVX = (random(0, 2) == 0) ? -2.25f : 2.25f;
  brBallVY = -2.8f - (brLevel - 1) * 0.25f;

  brBallAttached = true;
}

void brStartGame() {
  brScore = 0;
  brLives = 3;
  brLevel = 1;

  brPaddleX = (280 - BR_PADDLE_W) / 2;
  brOldPaddleX = brPaddleX;

  brFillBricks();
  brResetBall();

  brPaused = false;
  brLastFrame = millis();
  brLastMoveInput = 0;

  currentScreen = BREAKO_GAME;

  brDrawField();
}

void brHandlePaddleInput() {
  if (currentScreen != BREAKO_GAME || brPaused) {
    return;
  }

  bool leftHeld =
    buttonState[KEY_LEFT].stable == LOW;

  bool rightHeld =
    buttonState[KEY_RIGHT].stable == LOW;

  // No movement if both or neither direction is held.
  if (leftHeld == rightHeld) {
    return;
  }

 const unsigned long moveInterval =
    settingSensitivity == 0 ? 50 :
    settingSensitivity == 1 ? 35 : 25;

const int moveStep =
    settingSensitivity == 0 ? 7 :
    settingSensitivity == 1 ? 10 : 13;

unsigned long now = millis();

if (brLastMoveInput != 0 &&
    now - brLastMoveInput < moveInterval) {
  return;
}

  brLastMoveInput = now;

  brOldPaddleX = brPaddleX;

  brPaddleX += leftHeld ? -moveStep : moveStep;

  brPaddleX = constrain(
    brPaddleX,
    3,
    280 - BR_PADDLE_W - 3
  );

  if (brPaddleX != brOldPaddleX) {
    // Erase only the old paddle position.
    tft.fillRect(
      brOldPaddleX - 1,
      BR_PADDLE_Y - 1,
      BR_PADDLE_W + 2,
      BR_PADDLE_H + 3,
      BG
    );

    brDrawPaddle();

    // Keep the attached ball above the paddle.
    if (brBallAttached) {
      tft.fillCircle(
        (int)brBallX,
        (int)brBallY,
        BR_BALL_R + 1,
        BG
      );

      brBallX = brPaddleX + BR_PADDLE_W / 2;
      brBallY = BR_PADDLE_Y - BR_BALL_R - 2;

      brDrawBall();
    }
  }
}

void brDrawGameOver() {
  currentScreen = BREAKO_OVER;

  // Save the best score.
  if (brScore > brBest) {
    brBest = brScore;
    preferences.putInt("brBest", brBest);
  }

  tft.fillScreen(BG);
  tft.drawRoundRect(3, 3, 274, 234, 6, RED);

  tft.setTextSize(3);
  tft.setTextColor(RED);
  tft.setCursor(55, 55);
  tft.print("GAME OVER");

  tft.setTextSize(2);
  tft.setTextColor(WHITE);
  tft.setCursor(75, 108);
  tft.print("SCORE: ");
  tft.print(brScore);

  tft.setCursor(75, 140);
  tft.setTextColor(YELLOW);
  tft.print("BEST: ");
  tft.print(brBest);

  tft.setTextSize(1);
  tft.setTextColor(CYAN);

  tft.setCursor(55, 195);
  tft.print("SELECT: RETRY");

  tft.setCursor(55, 212);
  tft.print("BACK: BREAKO MENU");
}

void brNextLevel() {
  brLevel++;

  brFillBricks();

  brBallVX *= 1.08f;
  brBallVY *= 1.08f;

  brBallX = brPaddleX + BR_PADDLE_W / 2;
  brBallY = BR_PADDLE_Y - BR_BALL_R - 2;

  brBallAttached = true;

  brDrawField();
}

void brUpdateGame() {
  // Ball waits on the paddle until UP is pressed.
  if (brBallAttached) {
    brBallX = brPaddleX + BR_PADDLE_W / 2;
    brBallY = BR_PADDLE_Y - BR_BALL_R - 2;

    brOldBallX = brBallX;
    brOldBallY = brBallY;

    return;
  }

  brOldBallX = brBallX;
  brOldBallY = brBallY;

  brBallX += brBallVX;
  brBallY += brBallVY;

  // Left and right wall collision.
  if (brBallX <= BR_BALL_R + 1) {
    brBallX = BR_BALL_R + 1;
    brBallVX = fabsf(brBallVX);
  }

  if (brBallX >= 279 - BR_BALL_R) {
    brBallX = 279 - BR_BALL_R;
    brBallVX = -fabsf(brBallVX);
  }

  // Top wall collision.
  if (brBallY <= 40 + BR_BALL_R) {
    brBallY = 40 + BR_BALL_R;
    brBallVY = fabsf(brBallVY);
  }

  // Paddle collision.
  if (brBallVY > 0 &&
      brBallY + BR_BALL_R >= BR_PADDLE_Y &&
      brBallY - BR_BALL_R <= BR_PADDLE_Y + BR_PADDLE_H &&
      brBallX >= brPaddleX - BR_BALL_R &&
      brBallX <= brPaddleX + BR_PADDLE_W + BR_BALL_R) {

    brBallY = BR_PADDLE_Y - BR_BALL_R - 1;

    float hit =
      (brBallX - (brPaddleX + BR_PADDLE_W / 2.0f)) /
      (BR_PADDLE_W / 2.0f);

    brBallVX = hit * 3.5f;

    if (fabsf(brBallVX) < 0.9f) {
      brBallVX = (brBallVX < 0) ? -0.9f : 0.9f;
    }

    brBallVY = -fabsf(brBallVY);
  }

  // Brick collision: one brick removed per impact.
  bool hitBrick = false;

  for (int r = 0; r < BR_ROWS && !hitBrick; r++) {
    for (int c = 0; c < BR_COLS && !hitBrick; c++) {
      if (!brBricks[r][c]) {
        continue;
      }

      int x = BR_BRICK_X + c * (BR_BRICK_W + BR_BRICK_GAP);
      int y = BR_BRICK_Y + r * (BR_BRICK_H + 5);

      if (brBallX + BR_BALL_R >= x &&
          brBallX - BR_BALL_R <= x + BR_BRICK_W &&
          brBallY + BR_BALL_R >= y &&
          brBallY - BR_BALL_R <= y + BR_BRICK_H) {

        brBricks[r][c] = false;
        brRemaining--;

        brScore += (BR_ROWS - r) * 1;

        tft.fillRect(
          x - 1, y - 1,
          BR_BRICK_W + 2,
          BR_BRICK_H + 2,
          BG
        );

        brBallVY = -brBallVY;
        hitBrick = true;
      }
    }
  }

  // Ball missed the paddle.
  if (brBallY > 244) {
    brLives--;

    brDrawHud();

    if (brLives <= 0) {
      brDrawGameOver();
      return;
    }

    brResetBall();

    brDrawPaddle();
    brDrawBall();

    return;
  }

  // All bricks cleared.
  if (brRemaining == 0) {
    brNextLevel();
    return;
  }

  // Erase old ball position and draw new position.
  tft.fillCircle(
    (int)brOldBallX,
    (int)brOldBallY,
    BR_BALL_R + 1,
    BG
  );

  brDrawPaddle();
  brDrawBall();

  if (hitBrick) {
    brDrawHud();
  }
}

// ---------------- ARDUINO SETUP ----------------

void setup() {
  Serial.begin(115200);

  // Battery ADC is disabled for this ESP32-C3 build.
  // Do not connect the resistor-divider midpoint to GPIO8.

  SPI.begin(TFT_SCK, -1, TFT_MOSI, TFT_CS);

  tft.init(240, 280);
  tft.setRotation(1);
  tft.invertDisplay(true);
  tft.setSPISpeed(40000000);

  Serial.printf(
    "Free heap before framebuffer: %u bytes\n",
    ESP.getFreeHeap()
  );

  // Allocate one 280 x 40 RGB565 canvas (22,400 bytes).
  fbCanvas = new GFXcanvas16(FB_SCREEN_W, FB_BAND_H);

  if (fbCanvas == nullptr ||
      fbCanvas->getBuffer() == nullptr) {

    Serial.println("ERROR: Partial framebuffer allocation failed!");

    tft.fillScreen(RED);
    tft.setTextColor(WHITE);
    tft.setTextSize(2);
    tft.setCursor(20, 90);
    tft.println("BUFFER ERROR");

    while (true) {
      delay(1000);
    }
  }

  Serial.printf(
    "Partial framebuffer allocated: %u bytes\n",
    FB_SCREEN_W * FB_BAND_H * 2
  );

  Serial.printf(
    "Free heap after framebuffer: %u bytes\n",
    ESP.getFreeHeap()
  );

  setupButtons();

  preferences.begin("snake", false);
  loadConsoleSettings();

  highScore = preferences.getUInt("best", 0);
  fbBestScore = preferences.getUInt("fbBest", 0);
  ssBestKills = preferences.getUInt("ssBest", 0);

  // Load Breako high score.
  brBest = preferences.getInt("brBest", 0);

  randomSeed(esp_random());

  drawHomeScreen();

Serial.println("Gaming console ready - ESP32-C3 SuperMini.");
}



// ---------------- ARDUINO LOOP ----------------

void loop() {
  updateButtons();

  ssHandleMovementInput();
  brHandlePaddleInput();

  switch (currentScreen) {
        
        // ---------------- HOME SCREEN ----------------

    case HOME_SCREEN:

      if (wasPressed(KEY_SELECT)) {
        currentScreen = MAIN_MENU;
        drawMenu();
      }

      break;

    // ---------------- MAIN MENU ----------------

    case MAIN_MENU:

  // LEFT / RIGHT navigation
  if (wasPressed(KEY_LEFT) &&
      (mainMenuSelection % 2) == 1 &&
      mainMenuSelection < 4) {

    mainMenuSelection--;

  } else if (wasPressed(KEY_RIGHT) &&
             (mainMenuSelection % 2) == 0 &&
             mainMenuSelection < 4) {

    mainMenuSelection++;

  }

  // UP navigation
  else if (wasPressed(KEY_UP)) {

    if (mainMenuSelection >= 2 &&
        mainMenuSelection <= 3) {

      mainMenuSelection -= 2;

    } else if (mainMenuSelection == 4) {

      mainMenuSelection = 2;
    }
  }

  // DOWN navigation
  else if (wasPressed(KEY_DOWN)) {

    if (mainMenuSelection <= 1) {

      mainMenuSelection += 2;

    } else if (mainMenuSelection == 2 ||
               mainMenuSelection == 3) {

      mainMenuSelection = 4;
    }
  }

  if (wasPressed(KEY_LEFT) ||
      wasPressed(KEY_RIGHT) ||
      wasPressed(KEY_UP) ||
      wasPressed(KEY_DOWN)) {

    drawMenu();
  }

  // SELECT
  if (wasPressed(KEY_SELECT)) {

    if (mainMenuSelection == 0) {

      snakeMenuSelection = 0;
      currentScreen = SNAKE_MENU;
      drawSnakeMenu();

    } else if (mainMenuSelection == 1) {

      flappyMenuSelection = 0;
      currentScreen = FLAPPY_MENU;
      drawFlappyMenu();

    } else if (mainMenuSelection == 2) {

      ssMenuSelection = 0;
      currentScreen = SPACE_MENU;
      ssDrawMenu();

    } else if (mainMenuSelection == 3) {

      brMenuSelection = 0;
      currentScreen = BREAKO_MENU;
      brDrawMenu();

    } else if (mainMenuSelection == 4) {

      settingsSelection = 0;
      currentScreen = SETTINGS_MENU;
      drawSettingsMenu();
    }
  }

  
  if (wasPressed(KEY_BACK)) {

  currentScreen = HOME_SCREEN;
  drawHomeScreen();

}

  break;

    // ---------------- SNAKE MENU ----------------

    case SNAKE_MENU:

      if (wasPressed(KEY_UP) || wasPressed(KEY_DOWN)) {
        snakeMenuSelection = 1 - snakeMenuSelection;
        drawSnakeMenu();
      }

      if (wasPressed(KEY_SELECT)) {
        if (snakeMenuSelection == 0) {
          startSnakeGame();
        } else {
          currentScreen = HIGH_SCORE_SCREEN;
          drawHighScore();
        }
      }
if (wasPressed(KEY_BACK)) {

  currentScreen = MAIN_MENU;
  drawMenu();

}

break;

    // ---------------- SNAKE HIGH SCORE ----------------

    case HIGH_SCORE_SCREEN:

      if (wasPressed(KEY_BACK) || wasPressed(KEY_SELECT)) {
        currentScreen = SNAKE_MENU;
        drawSnakeMenu();
      }

      break;

    // ---------------- SNAKE GAME ----------------

   case SNAKE_GAME:

  if (wasPressed(KEY_BACK)) {
    snakePaused = false;
    currentScreen = SNAKE_MENU;
    drawSnakeMenu();
    break;
  }

  if (wasPressed(KEY_SELECT)) {
    snakePaused = !snakePaused;

    if (snakePaused) {
      drawSnakePauseOverlay();
    } else {
      lastMove = millis();
      drawSnakeGame();
    }
  }

  if (!snakePaused) {
    changeSnakeDirection();
    updateSnakeGame();
  }

  break;

     
    // ---------------- SNAKE GAME OVER ----------------

    case GAME_OVER:

      if (wasPressed(KEY_SELECT)) {
        startSnakeGame();

      } else if (wasPressed(KEY_BACK)) {
        currentScreen = SNAKE_MENU;
        drawSnakeMenu();
      }

      break;

    // ---------------- FLAPPY MENU ----------------

    case FLAPPY_MENU:

      if (wasPressed(KEY_UP) || wasPressed(KEY_DOWN)) {
        flappyMenuSelection = 1 - flappyMenuSelection;
        drawFlappyMenu();
      }

      if (wasPressed(KEY_SELECT)) {
        if (flappyMenuSelection == 0) {
          fbResetGame();
        } else {
          currentScreen = FLAPPY_HIGH_SCORE;
          drawFlappyHighScore();
        }
      }

      if (wasPressed(KEY_BACK)) {
        currentScreen = MAIN_MENU;
        drawMenu();
      }

      break;

    // ---------------- FLAPPY HIGH SCORE ----------------

    case FLAPPY_HIGH_SCORE:

      if (wasPressed(KEY_BACK) || wasPressed(KEY_SELECT)) {
        currentScreen = FLAPPY_MENU;
        drawFlappyMenu();
      }

      break;

    // ---------------- FLAPPY TITLE ----------------

    case FLAPPY_TITLE:

      if (wasPressed(KEY_SELECT)) {
        fbResetGame();

      } else if (wasPressed(KEY_UP)) {
        fbResetGame();
        fbBirdVelocity =
    settingSensitivity == 0 ? -2.8f :
    settingSensitivity == 1 ? -3.2f : -3.7f;

      } else if (wasPressed(KEY_BACK)) {
        currentScreen = MAIN_MENU;
        drawMenu();
      }

      break;

    // ---------------- FLAPPY GAME ----------------

    case FLAPPY_GAME:

  if (wasPressed(KEY_BACK)) {
    fbPaused = false;
    currentScreen = FLAPPY_MENU;
    drawFlappyMenu();
    break;
  }

  if (wasPressed(KEY_SELECT)) {
    fbPaused = !fbPaused;

    if (fbPaused) {
      fbDrawPauseOverlay();
    } else {
      fbLastFrame = millis();
      fbRenderGame();
    }
  }

  if (!fbPaused) {

    if (wasPressed(KEY_UP)) {
      fbBirdVelocity =
    settingSensitivity == 0 ? -2.8f :
    settingSensitivity == 1 ? -3.2f : -3.7f;
    }

    if (millis() - fbLastFrame >= FB_FRAME_MS) {
      fbLastFrame = millis();

      fbUpdateGame();

      if (currentScreen == FLAPPY_GAME) {
        fbRenderGame();
      } else {
        fbDrawGameOver();
      }
    }
  }

  break;

    // ---------------- FLAPPY GAME OVER ----------------

    case FLAPPY_OVER:

      if (wasPressed(KEY_SELECT)) {
        fbResetGame();

      } else if (wasPressed(KEY_BACK)) {
        currentScreen = FLAPPY_MENU;
        drawFlappyMenu();
      }

      break;

    // ---------------- SPACE SHOOTER MENU ----------------

    case SPACE_MENU:

      if (wasPressed(KEY_UP) || wasPressed(KEY_DOWN)) {
        ssMenuSelection = 1 - ssMenuSelection;
        ssDrawMenu();
      }

      if (wasPressed(KEY_SELECT)) {
        if (ssMenuSelection == 0) {
          ssStartGame();
        } else {
          currentScreen = SPACE_HIGH_SCORE;
          ssDrawHighScore();
        }
      }

      if (wasPressed(KEY_BACK)) {
        currentScreen = MAIN_MENU;
        drawMenu();
      }

      break;

    // ---------------- SPACE SHOOTER HIGH SCORE ----------------

    case SPACE_HIGH_SCORE:

      if (wasPressed(KEY_BACK) || wasPressed(KEY_SELECT)) {
        currentScreen = SPACE_MENU;
        ssDrawMenu();
      }

      break;

    // ---------------- SPACE SHOOTER GAME ----------------

    case SPACE_GAME:

      if (wasPressed(KEY_BACK)) {
        ssPaused = false;
        currentScreen = SPACE_MENU;
        ssDrawMenu();
        break;
      }

      if (wasPressed(KEY_SELECT)) {
        ssPaused = !ssPaused;
        ssDrawGame();
      }

      if (!ssPaused &&
          millis() - ssLastFrame >= 35) {

        ssLastFrame = millis();

        ssUpdateGame();

        if (currentScreen == SPACE_GAME) {
          ssDrawGame();
        }
      }

      break;

    // ---------------- SPACE SHOOTER GAME OVER ----------------

    case SPACE_OVER:

      if (wasPressed(KEY_SELECT)) {
        ssStartGame();

      } else if (wasPressed(KEY_BACK)) {
        currentScreen = SPACE_MENU;
        ssDrawMenu();
      }

      break;

    // ---------------- BREAKO MENU ----------------

    case BREAKO_MENU:

      if (wasPressed(KEY_UP) || wasPressed(KEY_DOWN)) {
        brMenuSelection = 1 - brMenuSelection;
        brDrawMenu();
      }

      if (wasPressed(KEY_SELECT)) {

        if (brMenuSelection == 0) {
          brStartGame();

        } else {
          currentScreen = BREAKO_HIGH_SCORE;
          brDrawHighScore();
        }
      }

      if (wasPressed(KEY_BACK)) {
        currentScreen = MAIN_MENU;
        drawMenu();
      }

      break;

    // ---------------- BREAKO HIGH SCORE ----------------

    case BREAKO_HIGH_SCORE:

      if (wasPressed(KEY_BACK) || wasPressed(KEY_SELECT)) {
        currentScreen = BREAKO_MENU;
        brDrawMenu();
      }

      break;

    // ---------------- BREAKO GAME ----------------

    case BREAKO_GAME:

      // BACK returns to the Breako menu.
      if (wasPressed(KEY_BACK)) {
        brPaused = false;
        currentScreen = BREAKO_MENU;
        brDrawMenu();
        break;
      }

      // SELECT toggles pause/resume.
      if (wasPressed(KEY_SELECT)) {
        brPaused = !brPaused;

        if (brPaused) {
          brDrawPauseOverlay();
        } else {
          brDrawField();
        }
      }

      // UP launches the ball when attached to the paddle.
      if (!brPaused &&
          brBallAttached &&
          wasPressed(KEY_UP)) {

        brBallAttached = false;
        brBallVY = -fabsf(brBallVY);
      }

      // Update the game only when it is not paused.
      if (!brPaused &&
          millis() - brLastFrame >= 16) {

        brLastFrame = millis();
        brUpdateGame();
      }

      break;

    // ---------------- BREAKO GAME OVER ----------------

    case BREAKO_OVER:

      if (wasPressed(KEY_SELECT)) {
        brStartGame();

      } else if (wasPressed(KEY_BACK)) {
        currentScreen = BREAKO_MENU;
        brDrawMenu();
      }

      break;
  

  // ---------------- SETTINGS MENU ----------------

case SETTINGS_MENU:

  // Move through settings
  if (wasPressed(KEY_UP)) {

    settingsSelection--;

    if (settingsSelection < 0) {
      settingsSelection = SETTINGS_ITEM_COUNT - 1;
    }

    drawSettingsMenu();
  }

  if (wasPressed(KEY_DOWN)) {

    settingsSelection++;

    if (settingsSelection >= SETTINGS_ITEM_COUNT) {
      settingsSelection = 0;
    }

    drawSettingsMenu();
  }

  // Change sensitivity
  if (settingsSelection == 0) {

    if (wasPressed(KEY_LEFT)) {

      if (settingSensitivity > 0) {
        settingSensitivity--;
      }

      saveConsoleSettings();
      drawSettingsMenu();
    }

    if (wasPressed(KEY_RIGHT)) {

      if (settingSensitivity < 2) {
        settingSensitivity++;
      }

      saveConsoleSettings();
      drawSettingsMenu();
    }
  }

  // Change screen timeout
  if (settingsSelection == 1) {

    if (wasPressed(KEY_LEFT)) {

      if (settingScreenTimeout > 0) {
        settingScreenTimeout--;
      }

      saveConsoleSettings();
      drawSettingsMenu();
    }

    if (wasPressed(KEY_RIGHT)) {

      if (settingScreenTimeout < 3) {
        settingScreenTimeout++;
      }

      saveConsoleSettings();
      drawSettingsMenu();
    }
  }

  // Open Reset High Scores confirmation
if (settingsSelection == 2 &&
    wasPressed(KEY_SELECT)) {

  currentScreen = RESET_CONFIRM;
  drawResetConfirmation();
}

// Open About Console
if (settingsSelection == 3 &&
    wasPressed(KEY_SELECT)) {

  currentScreen = ABOUT_CONSOLE;
  drawAboutConsole();
}
  // Back to main menu
  if (wasPressed(KEY_BACK)) {

    currentScreen = MAIN_MENU;
    drawMenu();
  }

  break;

  case ABOUT_CONSOLE:

  if (wasPressed(KEY_BACK) || wasPressed(KEY_SELECT)) {
    currentScreen = SETTINGS_MENU;
    drawSettingsMenu();
  }

  break;

  case RESET_CONFIRM:

  // Confirm reset
  if (wasPressed(KEY_SELECT)) {

    resetAllHighScores();

    currentScreen = SETTINGS_MENU;
    drawSettingsMenu();
  }

  // Cancel reset
  if (wasPressed(KEY_BACK)) {

    currentScreen = SETTINGS_MENU;
    drawSettingsMenu();
  }

  break;
}
}