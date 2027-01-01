#pragma once

#include "wled.h"
#include "esp-knx-ip.h"
#include <vector>
#include <algorithm>

// Debug logging control: define KNX_UM_DEBUG at build time to enable verbose logs
#ifdef KNX_UM_DEBUG
#define KNX_UM_DEBUGF(...) Serial.printf(__VA_ARGS__)
#define KNX_UM_DEBUGLN(msg) Serial.println(msg)
#else
#define KNX_UM_DEBUGF(...)
#define KNX_UM_DEBUGLN(msg)
#endif

// Warning logging (always on unless explicitly suppressed)
#ifndef KNX_UM_SUPPRESS_WARN
#define KNX_UM_WARNF(...) Serial.printf(__VA_ARGS__)
#define KNX_UM_WARNLN(msg) Serial.println(msg)
#else
#define KNX_UM_WARNF(...)
#define KNX_UM_WARNLN(msg)
#endif

#ifndef USERMOD_ID_KNX_IP
#define USERMOD_ID_KNX_IP 0xA902
#endif

// Factory defaults, overridable per build environment (build_flags). They only apply while no KNX_IP
// config is stored. Group addresses are empty by default (= object disabled).
#ifndef KNX_DEFAULT_PA
#define KNX_DEFAULT_PA "0.0.101"
#endif
#ifndef KNX_DEFAULT_GA_IN_POWER
#define KNX_DEFAULT_GA_IN_POWER ""
#endif
#ifndef KNX_DEFAULT_GA_IN_POWER_CENTRAL_1
#define KNX_DEFAULT_GA_IN_POWER_CENTRAL_1 ""
#endif
#ifndef KNX_DEFAULT_GA_IN_POWER_CENTRAL_2
#define KNX_DEFAULT_GA_IN_POWER_CENTRAL_2 ""
#endif
#ifndef KNX_DEFAULT_GA_IN_BRI
#define KNX_DEFAULT_GA_IN_BRI ""
#endif
#ifndef KNX_DEFAULT_GA_IN_BRI_REL
#define KNX_DEFAULT_GA_IN_BRI_REL ""
#endif
#ifndef KNX_DEFAULT_GA_IN_CCT
#define KNX_DEFAULT_GA_IN_CCT ""
#endif
#ifndef KNX_DEFAULT_SEGMENT_OFFSET_M
#define KNX_DEFAULT_SEGMENT_OFFSET_M 1
#endif

class KnxIpUsermod : public Usermod
{
public:
  // --- Config values (editable via JSON/UI) ---
  bool enabled = true;
  char individualAddr[16] = KNX_DEFAULT_PA;
  // --- GA Table cache ---
  mutable String gaTableCache;
  mutable uint32_t gaTableCacheHash = 0;
  mutable uint8_t gaTableCacheSegments = 0;
  void invalidateGATableCache() { gaTableCacheHash = 0; }
  // Helper to compute a hash of all GA strings and segment offsets
  uint32_t computeGATableHash() const;

