#include "PfdRenderer.h"
#include <Arduino.h>
#include <cmath>
#include <cstdio>

namespace {

void drawPitchLadder(LGFX_Sprite& sprite, const AttitudeData& attitude) {
  constexpr float CX         = 120.0f;
  constexpr float CY         = 120.0f;
  constexpr float PX_PER_DEG = 3.2f;

  float pitchDeg = attitude.pitch * 57.29578f;

  float ux =  cosf(attitude.roll);
  float uy = -sinf(attitude.roll);
  float vx =  sinf(attitude.roll);
  float vy =  cosf(attitude.roll);

  sprite.setClipRect(38, 42, 164, 158);
  sprite.setTextSize(1);
  sprite.setTextColor(TFT_WHITE);

  int centerDeg = ((int)roundf(pitchDeg / 5.0f)) * 5;
  int minDeg    = max(-90, centerDeg - 25);
  int maxDeg    = min( 90, centerDeg + 25);

  for (int deg = minDeg; deg <= maxDeg; deg += 5) {
    if (deg == 0) continue;

    float offsetPx = (pitchDeg - (float)deg) * PX_PER_DEG;
    float rx = CX + vx * offsetPx;
    float ry = CY + vy * offsetPx;

    bool isMajor = (deg % 10 == 0);
    float halfW  = isMajor ? 26.0f : 13.0f;

    float xL = rx - ux * halfW, yL = ry - uy * halfW;
    float xR = rx + ux * halfW, yR = ry + uy * halfW;

    sprite.drawLine((int)xL, (int)yL, (int)xR, (int)yR, TFT_WHITE);

    if (isMajor) {
      float capDir = (deg > 0) ? 4.0f : -4.0f;
      sprite.drawLine((int)xL, (int)yL, (int)(xL + vx * capDir), (int)(yL + vy * capDir), TFT_WHITE);
      sprite.drawLine((int)xR, (int)yR, (int)(xR + vx * capDir), (int)(yR + vy * capDir), TFT_WHITE);

      char lbl[4];
      snprintf(lbl, sizeof(lbl), "%d", abs(deg));

      int lxTxt = (int)(rx - ux * (halfW + 11.0f)) - 6;
      int lyTxt = (int)(ry - uy * (halfW + 11.0f)) - 4;
      sprite.setCursor(lxTxt, lyTxt);
      sprite.print(lbl);

      int rxTxt = (int)(rx + ux * (halfW + 11.0f)) - 6;
      int ryTxt = (int)(ry + uy * (halfW + 11.0f)) - 4;
      sprite.setCursor(rxTxt, ryTxt);
      sprite.print(lbl);
    }

    if (abs(deg) >= 30 && (abs(deg) % 20 == 10)) {
      float chevDir = (deg > 0) ? 10.0f : -10.0f;
      float tipX = rx + vx * chevDir;
      float tipY = ry + vy * chevDir;
      sprite.drawLine((int)(rx - ux * 16.0f), (int)(ry - uy * 16.0f), (int)tipX, (int)tipY, TFT_RED);
      sprite.drawLine((int)(rx + ux * 16.0f), (int)(ry + uy * 16.0f), (int)tipX, (int)tipY, TFT_RED);
    }
  }

  sprite.clearClipRect();
}

} // namespace

