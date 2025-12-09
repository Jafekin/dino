/*
 * @Author        陈佳辉 1946847867@qq.com
 * @Date          2023-02-27 11:10:54
 * @LastEditTime  2025-12-09 14:32:15
 * @Description   
 * 
 */
#include <LiquidCrystal.h>

#include "SCoop.h"  //添加了多线程库进行多线程操作

namespace {
constexpr uint8_t kCols = 16;
constexpr uint8_t kRows = 2;
constexpr uint8_t kScoreColumn = 13;
constexpr uint8_t kScoreRow = 0;
constexpr uint8_t kGroundRow = 1;
constexpr uint8_t kAirRow = 0;
constexpr uint8_t kMinPlayColumn = 1;
constexpr uint8_t kMaxPlayColumn = 8;

constexpr int kJumpBaseHold = 2500;
constexpr int kJumpMinHold = 1000;
constexpr int kSpeedBase = 800;
constexpr int kSpeedMin = 300;
constexpr int kMeteorBase = 3000;
constexpr int kMeteorMin = 1000;

constexpr uint8_t kGlyphDino = 1;
constexpr uint8_t kGlyphDinoDuck = 2;
constexpr uint8_t kGlyphErase = 3;
constexpr uint8_t kGlyphCactus = 4;
constexpr uint8_t kGlyphDoor = 5;
constexpr uint8_t kGlyphMeteor = 6;
constexpr uint8_t kGlyphMeteorWarn = 7;
}  // namespace

enum class Button : uint8_t { none, select, up, down, left, right };

LiquidCrystal lcd(8, 9, 4, 5, 6, 7);

namespace Glyphs {
// “恐龙”
byte Dinosaur[] = {0x07, 0x07, 0x06, 0x17, 0x16, 0x16, 0x1E, 0x0A};
// “趴下的恐龙”
byte Get_down[] = {0x00, 0x00, 0x03, 0x13, 0x16, 0x17, 0x1E, 0x0A};
// 清空
byte Clear[] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
// “仙人掌”
byte Cactus[] = {0x14, 0x15, 0x1D, 0x05, 0x07, 0x14, 0x1C, 0x04};
// 火圈
byte Door[] = {0x03, 0x05, 0x09, 0x11, 0x11, 0x11, 0x11, 0x11};
// 警示
byte Meteor_pre[] = {0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x00, 0x04};
// 流星
byte Meteor[] = {0x04, 0x0E, 0x1F, 0x1F, 0x0E, 0x0E, 0x04, 0x04};
}  // namespace Glyphs

struct GameState {
  volatile int move = 16;           // 障碍物位置
  volatile int score = 0;           // 得分
  volatile int speed = kSpeedBase;  // 障碍物移速
  volatile int meteorAddress = 0;   // 流星下坠位置
  volatile int height = 1;          // 小恐龙高度
  volatile int location = 3;        // 小恐龙位置
};

GameState game;

void drawGlyph(uint8_t column, uint8_t row, uint8_t glyph) {
  lcd.setCursor(column, row);
  lcd.write(glyph);
}

void clearCell(uint8_t column, uint8_t row) {
  drawGlyph(column, row, kGlyphErase);
}

void updateScoreDisplay() {
  lcd.setCursor(kScoreColumn, kScoreRow);
  lcd.print(game.score);
}

void resetGameState() {
  game.move = kCols - 1;
  game.score = 0;
  game.speed = kSpeedBase;
  game.meteorAddress = 0;
  game.height = 1;
  game.location = 3;
  updateScoreDisplay();
}

Button readButton() {
  int adcData = analogRead(0);
  if (adcData < 60) {
    return Button::right;
  } else if (adcData < 200) {
    return Button::up;
  } else if (adcData < 400) {
    return Button::down;
  } else if (adcData < 600) {
    return Button::left;
  } else if (adcData < 800) {
    return Button::select;
  }
  return Button::none;
}

void loadCustomGlyphs() {
  lcd.createChar(kGlyphDino, Glyphs::Dinosaur);  // 自定义字符并编号
  lcd.createChar(kGlyphDinoDuck, Glyphs::Get_down);
  lcd.createChar(kGlyphErase, Glyphs::Clear);
  lcd.createChar(kGlyphCactus, Glyphs::Cactus);
  lcd.createChar(kGlyphDoor, Glyphs::Door);
  lcd.createChar(kGlyphMeteor, Glyphs::Meteor);
  lcd.createChar(kGlyphMeteorWarn, Glyphs::Meteor_pre);
}

