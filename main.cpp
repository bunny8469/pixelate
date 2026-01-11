#include <Arduino.h>
#include <FastLED.h>

#define LED_PIN 14
#define CHIPSET WS2812B
#define COLOR_ORDER GRB
#define W 19
#define H 19
#define NUM_LEDS (W * H)

CRGB leds[NUM_LEDS];

// ================= MATRIX (SERPENTINE) =================
uint16_t XY(int x, int y) {
  if (x < 0 || x >= W || y < 0 || y >= H) return NUM_LEDS;
  if (y % 2 == 1) return (y * W) + (W - 1 - x); // Reverse on odd rows
  return y * W + x;
}

// ================= DRAW HELPERS =================
void drawPixel(float x, float y, CRGB c) {
  int xi = round(x);
  int yi = round(y);
  if (xi < 0 || xi >= W || yi < 0 || yi >= H) return;
  leds[XY(xi, yi)] = c;
}

void drawLine(float x1, float y1, float x2, float y2, CRGB c) {
  for (float t = 0; t <= 1.0; t += 0.04) {
    drawPixel(x1 + (x2 - x1) * t, y1 + (y2 - y1) * t, c);
  }
}

// ================= COLORS =================
CRGB BLACK = CRGB::Black;
CRGB WHITE = CRGB::White;
CRGB BODY = CRGB::White;

CRGB BLUE_DARK  = CRGB(0, 20, 120);
CRGB BLUE_LIGHT = CRGB(50, 150, 255);

CRGB RED_DARK   = CRGB(120, 20, 20);
CRGB RED_LIGHT  = CRGB(255, 80, 80);

CRGB YELLOW_BRIGHT = CRGB(255, 220, 60);

// ================= ANIMATION STATE =================
float tAnim = 0;
int scene = 0; // 0=blue running, 1=red running, 2=clash, 3=shockwave, 4=zoom out, 5=earth

// ================= HEAD (2x2 CIRCLE) =================
void drawHead2x2(float cx, float cy) {
  drawPixel(cx - 0.5, cy - 0.5, WHITE);
  drawPixel(cx + 0.5, cy - 0.5, WHITE);
  drawPixel(cx - 0.5, cy + 0.5, WHITE);
  drawPixel(cx + 0.5, cy + 0.5, WHITE);
}

// ================= RUNNING LEGS (FAST) =================
void drawRunningLegs(float x, float y, float legCycle, bool facingRight) {
  float legSwing = sin(legCycle) * 2.5;
  float legBend = abs(cos(legCycle)) * 1;
  if (facingRight) {
    // Front leg
    drawLine(x, y, x + 1.5 + legSwing, y + 2.5, BODY);
    drawLine(x + 1.5 + legSwing, y + 2.5, x + 2 + legSwing, y + 4.5 + legBend, BODY);
    // Back leg
    drawLine(x, y, x + 0.5 - legSwing, y + 2.5, BODY);
    drawLine(x + 0.5 - legSwing, y + 2.5, x - legSwing, y + 4.5 - legBend, BODY);
  } else {
    // Front leg
    drawLine(x, y, x - 1.5 + legSwing, y + 2.5, BODY);
    drawLine(x - 1.5 + legSwing, y + 2.5, x - 2 + legSwing, y + 4.5 + legBend, BODY);
    // Back leg
    drawLine(x, y, x - 0.5 - legSwing, y + 2.5, BODY);
    drawLine(x - 0.5 - legSwing, y + 2.5, x + legSwing, y + 4.5 - legBend, BODY);
  }
}