  // All group addresses default to empty (= object disabled). Configure only what you use,
  // otherwise WLED would listen/send on GAs that belong to other functions in your ETS project.
  // Inbound GAs (commands from KNX -> WLED)
  char gaInPower[16] = KNX_DEFAULT_GA_IN_POWER;    // DPT 1.001 (switch)
  char gaInBri[16] = KNX_DEFAULT_GA_IN_BRI;      // DPT 5.001 (0..100%)
  char gaInR[16] = "";        // DPT 5.010 (0..255)
  char gaInG[16] = "";        // DPT 5.010 (0..255)
  char gaInB[16] = "";        // DPT 5.010 (0..255)
  char gaInW[16] = "";        // DPT 5.010 (0..255)
  char gaInCct[16] = KNX_DEFAULT_GA_IN_CCT;      // DPT 7.600 (Kelvin)
  char gaInWW[16] = "";       // DPT 5.010 (0..255)
  char gaInCW[16] = "";       // DPT 5.010 (0..255)
  char gaInH[16] = "";        // DPT 5.003 (Hue 0..360° scaled to 0..255)
  char gaInS[16] = "";        // DPT 5.001 (0..100% -> 0..255)
  char gaInV[16] = "";       // DPT 5.001 (0..100% -> 0..255)
  char gaInFx[16] = "";      // DPT 5.xxx (0..255)
  char gaInPreset[16] = "";  // DPT 5.xxx (0..255)
  char gaInRGB[16] = "";     // DPST-232-600, 3 bytes [R,G,B]
  char gaInHSV[16] = "";     // DPST-232-600, 3 bytes [H_byte,S_byte,V_byte]
  char gaInRGBW[16] = "";    // DPST-251-600, 6 bytes [R,G,B,W,ext1,ext2]
  char gaInTime[16] = "";     // DPT 10.001, TimeOfDay (3 bytes)
  char gaInDate[16] = "";     // DPT 11.001, Date (3 bytes)
  char gaInDateTime[16] = ""; // DPT 19.001, DateTime (8 bytes)
  // NEW: Relative adjustment inbound GAs using DPT 3.007 (4-bit step+direction, "Dimmen Relativ")
  // each telegram encodes one relative step (no continuous ramp maintained here).
  // Mapping (bit3=direction 0=decrease 1=increase, bits2..0 step code):
  // 0=STOP (ignored), 1=100, 2=50, 3=25, 4=12, 5=6, 6=3, 7=1 (% of full scale for brightness, scaled for channels)
  char gaInBriRel[16] = KNX_DEFAULT_GA_IN_BRI_REL;   // DPT 3.007 relative brightness
  char gaInRRel[16] = "";    // DPT 3.007 relative Red
  char gaInGRel[16] = "";    // DPT 3.007 relative Green
  char gaInBRel[16] = "";    // DPT 3.007 relative Blue
  char gaInWRel[16] = "";    // DPT 3.007 relative White
  char gaInWWRel[16] = "";   // DPT 3.007 relative Warm component (translated to W+CCT)
  char gaInCWRel[16] = "";   // DPT 3.007 relative Cold component (translated to W+CCT)
  char gaInHRel[16] = "";    // DPT 3.007 relative Hue (treated as step degrees)
  char gaInSRel[16] = "";    // DPT 3.007 relative Sat
  char gaInVRel[16] = "";    // DPT 3.007 relative Value
  char gaInFxRel[16] = "";   // DPT 3.007 relative Effect index
  char gaInRGBRel[16] = "";  // DPST-232-600 relative RGB (3 bytes: R,G,B each DPT3 low nibble)
  char gaInHSVRel[16] = "";  // DPST-232-600 relative HSV (3 bytes: H,S,V each DPT3 low nibble)
  char gaInRGBWRel[16] = ""; // DPST-251-600 relative RGBW (4 or 6 bytes: R,G,B,W DPT3)

  // Outbound GAs (state feedback WLED -> KNX)
  char gaOutPower[16] = "";        // DPT 1.011 (state)
  char gaOutBri[16] = "";          // DPT 5.001 (0..100%)
  char gaOutR[16] = "";            // DPT 5.010 (0..255)
  char gaOutG[16] = "";            // DPT 5.010 (0..255)
  char gaOutB[16] = "";            // DPT 5.010 (0..255)
  char gaOutW[16] = "";            // DPT 5.010 (0..255)
  char gaOutCct[16] = "";          // DPT 7.600 (Kelvin)
  char gaOutWW[16] = "";           // DPT 5.010 (0..255)
  char gaOutCW[16] = "";           // DPT 5.010 (0..255)
  char gaOutH[16] = "";            // DPT 5.003 (Hue)
  char gaOutS[16] = "";            // DPT 5.001 (S)
  char gaOutV[16] = "";           // DPT 5.001 (V)
  char gaOutFx[16] = "";          // DPT 5.xxx
  char gaOutPreset[16] = "";      // DPT 5.xxx (0..255)
  char gaOutRGB[16] = "";         // DPST-232-600, 3 bytes
  char gaOutHSV[16] = "";         // DPST-232-600, 3 bytes
  char gaOutRGBW[16] = "";        // DPST-251-600, 6 bytes
  char gaOutIntTemp[16] = "";      // DPST-14-68 (4-byte float °C)
  char gaOutTemp[16] = "";         // DPST-14-68 (4-byte float °C) - classic Temperature usermod
  char gaOutIntTempAlarm[16] = ""; // ESP internal temp alarm GA (1-bit Alarm)
  char gaOutTempAlarm[16] = "";    // Dallas temp alarm GA (1-bit Alarm)

