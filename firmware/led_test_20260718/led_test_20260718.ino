#include <Adafruit_NeoPixel.h>
// 1. 핀과 튜닝 상수
#define LED_PIN    PIN_PB1
#define MIC_PIN    PIN_PA2
#define MODE_SW    PIN_PA3
#define MIC_SW     PIN_PA4
#define MIST_PIN   PIN_PA5
#define LED_COUNT  (17-1)
#define CENTER_LED (LED_COUNT/2)
#define SAMPLE_COUNT 64

const int LED_LOW = 10;
const unsigned long LOW_ROTATE_INTERVAL = 100;
const uint8_t LOW_ROTATE_GROUPS = 2;
const uint8_t HIGH_ROTATE_GROUPS = 4;
const uint8_t LOW_PHASE_IDLE = 0;
const uint8_t LOW_PHASE_LISTEN = 1;
const uint8_t LOW_PHASE_PLAY = 2;
const uint8_t LOW_STYLE_SMOOTH = 0;
const uint8_t LOW_STYLE_NORMAL = 1;
const uint8_t LOW_STYLE_DYNAMIC = 2;
const unsigned long LOW_LISTEN_TIME = 2000;
const unsigned long LOW_LISTEN_BREATH_TIME = 1000;
const int LOW_LISTEN_BRIGHTNESS_MIN = 0;
const int LOW_LISTEN_BRIGHTNESS_MAX = 30;
const int LOW_LISTEN_SOUND_BRIGHTNESS_MAX = 60;
const unsigned long LOW_SCENARIO_MIN_DURATION = 1800;
const unsigned long LOW_SCENARIO_MAX_DURATION = 5200;
const unsigned long LOW_SOUND_HOLD_DYNAMIC = 500;
const unsigned long LOW_SOUND_HOLD = 1000;
const unsigned long LOW_SOUND_HOLD_SMOOTH = 1500;
const int LOW_SOUND_BRIGHTNESS_MIN = 20;
const int LOW_SOUND_BRIGHTNESS_MAX = 220;
const int LOW_BEAT_RISE_MIN = 20;
const int LOW_BEAT_RISE_MAX = 100;
const int LOW_BEAT_MIN_DYNAMIC = 150;
const int LOW_BEAT_MAX_DYNAMIC = 200;
const int LOW_BEAT_MIN_NORMAL = 50;
const int LOW_BEAT_MAX_NORMAL = 100;
const int LOW_BEAT_MIN_SMOOTH = 30;
const int LOW_BEAT_MAX_SMOOTH = 50;
const int LOW_BEAT_FADE_DYNAMIC = 75;
const int LOW_BEAT_FADE_NORMAL = 85;
const int LOW_BEAT_FADE_SMOOTH = 92;
const int LOW_STRONG_BEAT_PULSE = 95;
const unsigned long LOW_BEAT_COOLDOWN = 300;
const unsigned long LOW_ANALYSIS_BEAT_COOLDOWN = 250;
const unsigned long LOW_COLOR_PERIOD_SMOOTH = 1400;
const unsigned long LOW_COLOR_PERIOD_NORMAL = 650;
const unsigned long LOW_COLOR_PERIOD_DYNAMIC = 420;
const uint32_t LOW_RAINBOW_COLORS[7] = {
  0xFF0000,
  0xFF7000,
  0xFFD000,
  0x00D040,
  0x0060FF,
  0x3000A0,
  0xA000FF
};
const int SOUND_MAX_LEVEL = 500;
const unsigned long debounceTime = 200;
const unsigned long MIC_INDICATOR_DURATION = 1000;
const int micThreshold[3] = {
  220,
  120,
  40
};
// 2. 상태 변수
Adafruit_NeoPixel strip(LED_COUNT, LED_PIN, NEO_GRB + NEO_KHZ800);
int modeLevel = 0; // 0=LOW, 1=HIGH, 2=OFF
int lowRotateHead = 0;
unsigned long lastLowRotateTime = 0;
unsigned long lowScenarioStartedAt = 0;
unsigned long lowScenarioDuration = 3000;
unsigned long lastLowSoundTime = 0;
unsigned long lowScenarioInterval = LOW_ROTATE_INTERVAL;
uint8_t lowColorOffset = 0;
int8_t lowScenarioDirection = 1;
unsigned long lastLowDirectionChangeTime = 0;
unsigned long lowDirectionDuration = 4000;
bool lowScenarioActive = false;
uint8_t lowPhase = LOW_PHASE_IDLE;
uint8_t lowStyle = LOW_STYLE_NORMAL;
int lowFastLevel = 0;
int lowSlowLevel = 0;
int lowBeatPulse = 0;
unsigned long lastLowBeatTime = 0;
bool lowUseNextBeat = true;
uint8_t lowDynamicStepCount = 0;
uint8_t lowSpinBeatTarget = 8;
unsigned long lowSpinBurstUntil = 0;
int8_t lowBaseRenderDirection = 1;
uint8_t lowBaseHeadbangTurns = 0;
bool lowBaseHeadbangReverse = false;
unsigned long lowNextBaseHeadbangTime = 0;
unsigned long lowNextBaseHeadbangTurnTime = 0;
int8_t lowAccentRenderDirection = 1;
uint8_t lowAccentHeadbangTurns = 0;
bool lowAccentHeadbangReverse = false;
bool lowAccentDirectionActive = false;
unsigned long lowNextAccentHeadbangTurnTime = 0;
unsigned long lowAnalysisStartedAt = 0;
unsigned long lowRecheckDuration = 6000;
unsigned long lastLowAnalysisBeatTime = 0;
uint32_t lowAnalysisChangeSum = 0;
uint16_t lowAnalysisFrames = 0;
uint16_t lowAnalysisActiveFrames = 0;
uint8_t lowAnalysisBeatCount = 0;
int lowAnalysisPreviousLevel = 0;
int currentSoundBrightness = LOW_SOUND_BRIGHTNESS_MIN;
bool lastModeState = HIGH;
unsigned long lastModeTime = 0;
bool lastMicState = HIGH;
unsigned long lastMicTime = 0;
int micLevel = 0;
int nextMicLevel = 0;
unsigned long micIndicatorStartedAt = 0;
int samples[SAMPLE_COUNT];
int center = 512;
unsigned long mistOffTime = 0;
// 함수 선언
int collectSamples();
void chooseLowRecheckDuration();
void chooseLowDirectionDuration();
void resetLowAnalysis(unsigned long now);
void collectLowAnalysis(int level, bool soundDetected, unsigned long now);
uint8_t classifyLowMusic();
void chooseLowScenario();
void resetLowDanceLayers(unsigned long now);
void updateBaseDance(unsigned long now);
void updateAudioAccent(bool beatDetected, int beatRise, unsigned long now);
void renderLowDance(int maxLevel, int soundThreshold, bool soundDetected, unsigned long now, unsigned long soundHold);
void updateLowScenario();
uint32_t blendColor(uint32_t from, uint32_t to, uint8_t amount);
void updateCometRotation(uint8_t groupCount, int brightness, unsigned long interval, int direction);
void showLowListening(int maxLevel, int soundThreshold);
bool showMicIndicator();
void showIdle();
uint32_t scaledColor(uint32_t color, int brightness);
int wrapLED(int ledNumber);
void updateMist();
void checkModeButton();
void checkMicButton();