// ================= SWORD WITH ARC =================
void drawSwordWithArc(float hx, float hy, float angle, CRGB dark, CRGB light, bool showArc) {
  // Main blade (longer - 6.5 units)
  drawLine(hx, hy, hx + cos(angle) * 6.5, hy + sin(angle) * 6.5, dark);
  drawLine(hx, hy, hx + cos(angle - 0.15) * 6, hy + sin(angle - 0.15) * 6, light);
  drawPixel(hx + cos(angle) * 6.5, hy + sin(angle) * 6.5, light);
  
  // Arc trail (60 degrees = ~1 radian)
  if (showArc) {
    for (float a = -0.5; a <= 0.5; a += 0.1) {
      float arcAngle = angle + a;
      float arcLen = 5.5;
      drawPixel(hx + cos(arcAngle) * arcLen, hy + sin(arcAngle) * arcLen, CRGB(light.r/2, light.g/2, light.b/2));
    }
  }
}

// ================= SCENE 0: BLUE RUNNING RIGHT =================
void drawBlueRunning() {
  FastLED.clear();
  float runX = 2 + tAnim * 4.5;
  float legCycle = tAnim * 12;
  
  // Head
  drawHead2x2(runX, 6);
  
  // Torso (slightly tilted forward)
  drawLine(runX, 7, runX + 0.3, 11, BODY);
  
  // Running legs with knee joints
  drawRunningLegs(runX, 11, legCycle, true);
  
  // Swinging arms
  float armSwing = sin(legCycle + PI) * 1.2; // Opposite to front leg
  // Sword arm (right)
  float swordArmX = runX + 1.8 + armSwing * 0.5;
  float swordArmY = 8.5 - armSwing;
  drawLine(runX, 8, runX + 1, 9.5, BODY); // Upper arm
  drawLine(runX + 1, 9.5, swordArmX, swordArmY, BODY); // Forearm
  
  // Back arm (left, pumping)
  float backArmSwing = -armSwing;
  drawLine(runX, 8, runX - 0.5, 9 + backArmSwing * 0.8, BODY);
  
  bool showArc = (tAnim > 0.9 && tAnim < 1.1);
  drawSwordWithArc(swordArmX, swordArmY, -PI/4, BLUE_DARK, BLUE_LIGHT, showArc);
  
  FastLED.show();
}

// ================= SCENE 4: ZOOM OUT (OPTIMIZED WARP) =================
void drawZoomOut() {
  FastLED.clear();
  float zoomTime = tAnim - 5.5;
  float centerX = 9.5, centerY = 9.5;
  
  // Simplified: 8 main streaks only
  for (int streak = 0; streak < 8; streak++) {
    float angle = (streak * PI / 4.0); // 8 evenly spaced streaks
    float wavePos = fmod(zoomTime * 4.0, 1.0); // Single fast wave
    
    // Draw each streak as a ray
    for (float r = 3.0; r < 13.0; r += 0.8) {
      float normDist = r / 13.0;
      float distFromWave = abs(normDist - wavePos);
      
      if (distFromWave < 0.15) {
        float brightness = (1.0 - distFromWave / 0.15) * 255;
        if (brightness > 20) {
          float px = centerX + cos(angle) * r;
          float py = centerY + sin(angle) * r;
          
          int xi = (int)px;
          int yi = (int)py;
          if (xi >= 0 && xi < W && yi >= 0 && yi < H) {
            uint8_t hue = 160 - (zoomTime * 30);
            leds[XY(xi, yi)] = CHSV(hue, 180, brightness);
          }
        }
      }
    }
  }
  
  FastLED.show();
}