void drawPfdFrame(LGFX_Sprite& sprite, const AttitudeData& attitude) {
  if (attitude.isCalibrating) {
    sprite.fillSprite(TFT_BLACK);
    sprite.setTextColor(TFT_YELLOW);
    sprite.setTextSize(2);
    sprite.setCursor(36, 110);
    sprite.print("CALIBRATING...");
    return;
  }

  const uint16_t SKY_COLOR   = sprite.color565(0, 115, 205);
  const uint16_t EARTH_COLOR = sprite.color565(130, 72, 28);
  const uint16_t AMBER_COLOR = sprite.color565(255, 190, 0);

  constexpr float CX         = 120.0f;
  constexpr float CY         = 120.0f;
  constexpr float PX_PER_RAD = 183.35f; // ~3.2 px per degree
  constexpr float PX_PER_DEG = 3.2f;

  // 1. Sky background
  sprite.fillSprite(SKY_COLOR);

  // 2. Rotating & pitching Earth polygon
  float pitchPx = attitude.pitch * PX_PER_RAD;
  float ux =  cosf(attitude.roll);
  float uy = -sinf(attitude.roll);
  float vx =  sinf(attitude.roll);
  float vy =  cosf(attitude.roll);

  float hx = CX + vx * pitchPx;
  float hy = CY + vy * pitchPx;

  constexpr float W = 260.0f;
  constexpr float D = 360.0f;

  int x0 = (int)(hx - ux * W), y0 = (int)(hy - uy * W);
  int x1 = (int)(hx + ux * W), y1 = (int)(hy + uy * W);
  int x2 = (int)(x1 + vx * D), y2 = (int)(y1 + vy * D);
  int x3 = (int)(x0 + vx * D), y3 = (int)(y0 + vy * D);

  sprite.fillTriangle(x0, y0, x1, y1, x2, y2, EARTH_COLOR);
  sprite.fillTriangle(x0, y0, x2, y2, x3, y3, EARTH_COLOR);
  sprite.drawLine(x0, y0, x1, y1, TFT_WHITE);

  // 3. Horizon heading ticks
  float yawDeg = attitude.yaw * 57.29578f;
  int centerHdg = ((int)roundf(yawDeg / 10.0f)) * 10;

  sprite.setTextSize(1);
  sprite.setTextColor(TFT_WHITE);

  for (int deg = centerHdg - 40; deg <= centerHdg + 40; deg += 10) {
    float offsetPx = ((float)deg - yawDeg) * PX_PER_DEG;
    float tx = hx + ux * offsetPx;
    float ty = hy + uy * offsetPx;

    int wrappedDeg  = ((deg % 360) + 360) % 360;
    bool isCardinal = (wrappedDeg % 90 == 0);
    float tickLen   = isCardinal ? 7.0f : ((wrappedDeg % 30 == 0) ? 5.0f : 3.0f);

    sprite.drawLine((int)tx, (int)ty,
                    (int)(tx - vx * tickLen), (int)(ty - vy * tickLen), TFT_WHITE);

    if (isCardinal) {
      const char* dir = (wrappedDeg == 0) ? "N" : (wrappedDeg == 90) ? "E" :
                        (wrappedDeg == 180) ? "S" : "W";
      int lx = (int)(tx - vx * (tickLen + 7.0f)) - 2;
      int ly = (int)(ty - vy * (tickLen + 7.0f)) - 3;
      if (lx >= 4 && lx <= 230 && ly >= 22 && ly <= 228) {
        sprite.setCursor(lx, ly);
        sprite.print(dir);
      }
    }
  }

  // 4. Clipped infinite pitch ladder
  drawPitchLadder(sprite, attitude);

  // 5. Top bank angle scale
  constexpr float ARC_R = 104.0f;
  const int bankTicks[] = { -60, -45, -30, -20, -10, 10, 20, 30, 45, 60 };
  for (int deg : bankTicks) {
    float rad = (-90.0f + deg) * 0.01745329f;
    float ca = cosf(rad), sa = sinf(rad);
    int len = (abs(deg) == 30 || abs(deg) == 60) ? 9 : 5;
    sprite.drawLine((int)(CX + ca * ARC_R), (int)(CY + sa * ARC_R),
                    (int)(CX + ca * (ARC_R - len)), (int)(CY + sa * (ARC_R - len)), TFT_WHITE);
  }
  sprite.fillTriangle(120, (int)(CY - ARC_R + 1), 115, (int)(CY - ARC_R - 6), 125, (int)(CY - ARC_R - 6), TFT_WHITE);

  // 6. Moving bank pointer triangle
  float pRad = -1.5707963f + attitude.roll;
  float px = cosf(pRad), py = sinf(pRad);
  float tx = -py,        ty = px;

  float tipR  = ARC_R - 2.0f;
  float baseR = ARC_R - 10.0f;
  sprite.fillTriangle(
    (int)(CX + px * tipR),              (int)(CY + py * tipR),
    (int)(CX + px * baseR - tx * 5.0f), (int)(CY + py * baseR - ty * 5.0f),
    (int)(CX + px * baseR + tx * 5.0f), (int)(CY + py * baseR + ty * 5.0f),
    TFT_WHITE
  );

  // 7. Fixed aircraft reference symbol
  sprite.fillRect(66, 118, 30, 5, TFT_BLACK);
  sprite.fillRect(91, 118, 5, 11, TFT_BLACK);
  sprite.fillRect(67, 119, 28, 3, AMBER_COLOR);
  sprite.fillRect(92, 119, 3, 9, AMBER_COLOR);

  sprite.fillRect(144, 118, 30, 5, TFT_BLACK);
  sprite.fillRect(144, 118, 5, 11, TFT_BLACK);
  sprite.fillRect(145, 119, 28, 3, AMBER_COLOR);
  sprite.fillRect(145, 119, 3, 9, AMBER_COLOR);

  sprite.fillRect(117, 117, 7, 7, TFT_BLACK);
  sprite.fillRect(118, 118, 5, 5, AMBER_COLOR);
}