  // --- Alarm (DPST-1-5) configuration (°C thresholds) ---
  float intTempAlarmMaxC = 80.0f;    // trip threshold for ESP internal (°C)
  float dallasTempAlarmMaxC = 80.0f; // trip threshold for Dallas (°C)
  float tempAlarmHystC = 1.0f;       // hysteresis (°C) to clear the alarm

  // TX coalescing
  uint16_t txRateLimitMs = 200;

  // Color output mode (to limit traffic)
  // 0 = per-channel only (R,G,B,W,CCT,WW,CW,H,S,V)
  // 1 = composite only (RGB, HSV, RGBW, plus H/S/V if individually configured?)
  // 2 = both (default, current behaviour)
  uint8_t colorOutMode = 2;

  // Periodic state publish (optional)
  bool periodicEnabled = false;
  uint32_t periodicIntervalMs = 10000; // 10s

  // CCT mapping range (Kelvin) — configurable
  uint16_t kelvinMin = 3000; // BTF FCOB Dual IC RGBCCT: 3000-6000 K (label on the reel)
  uint16_t kelvinMax = 6000;

  // in class KnxIpUsermod private/public fields (config)
  // KNX IP Secure routing. The backbone key is kept in NVS, never in cfg.json (which is readable
  // over HTTP); the config shows a mask once a key is stored.
  bool secureRouting = false;
  uint16_t secureLatencyMs = 2000;   // latency tolerance of the IP backbone (ETS)
  bool backboneKeySet = false;
  uint8_t backboneKey[16] = {0};
  void applySecureRouting();
  void loadBackboneKey();
  bool storeBackboneKey(const char* hex); // "" clears the key

  bool commEnhance = false;     // Tasmota-style enhancement enable
  uint8_t commResends = 3;      // how many total sends
  uint16_t commResendGapMs = 0; // gap between repeats
  uint16_t commRxDedupMs = 700; // duplicate window

  // Auto-brightness when color changes while brightness=0
  bool autoEnableOnColor = true;      // Enable auto-brightness feature
  uint8_t autoEnableBrightness = 128; // Brightness to set (0-255)

  // Colour temperature telegrams (absolute or relative) switch the segment to pure white
  bool cctSwitchesToWhite = true;

  // Per-segment KO offset configuration
  uint8_t segmentOffsetL = 0; // Offset for main group (L)
  uint8_t segmentOffsetM = KNX_DEFAULT_SEGMENT_OFFSET_M; // Offset for middle group (M)
  uint8_t segmentOffsetN = 0; // Offset for sub group (N)

  // --- Usermod API ---
  void setup();
  void loop();
  void addToConfig(JsonObject &root);
  bool readFromConfig(JsonObject &root);
  void addToJsonInfo(JsonObject &root);
  uint16_t getId() { return USERMOD_ID_KNX_IP; }
  const char *getName() { return "KNX_IP"; }

  void appendConfigData(Print &uiScript) override; // enable UI hook

  // --- Validation helpers (callable before saving config) ---
  static bool validateGroupAddressString(const char *s);      // "x/y/z" within KNX 3-level limits
  static bool validateIndividualAddressString(const char *s); // "a.b.c" within area/line/device limits