// ================= SCENE 5: ROTATING EARTH (OPTIMIZED) =================
void drawEarth() {
  static uint8_t starField[NUM_LEDS]; // Cache stars
  static bool starsGenerated = false;
  
  FastLED.clear();
  float earthTime = tAnim - 6.5;
  float centerX = 9.5, centerY = 9.5;
  float earthRadius = 6.5;
  float rotation = earthTime * 0.6;
  
  // Generate stars once
  if (!starsGenerated || earthTime < 0.1) {
    for (int i = 0; i < NUM_LEDS; i++) {
      starField[i] = (random8() < 4) ? 200 : 0;
    }
    starsGenerated = true;
  }
  
  // Draw cached stars first
  for (uint8_t y = 0; y < H; y++) {
    for (uint8_t x = 0; x < W; x++) {
      uint16_t idx = XY(x, y);
      if (starField[idx] > 0) {
        leds[idx] = CRGB(starField[idx], starField[idx], starField[idx]);
      }
    }
  }
  
  // Draw earth (only process pixels in circle)
  int minY = max(0, (int)(centerY - earthRadius - 1));
  int maxY = min(H - 1, (int)(centerY + earthRadius + 1));
  int minX = max(0, (int)(centerX - earthRadius - 1));
  int maxX = min(W - 1, (int)(centerX + earthRadius + 1));
  
  for (int y = minY; y <= maxY; y++) {
    float dy = y - centerY;
    float dy2 = dy * dy;
    
    for (int x = minX; x <= maxX; x++) {
      float dx = x - centerX;
      float distSq = dx * dx + dy2;
      
      if (distSq <= earthRadius * earthRadius) {
        float dist = sqrt(distSq);
        float angle = atan2(dy, dx);
        
        // Simplified shading
        float shade = 1.0 - (dist / earthRadius) * 0.6;
        
        // Simple land/ocean pattern
        float land = sin(angle * 3.5 + rotation) * cos(dist * 0.7 + rotation * 0.5);
        
        uint8_t r, g, b;
        if (land > 0.15) {
          // Land
          r = 20 + shade * 50;
          g = 70 + shade * 80;
          b = 20 + shade * 30;
        } else {
          // Ocean
          r = shade * 25;
          g = 30 + shade * 70;
          b = 80 + shade * 140;
        }
        
        // Atmosphere edge glow
        if (dist > earthRadius - 1.2) {
          uint8_t glow = (1.2 - (earthRadius - dist)) * 100;
          r = r * 0.7 + glow * 0.3;
          g = g * 0.8 + glow * 0.2;
          b = min(255, b + glow);
        }
        
        leds[XY(x, y)] = CRGB(r, g, b);
      }
    }
  }
  
  FastLED.show();
}

// ================= SCENE 1: RED RUNNING LEFT =================
void drawRedRunning() {
  FastLED.clear();
  float runX = 16 - (tAnim - 1.5) * 4.5;
  float legCycle = (tAnim - 1.5) * 12;
  
  // Head
  drawHead2x2(runX, 6);
  
  // Torso (slightly tilted forward)
  drawLine(runX, 7, runX - 0.3, 11, BODY);
  
  // Running legs with knee joints
  drawRunningLegs(runX, 11, legCycle, false);
  
  // Swinging arms
  float armSwing = sin(legCycle + PI) * 1.2;
  // Sword arm (left)
  float swordArmX = runX - 1.8 + armSwing * 0.5;
  float swordArmY = 8.5 - armSwing;
  drawLine(runX, 8, runX - 1, 9.5, BODY); // Upper arm
  drawLine(runX - 1, 9.5, swordArmX, swordArmY, BODY); // Forearm
  
  // Back arm (right, pumping)
  float backArmSwing = -armSwing;
  drawLine(runX, 8, runX + 0.5, 9 + backArmSwing * 0.8, BODY);
  
  bool showArc = (tAnim > 2.4 && tAnim < 2.6);
  drawSwordWithArc(swordArmX, swordArmY, PI + PI/4, RED_DARK, RED_LIGHT, showArc);
  
  FastLED.show();
}

