#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Wire.h>

#include "MPU6050.h"

// ===================== OLED CONFIG =====================
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define OLED_ADDR 0x3C
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// ===================== MPU6050 CONFIG =====================
MPU6050 mpu(Wire);

// ===================== CELL TYPES =====================
#define EMPTY 0
#define WALL 1
#define WATER 2

// ===================== GRID CONFIG =====================
#define GRID_W 128
#define GRID_H 64

uint8_t gridA[GRID_H][GRID_W];
uint8_t gridB[GRID_H][GRID_W];

uint8_t (*grid)[GRID_W] = gridA;
uint8_t (*newGrid)[GRID_W] = gridB;

// Gravity vector (float, normalized)
float gx = 0.0f;
float gy = 1.0f;

// ===================== SETUP =====================
void setup() {
  Serial.begin(115200);
  Wire.begin();

  // OLED init
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("SSD1306 init failed");
    for (;;);
  }
  display.clearDisplay();
  display.display();

  // MPU init
  if (mpu.begin() != 0) Serial.println("MPU6050 init failed");
  mpu.calcOffsets();

  // Init grids
  memset(gridA, 0, sizeof(gridA));
  memset(gridB, 0, sizeof(gridB));

  // Make border walls
  for (int x = 0; x < GRID_W; x++) {
    grid[0][x] = WALL;
    grid[GRID_H - 1][x] = WALL;
  }
  for (int y = 0; y < GRID_H; y++) {
    grid[y][0] = WALL;
    grid[y][GRID_W - 1] = WALL;
  }

  // Fill some initial water inside (example: rectangle)
  for (int y = 10; y < 44; y++) {
    for (int x = 10; x < 100; x++) {
      grid[y][x] = WATER;
    }
  }
}

// ===================== UPDATE GRAVITY =====================
void updateGravity() {
  mpu.update();
  float ax = mpu.getAccX();
  float ay = mpu.getAccY();

  // Normalize vector (ax, ay)
  float len = sqrt(ax * ax + ay * ay);
  if (len > 0.2) {  // ignore tiny noise
    gx = ax / len;
    gy = ay / len;
  } else {
    gx = 0;
    gy = 1;  // default down
  }
}

// ===================== UPDATE GRID =====================
void updateGrid() {
  // Copy walls into new grid
  memset(newGrid, 0, sizeof(gridA));
  for (int x = 0; x < GRID_W; x++) {
    newGrid[0][x] = WALL;
    newGrid[GRID_H - 1][x] = WALL;
  }
  for (int y = 0; y < GRID_H; y++) {
    newGrid[y][0] = WALL;
    newGrid[y][GRID_W - 1] = WALL;
  }

  // Move water
  for (int y = 1; y < GRID_H - 1; y++) {
    for (int x = 1; x < GRID_W - 1; x++) {
      if (grid[y][x] == WATER) {
        int nx = round(x + gx);
        int ny = round(y + gy);

        // Clamp inside walls
        if (nx < 1) nx = 1;
        if (nx >= GRID_W - 1) nx = GRID_W - 2;
        if (ny < 1) ny = 1;
        if (ny >= GRID_H - 1) ny = GRID_H - 2;

        if (grid[ny][nx] == EMPTY && newGrid[ny][nx] == EMPTY) {
          // Move to target
          newGrid[ny][nx] = WATER;
        } else {
          // Try sideways (perpendicular to gravity)
          int sx = -round(gy);
          int sy = round(gx);

          int nx1 = x + sx;
          int ny1 = y + sy;
          int nx2 = x - sx;
          int ny2 = y - sy;

          bool moved = false;
          if (nx1 > 0 && nx1 < GRID_W - 1 && ny1 > 0 && ny1 < GRID_H - 1 &&
              grid[ny1][nx1] == EMPTY && newGrid[ny1][nx1] == EMPTY) {
            newGrid[ny1][nx1] = WATER;
            moved = true;
          } else if (nx2 > 0 && nx2 < GRID_W - 1 && ny2 > 0 &&
                     ny2 < GRID_H - 1 && grid[ny2][nx2] == EMPTY &&
                     newGrid[ny2][nx2] == EMPTY) {
            newGrid[ny2][nx2] = WATER;
            moved = true;
          }

          if (!moved) {
            // Stay in place
            newGrid[y][x] = WATER;
          }
        }
      }
    }
  }

  // Swap buffers
  uint8_t (*tmp)[GRID_W] = grid;
  grid = newGrid;
  newGrid = tmp;
}

// ===================== DRAW =====================
void drawGrid() {
  display.clearDisplay();
  for (int y = 0; y < GRID_H; y++) {
    for (int x = 0; x < GRID_W; x++) {
      if (grid[y][x] == WALL) {
        display.drawPixel(x, y, SSD1306_WHITE);  // walls = solid
      } else if (grid[y][x] == WATER) {
        display.drawPixel(x, y,
                          SSD1306_WHITE);  // water = also white (could invert)
      }
    }
  }
  display.display();
}

// ===================== MAIN LOOP =====================
void loop() {
  updateGravity();
  updateGrid();
  drawGrid();
}