  // --- Per-segment KO helpers ---
  uint16_t calculateSegmentGA(const char *centralGA, uint8_t segmentIndex) const;
  void registerSegmentKOs();
  void clearSegmentKOs();
  bool validateSegmentGAs() const;
  bool isGAInUse(uint16_t ga) const;
  std::vector<uint16_t> getAllUsedGAs(bool includeRegisteredSegmentGAs = true) const;
  bool hasGAConflicts(uint8_t maxSegments = 0) const;
  void analyzeGAConflicts() const;

  // --- Per-segment colour objects + status + read responses (usermod_knx_ip_segments.cpp) ---
  // Kinds of per-segment objects. Order matters: used as array index for snapshots.
  enum SegKind : uint8_t
  {
    SK_PWR = 0, // DPT 1.001 / 1.011 status
    SK_BRI,     // DPT 5.001 (segment opacity)
    SK_FX,      // DPT 5.xxx effect index
    SK_RGB,     // DPST-232-600 (3 bytes)
    SK_CCT,     // DPT 7.600 Kelvin
    SK_WW,      // DPT 5.010 warm-white component
    SK_CW,      // DPT 5.010 cold-white component
    SK_W,       // DPT 5.010 white channel
    SK_BRI_REL, // DPT 3.007 relative dimming (IN only, start/stop ramp)
    SK_CCT_REL, // DPT 3.007 relative colour temperature (IN only, start/stop ramp)
    SK_COUNT
  };
  struct SegColorKOs
  {
    uint16_t in[SK_COUNT];  // only RGB/CCT/WW/CW/W used here (PWR/BRI/FX live in GA_SEG_IN_*)
    uint16_t out[SK_COUNT]; // all kinds (PWR/BRI/FX mirror GA_SEG_OUT_*)
  };
  struct SegSnapshot
  {
    bool valid;
    uint8_t len[SK_COUNT];
    uint8_t val[SK_COUNT][3];
  };

  bool segmentColorEnabled = true; // register per-segment RGB/CCT/WW/CW/W objects + segment status
  bool answerReadRequests = true;  // reply to GroupValue_Read on status (OUT) objects
  // true: GA(segment n) = central + (n+1)*offset, so every segment (incl. segment 0) has its own GAs
  //       and the central GAs control the whole room.  false: original scheme, segment 0 == central.
  bool segmentGaFromOne = true;
  uint16_t parseCentralGA(const char *s) const; // validated "x/y/z" parse (0 = invalid/empty)

  void registerSegmentColorKOs();                                   // called at end of registerSegmentKOs()
  void clearSegmentColorKOs();                                      // called from clearSegmentKOs()
  void registerCentralReadResponders();                             // called from setup() after OUT objects
  void publishSegmentStatusIfChanged(bool force = false);           // polled from loop()
  uint8_t encodeSegmentValue(uint8_t seg, SegKind k, uint8_t *buf) const; // returns payload length (0 = n/a)
  void appendSegmentCentralGAs(std::vector<const char *> &list) const;  // extra central GAs used for segment offsets
  void onKnxSegmentCct(uint8_t segmentIndex, uint16_t kelvin);
  void onKnxSegmentWhiteSplit(uint8_t segmentIndex, int16_t ww, int16_t cw); // -1 = keep component
  void onKnxSegmentWhite(uint8_t segmentIndex, uint8_t w);