// 小恐龙死亡画面
void die() {
  lcd.clear();
  lcd.setCursor(4, 0);
  lcd.print("YOU LOST!");
  lcd.setCursor(2, 1);
  lcd.print("YOUR GRADE:");
  lcd.setCursor(kScoreColumn, 1);
  lcd.print(game.score);
  while (true) {
    yield();
  }  // 结束程序
}

// 定义线程1，小恐龙动作机制
defineTaskLoop(scoopTask1) {
  int stopTime = kJumpBaseHold;
  stopTime = stopTime - game.score;  // 滞空时间随分数的提高减少
  if (stopTime <= kJumpMinHold) {    // 滞空时间兜底
    stopTime = kJumpMinHold;
  }
  Button key = readButton();  // 读取按键
  if (game.location <= kMaxPlayColumn &&
      game.location >= kMinPlayColumn) {  // 限制恐龙在前8列移动
    if (key == Button::up) {              // UP时跳跃
      game.height = 2;
      clearCell(game.location - 1, kGroundRow);
      drawGlyph(game.location - 1, kAirRow, kGlyphDino);
      sleep(stopTime);  // 滞空
      clearCell(game.location - 1, kAirRow);
      drawGlyph(game.location - 1, kGroundRow, kGlyphDino);
      game.height = 1;

    } else if (key == Button::down) {  // 下滑
      game.height = 0;
      drawGlyph(game.location - 1, kGroundRow, kGlyphDinoDuck);
      sleep(stopTime);  // 滑铲时间
      drawGlyph(game.location - 1, kGroundRow, kGlyphDino);
      game.height = 1;
    } else if (key == Button::right && game.location < kMaxPlayColumn) {
      clearCell(game.location - 1, kGroundRow);
      game.location++;  // 右移
      drawGlyph(game.location - 1, kGroundRow, kGlyphDino);
    } else if (key == Button::left && game.location > kMinPlayColumn) {
      clearCell(game.location - 1, kGroundRow);
      game.location--;  // 左移
      drawGlyph(game.location - 1, kGroundRow, kGlyphDino);
    } else {
      drawGlyph(game.location - 1, kGroundRow, kGlyphDino);
    }
  }
  sleep(200);
}