// 3. setup / loop
void setup() {
  strip.begin();
  strip.setBrightness(255);
  strip.clear();
  strip.show();
  analogReference(VDD);
  pinMode(MODE_SW, INPUT_PULLUP);
  pinMode(MIC_SW, INPUT_PULLUP);
  pinMode(MIST_PIN, OUTPUT);
  digitalWrite(MIST_PIN, LOW);
  showIdle();
}
// LOOP
void loop() {
  checkModeButton();
  checkMicButton();
  updateMist();
  if (showMicIndicator()) {
    delay(1);
    return;
  }
  if (modeLevel == 2) {
    strip.clear();
    strip.show();
    digitalWrite(MIST_PIN, LOW);
    mistOffTime = 0;
    delay(20);
    return;
  }
  updateLowScenario();
  delay(1);
}
// 4. 오디오 수집
int collectSamples() {
  int maxLevel = 0;
  for (int i = 0; i < SAMPLE_COUNT; i++) {
    int v =
      analogRead(MIC_PIN);
    center =
      (center * 99 + v) / 100;
    int diff =
      v - center;
    samples[i] =
      diff;
    int level =
      abs(diff);
    if (level > maxLevel) {
      maxLevel = level;
    }
    delayMicroseconds(250);
  }
  return maxLevel;
}
// 6. LED 춤 엔진
void chooseLowRecheckDuration() {
  if (lowStyle == LOW_STYLE_DYNAMIC) {
    lowRecheckDuration = random(3500, 6501);
  }
  else if (lowStyle == LOW_STYLE_SMOOTH) {
    lowRecheckDuration = random(8000, 14001);
  }
  else {
    lowRecheckDuration = random(5000, 9001);
  }
}
void chooseLowDirectionDuration() {
  if (lowStyle == LOW_STYLE_DYNAMIC) {
    lowDirectionDuration = random(1800, 3501);
  }
  else if (lowStyle == LOW_STYLE_SMOOTH) {
    lowDirectionDuration = random(10000, 20001);
  }
  else {
    lowDirectionDuration = random(3000, 7001);
  }
}
void resetLowAnalysis(unsigned long now) {
  lowAnalysisStartedAt = now;
  lastLowAnalysisBeatTime = 0;
  lowAnalysisChangeSum = 0;
  lowAnalysisFrames = 0;
  lowAnalysisActiveFrames = 0;
  lowAnalysisBeatCount = 0;
  lowAnalysisPreviousLevel = 0;
  if (lowPhase == LOW_PHASE_PLAY) {
    chooseLowRecheckDuration();
  }
}
void collectLowAnalysis(
  int level,
  bool soundDetected,
  unsigned long now
) {
  lowAnalysisFrames++;
  if (soundDetected) lowAnalysisActiveFrames++;
  if (lowAnalysisPreviousLevel > 0) {
    int rise = level - lowAnalysisPreviousLevel;
    lowAnalysisChangeSum += abs(rise);
    if (
      rise >= 20 &&
      (
        lastLowAnalysisBeatTime == 0 ||
        now - lastLowAnalysisBeatTime >= LOW_ANALYSIS_BEAT_COOLDOWN
      )
    ) {
      lowAnalysisBeatCount++;
      lastLowAnalysisBeatTime = now;
    }
  }
  lowAnalysisPreviousLevel = level;
}
uint8_t classifyLowMusic() {
  if (lowAnalysisFrames < 2) return LOW_STYLE_NORMAL;
  int averageChange =
    lowAnalysisChangeSum / (lowAnalysisFrames - 1);
  if (
    lowAnalysisBeatCount >= 4 &&
    averageChange >= 20
  ) {
    return LOW_STYLE_DYNAMIC;
  }
  if (
    lowAnalysisBeatCount <= 3 &&
    averageChange <= 20 &&
    (uint32_t)lowAnalysisActiveFrames * 100 >=
      (uint32_t)lowAnalysisFrames * 70
  ) {
    return LOW_STYLE_SMOOTH;
  }
  return LOW_STYLE_NORMAL;
}
void chooseLowScenario() {
  uint32_t seed = micros();
  for (int i = 0; i < SAMPLE_COUNT; i += 8) {
    seed = seed * 33UL + (uint16_t)(samples[i] + 512);
  }
  if (seed == 0) seed = 1;
  randomSeed(seed);
  lowColorOffset = random(7);
  if (lowStyle == LOW_STYLE_DYNAMIC) {
    lowScenarioInterval = random(40, 71);
    lowScenarioDuration = random(1400, 3201);
  }
  else if (lowStyle == LOW_STYLE_SMOOTH) {
    lowScenarioInterval = random(520, 761);
    lowScenarioDuration = random(4200, 7001);
  }
  else {
    lowScenarioInterval = random(90, 141);
    lowScenarioDuration = random(
      LOW_SCENARIO_MIN_DURATION,
      LOW_SCENARIO_MAX_DURATION + 1
    );
  }
  lowScenarioStartedAt = millis();
  lowScenarioActive = true;
}
void resetLowDanceLayers(unsigned long now) {
  lowBaseHeadbangTurns = 0;
  lowBaseHeadbangReverse = false;
  lowBaseRenderDirection = lowScenarioDirection;
  lowAccentHeadbangTurns = 0;
  lowAccentHeadbangReverse = false;
  lowAccentDirectionActive = false;
  lowAccentRenderDirection = lowScenarioDirection;
  unsigned long waitTime =
    lowStyle == LOW_STYLE_DYNAMIC ? random(800, 1801) :
    lowStyle == LOW_STYLE_SMOOTH ? random(2500, 5001) :
    random(1500, 3001);
  lowNextBaseHeadbangTime = now + waitTime;
}
void updateBaseDance(unsigned long now) {
  if (
    !lowScenarioActive ||
    now - lowScenarioStartedAt >= lowScenarioDuration
  ) {
    chooseLowScenario();
  }
  if (
    lowBaseHeadbangTurns == 0 &&
    now - lastLowDirectionChangeTime >= lowDirectionDuration
  ) {
    lowScenarioDirection = -lowScenarioDirection;
    lastLowDirectionChangeTime = now;
    chooseLowDirectionDuration();
  }
  if (
    lowBaseHeadbangTurns == 0 &&
    (long)(now - lowNextBaseHeadbangTime) >= 0
  ) {
    lowBaseHeadbangTurns = random(1, 4) * 2;
    lowNextBaseHeadbangTurnTime = now;
  }
  if (
    lowBaseHeadbangTurns > 0 &&
    (long)(now - lowNextBaseHeadbangTurnTime) >= 0
  ) {
    lowBaseHeadbangReverse = !lowBaseHeadbangReverse;
    lowBaseHeadbangTurns--;
    unsigned long stepTime =
      lowStyle == LOW_STYLE_DYNAMIC ? random(70, 111) :
      lowStyle == LOW_STYLE_SMOOTH ? random(320, 481) :
      random(150, 231);
    lowNextBaseHeadbangTurnTime = now + stepTime;
    if (lowBaseHeadbangTurns == 0) {
      lowBaseHeadbangReverse = false;
      unsigned long waitTime =
        lowStyle == LOW_STYLE_DYNAMIC ? random(800, 1801) :
        lowStyle == LOW_STYLE_SMOOTH ? random(2500, 5001) :
        random(1500, 3001);
      lowNextBaseHeadbangTime = now + waitTime;
    }
  }
  lowBaseRenderDirection =
    lowBaseHeadbangReverse
      ? -lowScenarioDirection
      : lowScenarioDirection;
}
void updateAudioAccent(
  bool beatDetected,
  int beatRise,
  unsigned long now
) {
  if (beatDetected) {
    int beatPulseMin =
      lowStyle == LOW_STYLE_DYNAMIC ? LOW_BEAT_MIN_DYNAMIC :
      lowStyle == LOW_STYLE_SMOOTH ? LOW_BEAT_MIN_SMOOTH :
      LOW_BEAT_MIN_NORMAL;
    int beatPulseMax =
      lowStyle == LOW_STYLE_DYNAMIC ? LOW_BEAT_MAX_DYNAMIC :
      lowStyle == LOW_STYLE_SMOOTH ? LOW_BEAT_MAX_SMOOTH :
      LOW_BEAT_MAX_NORMAL;
    lowBeatPulse = constrain(
      map(
        beatRise,
        LOW_BEAT_RISE_MIN,
        LOW_BEAT_RISE_MAX,
        beatPulseMin,
        beatPulseMax
      ),
      beatPulseMin,
      beatPulseMax
    );
    lastLowRotateTime = 0;
    int accentThreshold =
      lowStyle == LOW_STYLE_SMOOTH ? 45 :
      lowStyle == LOW_STYLE_NORMAL ? 80 :
      LOW_STRONG_BEAT_PULSE;
    if (lowBeatPulse >= accentThreshold) {
      lowAccentHeadbangTurns = min(
        4,
        lowAccentHeadbangTurns +
          (lowBeatPulse >= 130 ? 4 : 2)
      );
      lowNextAccentHeadbangTurnTime = now;
    }
    if (lowStyle == LOW_STYLE_DYNAMIC) {
      lowDynamicStepCount++;
      if (lowDynamicStepCount >= lowSpinBeatTarget) {
        lowSpinBurstUntil = now + random(250, 451);
        lowDynamicStepCount = 0;
        lowSpinBeatTarget = random(6, 11);
      }
    }
  }
  if (
    lowAccentHeadbangTurns > 0 &&
    (long)(now - lowNextAccentHeadbangTurnTime) >= 0
  ) {
    lowAccentHeadbangReverse = !lowAccentHeadbangReverse;
    lowAccentHeadbangTurns--;
    unsigned long stepTime =
      lowStyle == LOW_STYLE_DYNAMIC ? random(55, 91) :
      lowStyle == LOW_STYLE_SMOOTH ? random(220, 351) :
      random(100, 161);
    lowNextAccentHeadbangTurnTime = now + stepTime;
    if (lowAccentHeadbangReverse) {
      int accentPulse =
        lowStyle == LOW_STYLE_DYNAMIC ? LOW_BEAT_MAX_DYNAMIC :
        lowStyle == LOW_STYLE_SMOOTH ? LOW_BEAT_MAX_SMOOTH :
        LOW_BEAT_MAX_NORMAL;
      lowBeatPulse = max(lowBeatPulse, accentPulse);
      lastLowRotateTime = 0;
    }
  }
  lowAccentDirectionActive = lowAccentHeadbangReverse;
  lowAccentRenderDirection =
    lowAccentHeadbangReverse
      ? -lowBaseRenderDirection
      : lowBaseRenderDirection;
}
void renderLowDance(
  int maxLevel,
  int soundThreshold,
  bool soundDetected,
  unsigned long now,
  unsigned long soundHold
) {
  int danceStepTime =
    lowStyle == LOW_STYLE_DYNAMIC ? 70 :
    lowStyle == LOW_STYLE_SMOOTH ? 180 : 110;
  int danceStep = (now / danceStepTime) % 16;
  int danceWave = danceStep <= 8 ? danceStep : 16 - danceStep;
  int baseFadePercent =
    lowStyle == LOW_STYLE_DYNAMIC ? 20 + danceWave * 10 :
    lowStyle == LOW_STYLE_SMOOTH ? 10 + danceWave * 11 :
      15 + danceWave * 10;
  int targetBrightness = LOW_SOUND_BRIGHTNESS_MIN;
  int styleBrightnessMax =
    lowStyle == LOW_STYLE_DYNAMIC ? LOW_SOUND_BRIGHTNESS_MAX :
    lowStyle == LOW_STYLE_SMOOTH ? 140 : 185;
  if (soundDetected) {
    targetBrightness = map(
      maxLevel,
      soundThreshold,
      SOUND_MAX_LEVEL,
      LOW_SOUND_BRIGHTNESS_MIN,
      styleBrightnessMax
    );
  }
  targetBrightness = constrain(
    targetBrightness,
    LOW_SOUND_BRIGHTNESS_MIN,
    styleBrightnessMax
  );
  if (targetBrightness > currentSoundBrightness) {
    currentSoundBrightness =
      (currentSoundBrightness + targetBrightness * 3) / 4;
  }
  else {
    currentSoundBrightness =
      (currentSoundBrightness * 3 + targetBrightness) / 4;
  }
  int outputBrightnessMax =
    lowStyle == LOW_STYLE_DYNAMIC ? LOW_BEAT_MAX_DYNAMIC :
    styleBrightnessMax;
  int outputBrightness = constrain(
    currentSoundBrightness * baseFadePercent / 100 + lowBeatPulse,
    1,
    outputBrightnessMax
  );
  if (!soundDetected) {
    outputBrightness =
      (uint32_t)outputBrightness *
      (soundHold - (now - lastLowSoundTime)) /
      soundHold;
  }
  int styleSpeedBoost =
    lowStyle == LOW_STYLE_DYNAMIC ? 60 :
    lowStyle == LOW_STYLE_SMOOTH ? 20 : 40;
  int soundSpeedBoost = map(
    constrain(
      maxLevel - soundThreshold,
      0,
      SOUND_MAX_LEVEL - soundThreshold
    ),
    0,
    SOUND_MAX_LEVEL - soundThreshold,
    0,
    styleSpeedBoost
  );
  int danceSpeedSwing =
    lowStyle == LOW_STYLE_DYNAMIC ? danceWave * 5 :
    lowStyle == LOW_STYLE_SMOOTH ? danceWave * 2 : danceWave * 3;
  unsigned long activeInterval = max(
    35L,
    (long)lowScenarioInterval - soundSpeedBoost - danceSpeedSwing -
      lowBeatPulse / 2
  );
  if (
    lowStyle == LOW_STYLE_DYNAMIC &&
    (long)(lowSpinBurstUntil - now) > 0
  ) {
    activeInterval = min(activeInterval, 28UL);
  }
  int renderDirection = lowAccentDirectionActive ?
    lowAccentRenderDirection : lowBaseRenderDirection;
  uint8_t groupCount =
    modeLevel == 1 ? HIGH_ROTATE_GROUPS : LOW_ROTATE_GROUPS;
  updateCometRotation(
    groupCount,
    outputBrightness,
    activeInterval,
    renderDirection
  );
  int beatFadePercent =
    lowStyle == LOW_STYLE_DYNAMIC ? LOW_BEAT_FADE_DYNAMIC :
    lowStyle == LOW_STYLE_SMOOTH ? LOW_BEAT_FADE_SMOOTH :
    LOW_BEAT_FADE_NORMAL;
  lowBeatPulse = lowBeatPulse * beatFadePercent / 100;
}
void updateLowScenario() {
  int maxLevel = collectSamples();
  unsigned long now = millis();
  int soundThreshold = micThreshold[micLevel];
  bool soundDetected = maxLevel >= soundThreshold;
  if (lowPhase == LOW_PHASE_IDLE) {
    if (!soundDetected) {
      showIdle();
      return;
    }
    lowPhase = LOW_PHASE_LISTEN;
    lowScenarioActive = false;
    lastLowSoundTime = now;
    resetLowAnalysis(now);
  }
  if (lowPhase == LOW_PHASE_LISTEN) {
    if (soundDetected) lastLowSoundTime = now;
    collectLowAnalysis(maxLevel, soundDetected, now);
    if (
      !soundDetected &&
      now - lastLowSoundTime >= LOW_SOUND_HOLD
    ) {
      lowPhase = LOW_PHASE_IDLE;
      showIdle();
      return;
    }
    if (now - lowAnalysisStartedAt >= LOW_LISTEN_TIME) {
      lowStyle = classifyLowMusic();
      lowPhase = LOW_PHASE_PLAY;
      lowFastLevel = soundThreshold;
      lowSlowLevel = soundThreshold;
      lowBeatPulse = 0;
      lowUseNextBeat = true;
      chooseLowScenario();
      lowDynamicStepCount = 0;
      lowSpinBeatTarget = random(6, 11);
      lowSpinBurstUntil = 0;
      lastLowDirectionChangeTime = now;
      chooseLowDirectionDuration();
      resetLowDanceLayers(now);
      resetLowAnalysis(now);
      strip.clear();
      strip.show();
      return;
    }
    showLowListening(maxLevel, soundThreshold);
    return;
  }
  collectLowAnalysis(maxLevel, soundDetected, now);
  if (now - lowAnalysisStartedAt >= lowRecheckDuration) {
    uint8_t newStyle = classifyLowMusic();
    if (newStyle != lowStyle) {
      lowStyle = newStyle;
      lastLowBeatTime = 0;
      lowUseNextBeat = true;
      chooseLowScenario();
      lowDynamicStepCount = 0;
      lowSpinBeatTarget = random(6, 11);
      lowSpinBurstUntil = 0;
      lastLowDirectionChangeTime = now;
      chooseLowDirectionDuration();
      resetLowDanceLayers(now);
    }
    resetLowAnalysis(now);
  }
  bool beatDetected = false;
  int beatRise = 0;
  if (soundDetected) {
    lastLowSoundTime = now;
    if (!lowScenarioActive) {
      lowFastLevel = soundThreshold;
      lowSlowLevel = soundThreshold;
    }
    lowFastLevel =
      (lowFastLevel + maxLevel * 3) / 4;
    lowSlowLevel =
      (lowSlowLevel * 15 + maxLevel) / 16;
    beatRise = lowFastLevel - lowSlowLevel;
    if (
      beatRise >= LOW_BEAT_RISE_MIN &&
      (
        lastLowBeatTime == 0 ||
        now - lastLowBeatTime >= LOW_BEAT_COOLDOWN
      )
    ) {
      beatDetected = lowUseNextBeat;
      lowUseNextBeat = !lowUseNextBeat;
      lastLowBeatTime = now;
    }
  }
  unsigned long soundHold =
    lowStyle == LOW_STYLE_DYNAMIC ? LOW_SOUND_HOLD_DYNAMIC :
    lowStyle == LOW_STYLE_SMOOTH ? LOW_SOUND_HOLD_SMOOTH :
    LOW_SOUND_HOLD;
  bool soundPresent =
    soundDetected ||
    (
      lowScenarioActive &&
      now - lastLowSoundTime < soundHold
    );
  if (!soundPresent) {
    lowPhase = LOW_PHASE_IDLE;
    lowScenarioActive = false;
    lowFastLevel = 0;
    lowSlowLevel = 0;
    lowBeatPulse = 0;
    lowUseNextBeat = true;
    currentSoundBrightness = LOW_SOUND_BRIGHTNESS_MIN;
    showIdle();
    return;
  }
  updateBaseDance(now);
  updateAudioAccent(beatDetected, beatRise, now);
  renderLowDance(
    maxLevel,
    soundThreshold,
    soundDetected,
    now,
    soundHold
  );
}
uint32_t blendColor(
  uint32_t from,
  uint32_t to,
  uint8_t amount
) {
  uint8_t inverse = 255 - amount;
  uint8_t red = (
    (uint32_t)((from >> 16) & 0xFF) * inverse +
    (uint32_t)((to >> 16) & 0xFF) * amount
  ) / 255;
  uint8_t green = (
    (uint32_t)((from >> 8) & 0xFF) * inverse +
    (uint32_t)((to >> 8) & 0xFF) * amount
  ) / 255;
  uint8_t blue = (
    (uint32_t)(from & 0xFF) * inverse +
    (uint32_t)(to & 0xFF) * amount
  ) / 255;
  return strip.Color(red, green, blue);
}
void updateCometRotation(
  uint8_t groupCount,
  int brightness,
  unsigned long interval,
  int direction
) {
  unsigned long now = millis();
  if (now - lastLowRotateTime >= interval) {
    lastLowRotateTime = now;
    lowRotateHead = wrapLED(lowRotateHead + direction);
  }
  strip.clear();
  unsigned long colorPeriod =
    lowStyle == LOW_STYLE_SMOOTH ? LOW_COLOR_PERIOD_SMOOTH :
    lowStyle == LOW_STYLE_DYNAMIC ? LOW_COLOR_PERIOD_DYNAMIC :
    LOW_COLOR_PERIOD_NORMAL;
  uint8_t colorStep = (now / colorPeriod) % 7;
  uint8_t colorMix =
    (uint32_t)(now % colorPeriod) * 255 / colorPeriod;
  int whiteMix = lowStyle == LOW_STYLE_SMOOTH ? 56 :
    lowStyle == LOW_STYLE_NORMAL ? 20 : 0;
  if (lowBeatPulse >= LOW_STRONG_BEAT_PULSE) {
    whiteMix += lowBeatPulse * 80 / 150;
  }
  whiteMix = min(120, whiteMix);
  for (uint8_t group = 0; group < groupCount; group++) {
    int head = wrapLED(lowRotateHead + (group * LED_COUNT) / groupCount);
    for (uint8_t tail = 0; tail < 3; tail++) {
      uint8_t paletteIndex;
      if (lowStyle == LOW_STYLE_DYNAMIC) {
        paletteIndex = (colorStep + lowColorOffset) % 7;
      }
      else {
        paletteIndex =
          (colorStep + lowColorOffset + group * 3 + tail) % 7;
      }
      uint32_t pixelColor = LOW_RAINBOW_COLORS[paletteIndex];
      if (colorMix > 0) {
        pixelColor = blendColor(
          pixelColor,
          LOW_RAINBOW_COLORS[(paletteIndex + 1) % 7],
          colorMix
        );
      }
      if (whiteMix > 0) {
        pixelColor = blendColor(pixelColor, 0xFFFFFF, whiteMix);
      }
      int tailBrightness =
        tail == 0 ? brightness :
        tail == 1 ? brightness * 45 / 100 :
        brightness * 15 / 100;
      strip.setPixelColor(
        wrapLED(head - direction * tail),
        scaledColor(pixelColor, tailBrightness)
      );
    }
  }
  strip.show();
}
// 음계 변화에 따른 위치 이동
// 7. LED 출력
void showLowListening(
  int maxLevel,
  int soundThreshold
) {
  strip.clear();
  unsigned long breathPhase =
    (millis() - lowAnalysisStartedAt) % LOW_LISTEN_BREATH_TIME;
  unsigned long breathDistance =
    breathPhase <= LOW_LISTEN_BREATH_TIME / 2 ?
      breathPhase : LOW_LISTEN_BREATH_TIME - breathPhase;
  int brightness = map(
    breathDistance,
    0,
    LOW_LISTEN_BREATH_TIME / 2,
    LOW_LISTEN_BRIGHTNESS_MIN,
    LOW_LISTEN_BRIGHTNESS_MAX
  );
  uint32_t white = strip.Color(255, 255, 255);
  uint32_t color = scaledColor(white, brightness);
  for (int led = 0; led < LED_COUNT; led += 2) {
    strip.setPixelColor(led, color);
  }
  int soundBrightness = map(
    constrain(maxLevel, soundThreshold, SOUND_MAX_LEVEL),
    soundThreshold,
    SOUND_MAX_LEVEL,
    0,
    LOW_LISTEN_SOUND_BRIGHTNESS_MAX
  );
  color = scaledColor(white, soundBrightness);
  for (int led = 1; led < LED_COUNT; led += 2) {
    strip.setPixelColor(led, color);
  }
  strip.show();
}
bool showMicIndicator() {
  if (micIndicatorStartedAt == 0) return false;
  unsigned long elapsed = millis() - micIndicatorStartedAt;
  if (elapsed >= MIC_INDICATOR_DURATION) {
    micIndicatorStartedAt = 0;
    return false;
  }
  int brightness = map(
    elapsed,
    0,
    MIC_INDICATOR_DURATION,
    255,
    0
  );
  uint32_t red = scaledColor(
    strip.Color(255, 0, 0),
    brightness
  );
  strip.clear();
  for (int led = CENTER_LED - micLevel;
         led <= CENTER_LED + micLevel;
         led++) {
    strip.setPixelColor(led, red);
  }
  strip.show();
  return true;
}
void showIdle() {
  strip.clear();
  uint32_t idleColor =
    scaledColor(
      strip.Color(
        255,
        255,
        255
      ),
      LED_LOW
    );
  if (modeLevel == 0) {
    // LOW 대기: 10번째 LED
    strip.setPixelColor(CENTER_LED, idleColor);
  }
  else if (modeLevel == 1) {
    // HIGH 대기: 9, 10, 11번째 LED
    strip.setPixelColor(
      CENTER_LED-1,
      idleColor
    );
    strip.setPixelColor(
      CENTER_LED,
      idleColor
    );
    strip.setPixelColor(
      CENTER_LED+1,
      idleColor
    );
  }
  strip.show();
}
// 색상 밝기 계산
uint32_t scaledColor(
  uint32_t color,
  int brightness
) {
  brightness =
    constrain(
      brightness,
      0,
      255
    );
  uint8_t red =
    (uint8_t)(
      color >> 16
    );
  uint8_t green =
    (uint8_t)(
      color >> 8
    );
  uint8_t blue =
    (uint8_t)color;
  red =
    (
      (uint16_t)red *
      brightness
    ) /
    255;
  green =
    (
      (uint16_t)green *
      brightness
    ) /
    255;
  blue =
    (
      (uint16_t)blue *
      brightness
    ) /
    255;
  return strip.Color(
    red,
    green,
    blue
  );
}
// 원형 LED 번호 처리
int wrapLED(int ledNumber) {
  ledNumber %=
    LED_COUNT;
  if (ledNumber < 0) {
    ledNumber +=
      LED_COUNT;
  }
  return ledNumber;
}
// 배열 초기화
// 8. 버튼과 미스트
void updateMist() {
  if (
    mistOffTime > 0 &&
    millis() >= mistOffTime
  ) {
    digitalWrite(
      MIST_PIN,
      LOW
    );
    mistOffTime = 0;
  }
}
// 모드 버튼
void checkModeButton() {
  bool current =
    digitalRead(MODE_SW);
  if (
    lastModeState == HIGH &&
    current == LOW
  ) {
    if (
      millis() -
      lastModeTime >
      debounceTime
    ) {
      modeLevel++;
      if (modeLevel > 2) {
        modeLevel = 0;
      }
      currentSoundBrightness =
        LOW_SOUND_BRIGHTNESS_MIN;
      lowRotateHead = 0;
      lastLowRotateTime = 0;
      lowScenarioStartedAt = 0;
      lowScenarioDuration = 3000;
      lastLowSoundTime = 0;
      lastLowDirectionChangeTime = 0;
      lowDirectionDuration = 4000;
      lowScenarioActive = false;
      lowPhase = LOW_PHASE_IDLE;
      lowStyle = LOW_STYLE_NORMAL;
      lowFastLevel = 0;
      lowSlowLevel = 0;
      lowBeatPulse = 0;
      lastLowBeatTime = 0;
      lowUseNextBeat = true;
      lowDynamicStepCount = 0;
      lowSpinBeatTarget = 8;
      lowSpinBurstUntil = 0;
      resetLowDanceLayers(millis());
      resetLowAnalysis(0);
      lowRecheckDuration = 6000;
      if (modeLevel == 2) {
        strip.clear();
        strip.show();
        digitalWrite(
          MIST_PIN,
          LOW
        );
        mistOffTime = 0;
      }
      else {
        showIdle();
      }
      lastModeTime =
        millis();
    }
  }
  lastModeState =
    current;
}
// 마이크 감도 버튼
void checkMicButton() {
  bool current =
    digitalRead(MIC_SW);
  if (
    lastMicState == HIGH &&
    current == LOW
  ) {
    if (
      millis() -
      lastMicTime >
      debounceTime
    ) {
      micLevel = nextMicLevel;
      nextMicLevel = (nextMicLevel + 1) % 3;
      micIndicatorStartedAt = millis();
      lastMicTime =
        millis();
    }
  }
  lastMicState =
    current;
}