  // --- Start/stop dimming (DPT 3.007) for brightness and colour temperature (usermod_knx_ip_dimming.cpp) ---
  // KNX wall switches (e.g. MDT Glastaster II) send "brighter/darker 100%" on press and a STOP telegram
  // on release. The actuator has to ramp until STOP or until the end of the range.
  char gaInCctRel[16] = "";  // DPT 3.007 relative colour temperature (central); per segment via offsets
  uint16_t dimTimeMs = 5000;       // ramp time for 0..100 % brightness
  uint16_t cctDimTimeMs = 5000;    // ramp time for full warm..cold range
  uint8_t dimMinPct = 1;           // lowest brightness reached by dimming down (and start value when dimming up from off)
  bool dimDownSwitchOff = false;   // true: dimming down below the minimum switches the light off
  bool masterOnAllSegments = true; // central ON switches all segments on (otherwise only if none is lit)

  struct DimRamp
  {
    bool active = false;
    bool up = true;
    float pos = 0;
    int16_t target = 0;
    uint32_t lastMs = 0;
  };
  void registerDimmingKOs();                                   // called from setup()
  void startDim(int16_t segment, bool cct, uint8_t nibble);    // segment -1 = central
  void processDimRamps();                                      // called from loop()
  bool anySegmentLit() const;                                  // at least one active segment on with opacity > 0
  bool roomLit() const { return bri > 0 && anySegmentLit(); }  // used for central power status
  void switchSegmentsForMasterOn();
  uint16_t colorDimTimeMs = 6000; // ramp time for a full hue turn / 0..100 % saturation or value
  void startHsvDim(uint8_t comp, uint8_t nibble); // comp: 0 = hue, 1 = saturation, 2 = value
  // AI: below section was generated by an AI
  // Start/stop ramps for single colour channels (relative R/G/B/W/WW/CW objects, also the RGB/RGBW composites)
  enum ChanKind : uint8_t { CH_R = 0, CH_G, CH_B, CH_W, CH_WW, CH_CW, CH_COUNT };
  void startChannelDim(uint8_t ch, uint8_t nibble);
  uint8_t channelValue(uint8_t ch);             // current value 0..255 (WW/CW: share of W by CCT)
  void applyChannelValue(uint8_t ch, uint8_t v); // set one channel on the selected segments
  // AI: end

  // AI: below section was generated by an AI
  // --- Additional central switching GAs + KNX bus clock (usermod_knx_ip_central_clock.cpp) ---
  // Wall panels such as the Zennio CX40 send "all lights floor/house" only on central GAs. The KNX core
  // keeps one callback per GA, so the master power input gets up to two extra GAs that call the same
  // handler (power only, no segment offsets). The power status (GA out: power) is sent as usual.
  char gaInPowerCentral1[16] = KNX_DEFAULT_GA_IN_POWER_CENTRAL_1; // DPT 1.001, e.g. "all lights OG"
  char gaInPowerCentral2[16] = KNX_DEFAULT_GA_IN_POWER_CENTRAL_2; // DPT 1.001, e.g. "all lights house"
  // Bus clock: this controller sends WLED's local time (NTP + WLED time zone) to the bus.
  // Enable it on ONE controller only.
  bool clockSendEnabled = false;
  uint16_t clockSendIntervalMin = 60; // cyclic send interval; also sent once after start / time sync
  char gaOutTime[16] = "";            // DPT 10.001 TimeOfDay (3 bytes)
  char gaOutDate[16] = "";            // DPT 11.001 Date (3 bytes)
  void registerPowerCentralKOs();     // called from setup() after the power input
  void registerClockKOs();            // called from setup() after the OUT objects
  void processClock();                // called from loop()
  bool clockTimeValid() const;        // WLED time is synced from NTP (directly or via WLED UDP sync)
  bool currentKnxTime(uint8_t out[3]) const; // false if the time is not valid
  bool currentKnxDate(uint8_t out[3]) const;
  // weekdayMon1: 1 = Monday .. 7 = Sunday, 0 = no day
  static void encodeKnxTime(uint8_t weekdayMon1, uint8_t hour, uint8_t minute, uint8_t second, uint8_t out[3]);
  // year: full year 1990..2089 (DPT 11.001 stores 0..99, >= 90 means 19xx)
  static void encodeKnxDate(uint8_t day, uint8_t month, uint16_t year, uint8_t out[3]);
  // AI: end

