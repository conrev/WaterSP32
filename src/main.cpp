#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Wire.h>

#include "MPU6050.h"

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define OLED_ADDR 0x3C

#define CELL_AIR 0
#define CELL_WATER 1
#define CELL_WALL 2

int8_t gravity_x = 0;
int8_t gravity_y = 0;
// DISPLAY
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

MPU6050 mpu(Wire);

uint8_t ca_grid[SCREEN_WIDTH][SCREEN_HEIGHT];

// FORWARD DECLARATION

void initialize_grid();
void display_grid();
void render_grid();
void simulate();
void update_gravity();

template <typename T>
int8_t sgn(T val) {
  return (T(0) < val) - (val < T(0));
}

void initialize_grid() {
  memset(ca_grid, 0, sizeof(ca_grid));
  for (size_t i = 0; i < SCREEN_WIDTH; i++) {
    ca_grid[i][0] = CELL_WALL;
    ca_grid[i][SCREEN_HEIGHT - 1] = CELL_WALL;
  }
  for (size_t i = 0; i < SCREEN_HEIGHT; i++) {
    ca_grid[0][i] = CELL_WALL;
    ca_grid[SCREEN_WIDTH - 1][i] = CELL_WALL;
  }

  for (size_t i = 20; i < 50; i++) {
    for (size_t j = 5; j < 30; j++) {
      ca_grid[i][j] = CELL_WATER;
    }
  }
}

void render_grid() {
  display.clearDisplay();

  for (size_t i = 0; i < SCREEN_WIDTH; i++) {
    for (size_t j = 0; j < SCREEN_HEIGHT; j++) {
      if (ca_grid[i][j] != CELL_AIR) {
        display.drawPixel(i, j, SSD1306_WHITE);
      }
    }
  }

  display.display();
}

void simulate() {
  int i_start, i_end, i_step;
  int j_start, j_end, j_step;

  // X iteration
  if (gravity_x > 0) {  // moving right
    i_start = SCREEN_WIDTH - 2;
    i_end = 0;
    i_step = -1;
  } else {  // moving left or no x
    i_start = 1;
    i_end = SCREEN_WIDTH - 1;
    i_step = 1;
  }

  // Y iteration
  if (gravity_y > 0) {  // moving down
    j_start = SCREEN_HEIGHT - 2;
    j_end = 0;
    j_step = -1;
  } else {  // moving up or no y
    j_start = 1;
    j_end = SCREEN_HEIGHT - 1;
    j_step = 1;
  }
  for (int i = i_start; i != i_end; i += i_step) {
    for (int j = j_start; j != j_end; j += j_step) {
      if (ca_grid[i][j] == CELL_WATER) {
        int gx = gravity_x;
        int gy = gravity_y;

        // 1. Primary direction
        int nx = i + gx;
        int ny = j + gy;

        if (nx >= 0 && nx < SCREEN_WIDTH && ny >= 0 && ny < SCREEN_HEIGHT &&
            ca_grid[nx][ny] == CELL_AIR) {
          ca_grid[i][j] = CELL_AIR;
          ca_grid[nx][ny] = CELL_WATER;
          continue;
        }

        // 2. Side spill directions
        // Find perpendicular vectors to (gx,gy)
        // Example: if gx,gy=(0,1) -> sides = (-1,1), (1,1)
        int sx1 = (gy != 0) ? 1 : 0;
        int sy1 = (gx != 0) ? 1 : 0;
        int sx2 = -sx1;
        int sy2 = -sy1;

        // Two options
        int nx1 = i + gx + sx1;
        int ny1 = j + gy + sy1;
        int nx2 = i + gx + sx2;
        int ny2 = j + gy + sy2;

        // Randomize which side to try first
        if (random(0, 2) == 0) {
          if (nx1 >= 0 && nx1 < SCREEN_WIDTH && ny1 >= 0 &&
              ny1 < SCREEN_HEIGHT && ca_grid[nx1][ny1] == CELL_AIR) {
            ca_grid[i][j] = CELL_AIR;
            ca_grid[nx1][ny1] = CELL_WATER;
            continue;
          }
          if (nx2 >= 0 && nx2 < SCREEN_WIDTH && ny2 >= 0 &&
              ny2 < SCREEN_HEIGHT && ca_grid[nx2][ny2] == CELL_AIR) {
            ca_grid[i][j] = CELL_AIR;
            ca_grid[nx2][ny2] = CELL_WATER;
            continue;
          }
        } else {
          if (nx2 >= 0 && nx2 < SCREEN_WIDTH && ny2 >= 0 &&
              ny2 < SCREEN_HEIGHT && ca_grid[nx2][ny2] == CELL_AIR) {
            ca_grid[i][j] = CELL_AIR;
            ca_grid[nx2][ny2] = CELL_WATER;
            continue;
          }
          if (nx1 >= 0 && nx1 < SCREEN_WIDTH && ny1 >= 0 &&
              ny1 < SCREEN_HEIGHT && ca_grid[nx1][ny1] == CELL_AIR) {
            ca_grid[i][j] = CELL_AIR;
            ca_grid[nx1][ny1] = CELL_WATER;
            continue;
          }
        }
      }
    }
  }
}

void update_gravity() {
  // change gravity direction based on orientation from MPU6050
  mpu.update();

  float roll = mpu.getAngleX();   // rotation around X
  float pitch = mpu.getAngleY();  // rotation around Y
  float rollRad = roll * DEG_TO_RAD;
  float pitchRad = pitch * DEG_TO_RAD;
  float gx = -cos(pitchRad) * sin(rollRad);
  float gy = sin(pitchRad);

  if (abs(gx) >= 0.15) gravity_x = 1 * sgn(gx);
  if (abs(gy) >= 0.15) gravity_y = 1 * sgn(gy);
  // if (abs(gy) > abs(gx)) {
  //   gravity_y = 1 * sgn(gy);
  //   gravity_x = 0;
  // } else if (abs(gx) > abs(gy)) {
  //   gravity_x = 1 * sgn(gx);
  //   gravity_y = 0;
  // } else {
  //   gravity_x = 0;
  //   gravity_y = 0;
  // }
}
// SETUP
void setup() {
  Serial.begin(115200);
  Wire.begin();

  // OLED init
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("SSD1306 init failed");
    for (;;);
  }

  // MPU init
  if (mpu.begin() != 0) Serial.println("MPU6050 init failed");
  mpu.calcOffsets();

  // Grid init
  initialize_grid();

  display.clearDisplay();
  display.display();
}

// MAIN LOOP
void loop() {
  update_gravity();
  simulate();
  render_grid();
}