// ================= SCENE 2: CLOSE-UP CLASH =================
void drawClash() {
  FastLED.clear();
  float clashTime = tAnim - 3; // Scene starts at t=3
  
  // Center of screen
  float centerX = 9.5, centerY = 9.5;
  
  // Blue sword swinging CLOCKWISE from left (positive rotation)
  float blueStartAngle = PI; // Start from left
  float blueAngle = blueStartAngle + clashTime * 5; // Clockwise (positive)
  bool blueArc = (clashTime > 0.12 && clashTime < 0.22);
  drawSwordWithArc(centerX - 3.5, centerY, blueAngle, BLUE_DARK, BLUE_LIGHT, blueArc);
  
  // Red sword swinging COUNTER-CLOCKWISE from right (negative rotation)
  float redStartAngle = 0; // Start from right
  float redAngle = redStartAngle - clashTime * 5; // Counter-clockwise (negative)
  bool redArc = (clashTime > 0.12 && clashTime < 0.22);
  drawSwordWithArc(centerX + 3.5, centerY, redAngle, RED_DARK, RED_LIGHT, redArc);
  
  // Collision spark at impact point (brief flash)
  if (clashTime > 0.2 && clashTime < 0.4) {
    for (int i = -1; i <= 1; i++) {
      for (int j = -1; j <= 1; j++) {
        drawPixel(centerX + i, centerY + j, YELLOW_BRIGHT);
      }
    }
  }
  
  FastLED.show();
}

// ================= SCENE 3: RADIAL SHOCKWAVE (OPTIMIZED) =================
void drawShockwave() {
  FastLED.clear();
  float waveTime = tAnim - 3.5;
  float centerX = 9.5, centerY = 9.5;
  
  float waveRadius = waveTime * 10; // Faster
  float waveThickness = 2.5;
  
  // Pre-calculate to avoid repeated computation
  float innerRad = waveRadius - waveThickness;
  float outerRad = waveRadius;
  
  // Only process pixels in affected area
  int minY = max(0, (int)(centerY - outerRad - 1));
  int maxY = min(H - 1, (int)(centerY + outerRad + 1));
  int minX = max(0, (int)(centerX - outerRad - 1));
  int maxX = min(W - 1, (int)(centerX + outerRad + 1));
  
  for (int y = minY; y <= maxY; y++) {
    float dy = y - centerY;
    float dy2 = dy * dy;
    
    for (int x = minX; x <= maxX; x++) {
      float dx = x - centerX;
      float distSq = dx * dx + dy2;
      float dist = sqrt(distSq);
      
      if (dist >= innerRad && dist <= outerRad) {
        float fade = 1.0 - ((dist - innerRad) / waveThickness);
        uint8_t brightness = fade * 255;
        leds[XY(x, y)] = CRGB(brightness, brightness * 0.9, brightness * 0.2);
      }
    }
  }
  
  FastLED.show();
}

// ================= SETUP =================
void setup() {
  FastLED.addLeds<WS2812B, LED_PIN, GRB>(leds, NUM_LEDS);
  FastLED.setBrightness(200);
  FastLED.setCorrection(TypicalLEDStrip);
}

// ================= LOOP =================
void loop() {
  if (tAnim < 1.5) {
    // Scene 0: Blue running right (1.5 seconds)
    scene = 0;
    drawBlueRunning();
  } 
  else if (tAnim < 3) {
    // Scene 1: Red running left (1.5 seconds)
    scene = 1;
    drawRedRunning();
  } 
  else if (tAnim < 3.5) {
    // Scene 2: Close-up clash (0.5 seconds)
    scene = 2;
    drawClash();
  } 
  else if (tAnim < 5.5) {
    // Scene 3: Radial shockwave (2 seconds) - OPTIMIZED
    scene = 3;
    drawShockwave();
  }
  else if (tAnim < 6.5) {
    // Scene 4: Zoom out warp (1 second) - OPTIMIZED & FASTER
    scene = 4;
    drawZoomOut();
  }
  else if (tAnim < 10.5) {
    // Scene 5: Rotating earth (4 seconds) - OPTIMIZED
    scene = 5;
    drawEarth();
  }
  else {
    // Reset animation (10.5 second total loop)
    tAnim = 0;
  }
  
  tAnim += 0.033; // ~30fps timing
  FastLED.delay(33);
}