  // GA table for Info panel display
  String getGATableHTML() const;

  // Test methods
  void testGAConflictDetection();
  void testValidationIntegration();
  void runGAConflictTests();

  // GUI error notification
  void checkGAConflictsAndNotifyGUI();

private:
  // --- TX coalescing flags/timer ---
  unsigned long _nextTxAt = 0;
  bool _pendingTxPower = false, _pendingTxBri = false, _pendingTxFx = false;
  bool _pendingTxColor = false;  // any RGBW/CCT change pending
  bool _pendingTxPreset = false; // preset index change pending
  uint32_t _lastPeriodicMs = 0;  // last time we scheduled a periodic publish
  // Diagnostics: count how many times publishState() actually runs
  uint32_t _publishSeq = 0;

  // --- GA caches ---
  uint16_t GA_IN_W = 0, GA_IN_CCT = 0, GA_IN_WW = 0, GA_IN_CW = 0;
  uint16_t GA_OUT_W = 0, GA_OUT_CCT = 0, GA_OUT_WW = 0, GA_OUT_CW = 0;
  uint16_t GA_IN_RGB = 0, GA_IN_HSV = 0, GA_IN_RGBW = 0;
  uint16_t GA_IN_H = 0, GA_IN_S = 0, GA_IN_V = 0;
  uint16_t GA_IN_PWR = 0, GA_IN_BRI = 0, GA_IN_R = 0, GA_IN_G = 0;
  uint16_t GA_IN_B = 0, GA_IN_FX = 0, GA_IN_PRESET = 0, GA_IN_PRE = 0;
  uint16_t GA_IN_TIME = 0, GA_IN_DATE = 0, GA_IN_DATETIME = 0;
  uint16_t GA_IN_BRI_REL = 0, GA_IN_R_REL = 0, GA_IN_G_REL = 0, GA_IN_B_REL = 0;
  uint16_t GA_IN_W_REL = 0, GA_IN_WW_REL = 0, GA_IN_CW_REL = 0;
  uint16_t GA_IN_H_REL = 0, GA_IN_S_REL = 0, GA_IN_V_REL = 0, GA_IN_FX_REL = 0;
  uint16_t GA_IN_RGB_REL = 0, GA_IN_HSV_REL = 0, GA_IN_RGBW_REL = 0;

  uint16_t GA_OUT_RGB = 0, GA_OUT_HSV = 0, GA_OUT_RGBW = 0;
  uint16_t GA_OUT_H = 0, GA_OUT_S = 0, GA_OUT_V = 0;
  uint16_t GA_OUT_INT_TEMP = 0, GA_OUT_TEMP = 0;
  uint16_t GA_OUT_INT_TEMP_ALARM = 0, GA_OUT_TEMP_ALARM = 0;
  uint16_t GA_OUT_PWR = 0, GA_OUT_BRI = 0, GA_OUT_R = 0, GA_OUT_G = 0;
  uint16_t GA_OUT_B = 0, GA_OUT_FX = 0, GA_OUT_PRESET = 0, GA_OUT_PRE = 0;

  // Per-segment KO caches (dynamically sized based on actual segments)
  uint16_t *GA_SEG_IN_PWR = nullptr;  // Array of power input GAs per segment
  uint16_t *GA_SEG_IN_BRI = nullptr;  // Array of brightness input GAs per segment
  uint16_t *GA_SEG_IN_FX = nullptr;   // Array of effect input GAs per segment
  uint16_t *GA_SEG_OUT_PWR = nullptr; // Array of power output GAs per segment
  uint16_t *GA_SEG_OUT_BRI = nullptr; // Array of brightness output GAs per segment
  uint16_t *GA_SEG_OUT_FX = nullptr;  // Array of effect output GAs per segment
  uint8_t numSegments = 0;            // Current number of segments