// 定义线程2，障碍物机制
defineTaskLoop(scoopTask2) {
  game.speed = game.speed - game.score;  // 障碍物移速随得分的提高而加快
  if (game.speed <= kSpeedMin) {         // 障碍物移速兜底
    game.speed = kSpeedMin;
  }
  game.move = kCols - 1;  // 初始化，障碍物从最右端出现
  int decide = random(1, 10000);  // 随机数生成从而达到障碍物随机出现的效果
  switch (decide % 4) {  // 根据得到的随机数随机生成4种障碍物
    case 0:
      while (game.move >= 0) {  // 小于零即结束
        if (game.location == game.move && game.height != 2) {  // 死亡条件
          die();
        }
        if (game.move > 0) {
          lcd.setCursor(game.move, kGroundRow);
          lcd.write(kGlyphErase);
          lcd.setCursor(game.move - 1, kGroundRow);
          lcd.write(kGlyphCactus);
          game.move--;  // 障碍物移动
          sleep(game.speed);

        } else if (game.move == 0) {
          lcd.setCursor(0, kGroundRow);
          lcd.write(kGlyphErase);
          game.score++;  // 越过障碍物则加分
          break;
        }
      }
      break;
    case 1:
      while (game.move >= 2) {
        bool hitLeft = (game.location == game.move - 2) && (game.height == 1);
        bool hitRight = (game.location == game.move) && (game.height != 2);
        if (hitLeft || hitRight) {  // 死亡
          die();
        }
        if (game.move > 2) {
          lcd.setCursor(game.move - 2, kGroundRow);
          lcd.write(kGlyphErase);
          lcd.setCursor(game.move, kGroundRow);
          lcd.write(kGlyphErase);
          lcd.setCursor(game.move - 3, kGroundRow);
          lcd.write(kGlyphDoor);
          lcd.setCursor(game.move - 1, kGroundRow);
          lcd.write(kGlyphCactus);
          game.move--;  // 障碍物移动
          sleep(game.speed);

        } else if (game.move == 2) {
          lcd.setCursor(0, kGroundRow);
          lcd.write(kGlyphErase);
          lcd.setCursor(2, kGroundRow);
          lcd.write(kGlyphErase);
          lcd.setCursor(1, kGroundRow);
          lcd.write(kGlyphCactus);
          game.score++;  // 越过障碍物则加分
          updateScoreDisplay();
          sleep(game.speed);
          lcd.setCursor(0, kGroundRow);
          lcd.write(kGlyphCactus);
          lcd.setCursor(1, kGroundRow);
          lcd.write(kGlyphErase);
          sleep(game.speed);
          lcd.setCursor(0, kGroundRow);
          lcd.write(kGlyphErase);
          game.score++;  // 越过障碍物则加分
          break;
        }
      }
      break;
    case 2:
      while (game.move >= 1) {
        if ((game.location == game.move || game.location == game.move - 1) &&
            game.height != 2) {  // 死亡
          die();
        }
        if (game.move > 1) {
          lcd.setCursor(game.move, kGroundRow);
          lcd.write(kGlyphErase);
          lcd.setCursor(game.move - 1, kGroundRow);
          lcd.write(kGlyphCactus);
          lcd.setCursor(game.move - 2, kGroundRow);
          lcd.write(kGlyphCactus);
          game.move--;
          sleep(game.speed);

        } else if (game.move == 1) {
          lcd.setCursor(1, kGroundRow);
          lcd.write(kGlyphErase);
          game.score++;
          updateScoreDisplay();
          sleep(game.speed);
          lcd.setCursor(0, kGroundRow);
          lcd.write(kGlyphErase);
          game.score++;
          break;
        }
      }
      break;
    case 3:
      while (game.move >= 0) {
        if (game.location == game.move && game.height == 1) {
          die();
        }
        if (game.move > 0) {
          lcd.setCursor(game.move, kGroundRow);
          lcd.write(kGlyphErase);
          lcd.setCursor(game.move - 1, kGroundRow);
          lcd.write(kGlyphDoor);
          game.move--;
          sleep(game.speed);

        } else if (game.move == 0) {
          lcd.setCursor(0, kGroundRow);
          lcd.write(kGlyphErase);
          game.score++;
          break;
        }
      }
      break;
    default:
      break;
  }
  updateScoreDisplay();  // 在左上角打印出分数
}

// 设置线程3，流星坠落
defineTaskLoop(scoopTask3) {
  int meteorSpeed = kMeteorBase;                 // 流星下落速度
  meteorSpeed = meteorSpeed - (game.score * 2);  // 速度随分数增大而加快
  if (meteorSpeed <= kMeteorMin) {               // 兜底
    meteorSpeed = kMeteorMin;
  }
  game.meteorAddress =
      random(kMinPlayColumn, kMaxPlayColumn + 1);  // 随机获取下坠地点
  lcd.setCursor(game.meteorAddress - 1, kAirRow);
  lcd.write(kGlyphMeteorWarn);  // 显示警告
  sleep(meteorSpeed);
  if (game.location == game.meteorAddress) {  // 判定死亡
    die();
  }
  lcd.setCursor(game.meteorAddress - 1, kAirRow);  // 坠落
  lcd.write(kGlyphErase);
  lcd.setCursor(game.meteorAddress - 1, kGroundRow);
  lcd.write(kGlyphMeteor);
  sleep((meteorSpeed / 4));
  game.score++;          // 躲过流星，得分
  updateScoreDisplay();  // 及时显示分数
  lcd.setCursor(game.meteorAddress - 1, kGroundRow);
  lcd.write(kGlyphErase);  // 清除
}

void setup() {
  lcd.begin(kCols, kRows);  // 初始化显示参数
  lcd.clear();
  loadCustomGlyphs();

  randomSeed(analogRead(0));  // 设置随机数种子
  resetGameState();           // 参数初始化
  drawGlyph(game.location - 1, kGroundRow, kGlyphDino);

  mySCoop.start();  // 开始多线程
}

void loop() {
  yield();  // 将控制权传递给其他线程，从而进行多线程操作
}