  // Per-segment colour objects / status snapshots (sized to numSegments)
  std::vector<SegColorKOs> _segKOs;
  std::vector<SegSnapshot> _segSnap;
  uint32_t _lastSegPollMs = 0;
  uint16_t _lastSegCount = 0xFFFF;
  uint32_t _segCountChangedAt = 0;

  // Dimming ramps
  uint16_t GA_IN_CCT_REL = 0;
  DimRamp _dimBri, _dimCct;                  // central
  DimRamp _dimHue, _dimSat, _dimVal;         // central colour (HSV) ramps
  DimRamp _dimCh[CH_COUNT];                  // central single-channel ramps (R,G,B,W,WW,CW)
  float _hsvH = 0, _hsvS = 0, _hsvV = 0;     // colour state while an HSV ramp runs
  // AI: below section was generated by an AI
  // HSV memory: black (V=0) has no hue/saturation and white/grey (S=0) has no hue. Without a memory,
  // dimming V to 0 and back up (or S to 0 and back) would lose the colour, and the status would jump to 0°.
  float _memH = 0, _memS = 1, _memV = 1;
  uint32_t _memRGB = 0xFFFFFFFFu;            // RGB last applied via applyHSV (0xFFFFFFFF = none)
  void currentHsv(uint8_t r, uint8_t g, uint8_t b, float &hDeg, float &s01, float &v01);
  // AI: end
  std::vector<DimRamp> _segDimBri, _segDimCct; // per segment (sized to numSegments)
  uint32_t _lastDimTickMs = 0;
  bool _dimTransitionOverride = false;
  uint16_t _savedTransition = 0;

  // AI: below section was generated by an AI
  // Central switching GAs and bus clock
  uint16_t GA_IN_PWR_C1 = 0, GA_IN_PWR_C2 = 0;
  uint16_t GA_OUT_TIME = 0, GA_OUT_DATE = 0;
  bool _clockSentOnce = false;     // first send after start / rebuild done
  uint32_t _clockValidSinceMs = 0; // first loop with valid time (0 = not valid yet)
  uint32_t _clockLastSendMs = 0;
  uint32_t _clockSendCount = 0;
  // AI: end

  // Track last preset value we set (used for OUT if configured)
  uint8_t _lastPreset = 0;
  uint8_t LAST_R = 0, LAST_G = 0, LAST_B = 0;
  uint8_t LAST_W = 0;     // 0..255
  uint8_t LAST_CCT = 127; // 0=warm, 255=cold

  // Last alarm states to send only on change
  bool lastIntTempAlarmState = false;
  bool lastDallasTempAlarmState = false;

  // Outbound state
  void publishState();
  void scheduleStatePublish();

  // handlers (KNX -> WLED)
  void onKnxPower(bool on);
  void onKnxBrightness(uint8_t pct); // 0..100
  void onKnxRGB(uint8_t r, uint8_t g, uint8_t b);
  void onKnxEffect(uint8_t fxIndex);
  void onKnxPreset(uint8_t preset);
  void onKnxWhite(uint8_t v);     // 0..255
  void onKnxCct(uint16_t kelvin); // Kelvin (DPT 7.600)
  void onKnxWW(uint8_t v);        // 0..255
  void onKnxCW(uint8_t v);        // 0..255
  void onKnxRGBW(uint8_t r, uint8_t g, uint8_t b, uint8_t w);
  void onKnxHSV(float hDeg, float s01, float v01);
  void onKnxH(float hDeg);
  void onKnxS(float s01);
  void onKnxV(float v01);
  void onKnxTime_10_001(const uint8_t *p, uint8_t len);     // expects 3 bytes -> time_of_day_t
  void onKnxDate_11_001(const uint8_t *p, uint8_t len);     // expects 3 bytes -> date_t
  void onKnxDateTime_19_001(const uint8_t *p, uint8_t len); // expects 8 bytes
  void onKnxBrightnessRel(uint8_t dpt3);
  void onKnxColorRel(uint8_t channel, uint8_t dpt3); // channel: 0=R 1=G 2=B 3=W
  void onKnxWhiteRel(uint8_t dpt3);
  void onKnxWWRel(uint8_t dpt3);
  void onKnxCWRel(uint8_t dpt3);
  void onKnxHueRel(uint8_t dpt3);
  void onKnxSatRel(uint8_t dpt3);
  void onKnxValRel(uint8_t dpt3);
  void onKnxEffectRel(uint8_t dpt3);
  void onKnxRGBRel(uint8_t rCtl, uint8_t gCtl, uint8_t bCtl);
  void onKnxHSVRel(uint8_t hCtl, uint8_t sCtl, uint8_t vCtl);
  void onKnxRGBWRel(uint8_t rCtl, uint8_t gCtl, uint8_t bCtl, uint8_t wCtl);
  void adjustWhiteSplitRel(int16_t delta, bool adjustWarm); // delta applied to derived warm (adjustWarm=true) or cold component

  // Per-segment KO handlers
  void onKnxSegmentPower(uint8_t segmentIndex, bool on);
  void onKnxSegmentBrightness(uint8_t segmentIndex, uint8_t pct);
  void onKnxSegmentRGB(uint8_t segmentIndex, uint8_t r, uint8_t g, uint8_t b);
  void onKnxSegmentEffect(uint8_t segmentIndex, uint8_t fxIndex);

  void evalAndPublishTempAlarm(uint16_t ga, float tempC, float maxC, bool &lastState, const char *tag);

  // System clock
  void setSystemClockYMDHMS(int year, int month, int day, int hour, int minute, int second);
  void setSystemClockYMDHMS_withDST(int year, int month, int day, int hour, int minute, int second, int isDst /* -1 auto, 0 standard, 1 DST */);

  // helper to apply current LAST_W/LAST_CCT to the active color
  void applyWhiteAndCct();
  void switchToWhite(Segment &seg); // RGB off, white channel on (only if cctSwitchesToWhite)
  static void rgbToHsv(uint8_t r, uint8_t g, uint8_t b, float &hDeg, float &s01, float &v01);
  static void hsvToRgb(float hDeg, float s01, float v01, uint8_t &r, uint8_t &g, uint8_t &b);
  static inline uint8_t hueDegToByte(float hDeg)
  {
    while (hDeg < 0)
      hDeg += 360.f;
    while (hDeg >= 360)
      hDeg -= 360.f;
    return (uint8_t)roundf(hDeg * 255.f / 360.f);
  }
  static inline float byteToHueDeg(uint8_t hb) { return (hb * 360.f) / 255.f; }
  static inline uint8_t pct01ToByte(float p)
  {
    if (p < 0)
      p = 0;
    if (p > 1)
      p = 1;
    return (uint8_t)roundf(p * 255.f);
  }
  static inline float byteToPct01(uint8_t b) { return b / 255.f; }
  void applyHSV(float hDeg, float s01, float v01, bool preserveWhite = true); // Unified HSV application path. preserveWhite=true keeps existing independent white channel when applying new RGB.

  bool readEspInternalTempC(float &outC) const; // Internal_temperature_v2 only
  bool readDallasTempC(float &outC) const;      // DS18B20 usermod only
  void publishTemperatureIfChanged();           // send only if temperature actually changed

  // mapping helpers
  uint8_t kelvinToCct255(uint16_t k) const;
  uint16_t cct255ToKelvin(uint8_t cct) const;

  // Change-tracking to publish on GUI updates (debounced)
  uint8_t _lastSentBri = 255;
  bool _lastSentOn = true;
  uint32_t _lastUiSendMs = 0;
  uint8_t _lastFxSent = 0xFF;                // last effect index we published
  int16_t _lastPresetSent = -1;              // last preset number we published
  const uint16_t _minUiSendIntervalMs = 300; // debounce window
};
