#include "pros/apix.h"
#include "liblvgl/lvgl.h"
#include "ui.h"
#include "config.h"
#include <cstring>
#include <cstdio>
#include "auton_paths.h"
#include <cstdlib>
#include <vector>
#include <atomic>
#include <cmath>

// Screens
static lv_obj_t* homeScreen;
static lv_obj_t* fieldScreen;

// Auton selection enum
AutonMode selectedAuton = AUTON_NONE;

// ========================================================================
// Layout (480 x 240)
//   HOME:   top bar  : pose, battery, selected auton
//           left     : SENSORS - one row per sensor / motor group, dot = status
//                      green = plugged in and reading, orange = check it, red = missing
//           right    : LOG with two tabs (Resets / Lift), cascade height, Auton Select
//   AUTONS: left     : auton buttons + Back
//           right    : field map - white = planned path (src/auton_paths.cpp),
//                      red = where the robot actually drove the last time that auton ran
// Low CPU: labels only change when their text changes, sensors refresh 5x/s and only while
// the home screen is showing, the map only redraws when the auton or the recorded path changes.
// ========================================================================
static const uint32_t C_BG    = 0x101014;
static const uint32_t C_PANEL = 0x1B1B22;
static const uint32_t C_TEXT  = 0xDDDDDD;
static const uint32_t C_DIM   = 0x8A8A99;
static const uint32_t C_OK    = 0x2ECC71;
static const uint32_t C_WARN  = 0xF39C12;
static const uint32_t C_BAD   = 0xE74C3C;
static const uint32_t C_ACCENT = 0x00AAFF;

static lv_obj_t* panel(lv_obj_t* parent, int x, int y, int w, int h) {
    lv_obj_t* o = lv_obj_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_set_pos(o, x, y);
    lv_obj_set_size(o, w, h);
    lv_obj_set_style_bg_color(o, lv_color_hex(C_PANEL), 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(o, 6, 0);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE);
    return o;
}

static lv_obj_t* text(lv_obj_t* parent, int x, int y, const lv_font_t* font, uint32_t color) {
    lv_obj_t* l = lv_label_create(parent);
    lv_label_set_text(l, "");
    lv_obj_set_pos(l, x, y);
    lv_obj_set_style_text_font(l, font, 0);
    lv_obj_set_style_text_color(l, lv_color_hex(color), 0);
    return l;
}

// only touch the label if the text changed (no redraw otherwise)
static void setText(lv_obj_t* l, const char* t) {
    if (std::strcmp(lv_label_get_text(l), t) != 0) lv_label_set_text(l, t);
}

static lv_obj_t* smallButton(lv_obj_t* parent, int x, int y, int w, int h, const char* label) {
    lv_obj_t* b = lv_button_create(parent);
    lv_obj_set_pos(b, x, y);
    lv_obj_set_size(b, w, h);
    lv_obj_set_style_bg_color(b, lv_color_hex(0x33333D), 0);
    lv_obj_set_style_radius(b, 6, 0);
    lv_obj_set_style_shadow_width(b, 0, 0);
    lv_obj_t* l = lv_label_create(b);
    lv_label_set_text(l, label);
    lv_obj_set_style_text_font(l, &lv_font_montserrat_14, 0);
    lv_obj_center(l);
    return b;
}

// ---------------- HOME ----------------
static lv_obj_t* topPose;
static lv_obj_t* topRight;
enum { ROW_IMU, ROW_TRACK, ROW_LIFT_ROT, ROW_LIFT_DIST, ROW_LEFT_DIST, ROW_BACK_DIST, ROW_COLOR,
       ROW_DRIVE, ROW_LIFT_MTR, ROW_CLAW, ROW_TOGGLE, ROW_COUNT };
static lv_obj_t* rowDot[ROW_COUNT];
static lv_obj_t* rowText[ROW_COUNT];
static lv_obj_t* logLabel;
static lv_obj_t* resetsTab;
static lv_obj_t* liftTab;
static lv_obj_t* timeTab;
enum { TAB_RESETS, TAB_LIFT, TAB_TIME };
static int logTab = SCREEN_SHOW_RESETS ? TAB_RESETS : TAB_LIFT;
static lv_obj_t* cascadeLabel;
static lv_obj_t* liftLabel;

static void styleTabs() {
    lv_obj_set_style_bg_color(resetsTab, lv_color_hex(logTab == TAB_RESETS ? C_ACCENT : 0x33333D), 0);
    lv_obj_set_style_bg_color(liftTab, lv_color_hex(logTab == TAB_LIFT ? C_ACCENT : 0x33333D), 0);
    lv_obj_set_style_bg_color(timeTab, lv_color_hex(logTab == TAB_TIME ? C_ACCENT : 0x33333D), 0);
}

void buildHomeScreen() {
    lv_obj_set_style_bg_color(homeScreen, lv_color_hex(C_BG), 0);

    topPose = text(homeScreen, 6, 3, &lv_font_montserrat_14, C_TEXT);
    topRight = text(homeScreen, 250, 3, &lv_font_montserrat_14, C_DIM);

    // sensors
    lv_obj_t* left = panel(homeScreen, 4, 22, 236, 214);
    lv_obj_t* title = text(left, 8, 3, &lv_font_montserrat_12, C_DIM);
    lv_label_set_text(title, "SENSORS");
    for (int i = 0; i < ROW_COUNT; ++i) {
        const int y = 20 + i * 17;
        lv_obj_t* dot = lv_obj_create(left);
        lv_obj_remove_style_all(dot);
        lv_obj_set_size(dot, 8, 8);
        lv_obj_set_pos(dot, 8, y + 4);
        lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
        lv_obj_set_style_bg_color(dot, lv_color_hex(C_DIM), 0);
        rowDot[i] = dot;
        rowText[i] = text(left, 22, y, &lv_font_montserrat_12, C_TEXT);
    }

    // log
    lv_obj_t* right = panel(homeScreen, 244, 22, 232, 172);
    resetsTab = smallButton(right, 6, 4, 68, 22, "Resets");
    liftTab = smallButton(right, 78, 4, 68, 22, "Lift");
    timeTab = smallButton(right, 150, 4, 68, 22, "Time");
    lv_obj_add_event_cb(resetsTab, [](lv_event_t*) { logTab = TAB_RESETS; styleTabs(); }, LV_EVENT_CLICKED, nullptr);
    lv_obj_add_event_cb(liftTab, [](lv_event_t*) { logTab = TAB_LIFT; styleTabs(); }, LV_EVENT_CLICKED, nullptr);
    lv_obj_add_event_cb(timeTab, [](lv_event_t*) { logTab = TAB_TIME; styleTabs(); }, LV_EVENT_CLICKED, nullptr);
    styleTabs();
    logLabel = text(right, 6, 31, &lv_font_montserrat_10, C_TEXT);
    cascadeLabel = text(right, 6, 136, &lv_font_montserrat_10, C_TEXT);
    liftLabel = text(right, 6, 153, &lv_font_montserrat_10, C_DIM);

    lv_obj_t* autonBtn = smallButton(homeScreen, 300, 200, 176, 36, "Auton Select");
    lv_obj_set_style_bg_color(autonBtn, lv_color_hex(C_ACCENT), 0);
    lv_obj_add_event_cb(autonBtn, [](lv_event_t*) { lv_screen_load(fieldScreen); }, LV_EVENT_CLICKED, nullptr);
}

// is the right kind of device plugged into this port?
static bool plugged(int port, pros::c::v5_device_e_t type) {
    if (port == 0) return false;
    return pros::c::registry_get_plugged_type(static_cast<uint8_t>(std::abs(port) - 1)) == type;
}

static void setRow(int row, uint32_t color, const char* t) {
    lv_obj_set_style_bg_color(rowDot[row], lv_color_hex(color), 0);   // no redraw if unchanged
    setText(rowText[row], t);
}

// motor group row: all plugged in? hottest temperature?
static void motorRow(int row, const char* name, const std::vector<std::int8_t>& ports,
                     const std::vector<double>& temps, const std::vector<std::int32_t>& milliamps,
                     const char* extra) {
    char missing[32] = "";
    double hottest = 0;
    double amps = 0;   // total current draw of the group
    for (std::int32_t ma : milliamps) if (ma != PROS_ERR && ma > 0) amps += ma / 1000.0;
    for (std::size_t i = 0; i < ports.size(); ++i) {
        if (!plugged(ports[i], pros::c::E_DEVICE_MOTOR)) {
            char p[6];
            std::snprintf(p, sizeof(p), "%s%d", missing[0] ? "," : "", std::abs(ports[i]));
            std::strncat(missing, p, sizeof(missing) - std::strlen(missing) - 1);
        } else if (i < temps.size() && temps[i] != PROS_ERR_F && temps[i] > hottest) {
            hottest = temps[i];
        }
    }
    char t[64];
    if (missing[0]) {
        std::snprintf(t, sizeof(t), "%s  MISSING %s", name, missing);
        setRow(row, C_BAD, t);
    } else {
        std::snprintf(t, sizeof(t), "%s  %.0f C  %.1f A%s", name, hottest, amps, extra);
        setRow(row, hottest >= 55 ? C_BAD : hottest >= 45 ? C_WARN : C_OK, t);
    }
}

static void updateSensors() {
    char t[64];
    // IMU
    const int imuPort = imu.get_port();
    const double heading = imu.get_heading();
    if (!plugged(imuPort, pros::c::E_DEVICE_IMU)) { std::snprintf(t, sizeof(t), "IMU %d  MISSING", imuPort); setRow(ROW_IMU, C_BAD, t); }
    else if (imu.is_calibrating()) { std::snprintf(t, sizeof(t), "IMU %d  calibrating", imuPort); setRow(ROW_IMU, C_WARN, t); }
    else { std::snprintf(t, sizeof(t), "IMU %d  %.1f deg", imuPort, heading); setRow(ROW_IMU, C_OK, t); }

    // rotation sensors
    auto rotRow = [&](int row, const char* name, pros::Rotation& r) {
        const int port = r.get_port();
        if (!plugged(port, pros::c::E_DEVICE_ROTATION)) { std::snprintf(t, sizeof(t), "%s %d  MISSING", name, port); setRow(row, C_BAD, t); return; }
        std::snprintf(t, sizeof(t), "%s %d  %ld deg", name, port, static_cast<long>(r.get_position() / 100));
        setRow(row, C_OK, t);
    };
    rotRow(ROW_TRACK, "Track wheel", verticalEnc);
    rotRow(ROW_LIFT_ROT, "Lift rotation", cascadeEnc);

    // distance sensors (9999 = sees nothing)
    auto distRow = [&](int row, const char* name, pros::Distance& d, bool mustSee) {
        const int port = d.get_port();
        if (!plugged(port, pros::c::E_DEVICE_DISTANCE)) { std::snprintf(t, sizeof(t), "%s %d  MISSING", name, port); setRow(row, C_BAD, t); return; }
        const std::int32_t mm = d.get();
        if (mm == PROS_ERR || mm <= 0 || mm >= 9999) {
            std::snprintf(t, sizeof(t), "%s %d  nothing seen", name, port);
            setRow(row, mustSee ? C_BAD : C_WARN, t);
            return;
        }
        std::snprintf(t, sizeof(t), "%s %d  %ld mm (%.1f in)", name, port, static_cast<long>(mm), mm / 25.4);
        setRow(row, C_OK, t);
    };
    distRow(ROW_LIFT_DIST, "Lift dist", cascadeDistance, true);
    distRow(ROW_LEFT_DIST, "Left dist", left_distance, false);
    distRow(ROW_BACK_DIST, "Back dist", back_distance, false);

    // color sensor
    const int colorPort = colorSensor.get_port();
    if (!plugged(colorPort, pros::c::E_DEVICE_OPTICAL)) { std::snprintf(t, sizeof(t), "Color %d  MISSING", colorPort); setRow(ROW_COLOR, C_BAD, t); }
    else { std::snprintf(t, sizeof(t), "Color %d  sees %s", colorPort, seenColorName()); setRow(ROW_COLOR, C_OK, t); }

    // motors
    std::vector<std::int8_t> drivePorts = leftMotors.get_port_all();
    std::vector<std::int8_t> rightPorts = rightMotors.get_port_all();
    drivePorts.insert(drivePorts.end(), rightPorts.begin(), rightPorts.end());
    std::vector<double> driveTemps = leftMotors.get_temperature_all();
    std::vector<double> rightTemps = rightMotors.get_temperature_all();
    driveTemps.insert(driveTemps.end(), rightTemps.begin(), rightTemps.end());
    std::vector<std::int32_t> driveAmps = leftMotors.get_current_draw_all();
    std::vector<std::int32_t> rightAmps = rightMotors.get_current_draw_all();
    driveAmps.insert(driveAmps.end(), rightAmps.begin(), rightAmps.end());
    motorRow(ROW_DRIVE, "Drive", drivePorts, driveTemps, driveAmps, "");
    motorRow(ROW_LIFT_MTR, "Lift motors", cascadeMotors.get_port_all(), cascadeMotors.get_temperature_all(),
             cascadeMotors.get_current_draw_all(), "");
    char clawExtra[24];
    std::snprintf(clawExtra, sizeof(clawExtra), "  %s", clawStatus);
    motorRow(ROW_CLAW, "Claw", {static_cast<std::int8_t>(claw_motor.get_port())}, {claw_motor.get_temperature()},
             {claw_motor.get_current_draw()}, clawExtra);
    motorRow(ROW_TOGGLE, "Toggle", {static_cast<std::int8_t>(toggle_motor.get_port())}, {toggle_motor.get_temperature()},
             {toggle_motor.get_current_draw()}, "");
}

static void updateHome() {
    char t[96];
    const lemlib::Pose pose = chassis.getPose();
    std::snprintf(t, sizeof(t), "X %.1f   Y %.1f   H %.1f", pose.x, pose.y, pose.theta);
    setText(topPose, t);
    // total current the whole robot is drawing from the battery
    const std::int32_t batteryMa = pros::battery::get_current();
    std::snprintf(t, sizeof(t), "Bat %d%% %.1fA  Auton: %s",
                  static_cast<int>(pros::battery::get_capacity()),
                  batteryMa == PROS_ERR ? 0.0 : std::abs(batteryMa) / 1000.0, autonName(selectedAuton));
    setText(topRight, t);

    updateSensors();

    // log tab
    char log[8 * 52];
    log[0] = '\0';
    if (logTab == TAB_TIME) {
        // total + the 6 slowest steps of the last auton
        const int n = lapCount();
        if (n == 0) {
            std::strcpy(log, "no timed steps yet\nadd lap(\"name\") in the auton");
        } else {
            std::snprintf(log, sizeof(log), "Total %.1f s, slowest steps:\n", lapTotalSeconds());
            bool used[LAP_MAX] = {};
            for (int k = 0; k < 6 && k < n; ++k) {
                int best = -1;
                for (int i = 0; i < n; ++i)
                    if (!used[i] && (best < 0 || lapSeconds(i) > lapSeconds(best))) best = i;
                used[best] = true;
                char line[52];
                std::snprintf(line, sizeof(line), "%.2f s  #%d %s\n", lapSeconds(best), best + 1, lapName(best));
                std::strncat(log, line, sizeof(log) - std::strlen(log) - 1);
            }
        }
    } else {
        const bool resets = logTab == TAB_RESETS;
        const int n = resets ? RESET_LOG_SIZE : LIFT_HISTORY_SIZE;
        for (int i = 0; i < n; ++i) {
            const char* line = resets ? resetLog[i] : liftHistory[i];
            if (line[0] == '\0') break;
            std::strcat(log, line);
            std::strcat(log, "\n");
        }
        if (log[0] == '\0') std::strcpy(log, resets ? "no resets yet" : "no lift moves yet");
    }
    setText(logLabel, log);

    const double h = getCascadeHeight();
    if (CASCADE_INCHES_PER_DEG == 0) {
        std::snprintf(t, sizeof(t), "Cascade %.1f in (distance only)", h);
    } else {
        std::snprintf(t, sizeof(t), "Cascade %.1f in  dist %.1f%s", h, cascadeDistHeight,
                      cascadeSensorsAgree ? "" : "  DISAGREE");
    }
    setText(cascadeLabel, t);
    std::snprintf(t, sizeof(t), "Lift: %s  bad reads %d", liftStopReason, cascadeBadReads);
    setText(liftLabel, t);
}

// ---------------- AUTON SELECT + FIELD MAP ----------------
static const AutonMode BUTTON_AUTONS[] = {AUTON_SKILLS, AUTON_auton1, AUTON_auton2, AUTON_auton3, AUTON_auton4, AUTON_test};
static const int BUTTON_COUNT = sizeof(BUTTON_AUTONS) / sizeof(BUTTON_AUTONS[0]);
static lv_obj_t* autonButtons[BUTTON_COUNT];
static lv_obj_t* mapInfo;

static const int MAP_X = 252, MAP_Y = 8, MAP_SIZE = 224;
static const float MAP_SCALE = MAP_SIZE / 144.0f;   // field is 144" wide, center = (0, 0)
static lv_obj_t* mapPath;
static lv_obj_t* mapTrace;
static lv_obj_t* mapStart;
static const int MAX_PATH_POINTS = 128;
static const int MAX_TRACE_DRAW = 200;
static lv_point_precise_t pathPoints[MAX_PATH_POINTS];
static lv_point_precise_t tracePoints[MAX_TRACE_DRAW];

// recorded "last run" (filled by a tiny task during autonomous, read here)
static const int TRACE_CAPACITY = 900;                // 90 s at 10 samples/s
static float traceX[TRACE_CAPACITY], traceY[TRACE_CAPACITY];
static std::atomic<int> traceCount{0};
static std::atomic<bool> traceRecording{false};
static AutonMode traceAuton = AUTON_NONE;

static lv_point_precise_t toMap(float x, float y) {
    return {static_cast<lv_value_precise_t>((x + 72.0f) * MAP_SCALE),
            static_cast<lv_value_precise_t>((72.0f - y) * MAP_SCALE)};
}

static lv_obj_t* mapLine(lv_obj_t* map, uint32_t color, int width) {
    lv_obj_t* l = lv_line_create(map);
    lv_obj_set_style_line_color(l, lv_color_hex(color), 0);
    lv_obj_set_style_line_width(l, width, 0);
    lv_obj_set_style_line_rounded(l, true, 0);
    return l;
}

void buildFieldScreen() {
    lv_obj_set_style_bg_color(fieldScreen, lv_color_hex(C_BG), 0);

    for (int i = 0; i < BUTTON_COUNT; ++i) {
        lv_obj_t* b = smallButton(fieldScreen, 6, 6 + i * 34, 112, 30, autonName(BUTTON_AUTONS[i]));
        lv_obj_add_event_cb(b, [](lv_event_t* e) {
            selectedAuton = static_cast<AutonMode>(reinterpret_cast<intptr_t>(lv_event_get_user_data(e)));
        }, LV_EVENT_CLICKED, reinterpret_cast<void*>(static_cast<intptr_t>(BUTTON_AUTONS[i])));
        autonButtons[i] = b;
    }
    lv_obj_t* back = smallButton(fieldScreen, 6, 208, 112, 28, "Back");
    lv_obj_add_event_cb(back, [](lv_event_t*) { lv_screen_load(homeScreen); }, LV_EVENT_CLICKED, nullptr);

    mapInfo = text(fieldScreen, 126, 8, &lv_font_montserrat_12, C_TEXT);
    lv_obj_set_width(mapInfo, 122);
    lv_label_set_long_mode(mapInfo, LV_LABEL_LONG_WRAP);

    // field: 6x6 tiles
    lv_obj_t* map = lv_obj_create(fieldScreen);
    lv_obj_remove_style_all(map);
    lv_obj_set_pos(map, MAP_X, MAP_Y);
    lv_obj_set_size(map, MAP_SIZE, MAP_SIZE);
    lv_obj_set_style_bg_color(map, lv_color_hex(0x24242C), 0);
    lv_obj_set_style_bg_opa(map, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(map, lv_color_hex(0x55556A), 0);
    lv_obj_set_style_border_width(map, 1, 0);
    lv_obj_remove_flag(map, LV_OBJ_FLAG_SCROLLABLE);
    static lv_point_precise_t grid[10][2];
    for (int i = 1; i < 6; ++i) {
        const lv_value_precise_t p = static_cast<lv_value_precise_t>(i * MAP_SIZE / 6);
        grid[i - 1][0] = {p, 0};
        grid[i - 1][1] = {p, MAP_SIZE};
        grid[i + 4][0] = {0, p};
        grid[i + 4][1] = {MAP_SIZE, p};
    }
    for (int i = 0; i < 10; ++i) {
        lv_obj_t* g = mapLine(map, 0x3A3A48, 1);
        lv_line_set_points(g, grid[i], 2);
    }
    mapTrace = mapLine(map, C_BAD, 2);
    mapPath = mapLine(map, 0xFFFFFF, 2);
    mapStart = lv_obj_create(map);
    lv_obj_remove_style_all(mapStart);
    lv_obj_set_size(mapStart, 9, 9);
    lv_obj_set_style_radius(mapStart, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(mapStart, lv_color_hex(C_OK), 0);
    lv_obj_set_style_bg_opa(mapStart, LV_OPA_COVER, 0);
    lv_obj_add_flag(mapStart, LV_OBJ_FLAG_HIDDEN);
}

static AutonMode shownAuton = static_cast<AutonMode>(-1);
static int shownTraceCount = -1;

static void updateField() {
    for (int i = 0; i < BUTTON_COUNT; ++i) {
        lv_obj_set_style_bg_color(autonButtons[i],
            lv_color_hex(BUTTON_AUTONS[i] == selectedAuton ? C_ACCENT : 0x33333D), 0);
    }

    const bool autonChanged = selectedAuton != shownAuton;
    if (autonChanged) {
        shownAuton = selectedAuton;
        const AutonPath path = getAutonPath(selectedAuton);
        const int n = path.count < MAX_PATH_POINTS ? path.count : MAX_PATH_POINTS;
        for (int i = 0; i < n; ++i) pathPoints[i] = toMap(path.points[i].x, path.points[i].y);
        lv_line_set_points_mutable(mapPath, pathPoints, static_cast<uint32_t>(n));
        if (n > 0) {
            lv_obj_set_pos(mapStart, static_cast<int32_t>(pathPoints[0].x) - 4, static_cast<int32_t>(pathPoints[0].y) - 4);
            lv_obj_remove_flag(mapStart, LV_OBJ_FLAG_HIDDEN);
        } else {
            lv_obj_add_flag(mapStart, LV_OBJ_FLAG_HIDDEN);
        }
        char t[160];
        std::snprintf(t, sizeof(t), "%s\n%d path points\n\nwhite = plan\nred = last run\ngreen = start%s",
                      autonName(selectedAuton), path.count,
                      path.count == 0 ? "\n\n(no coordinates -\nrun tools/gen_auton_paths.py)" : "");
        setText(mapInfo, t);
        shownTraceCount = -1;
    }

    // last-run trace for this auton (decimated to MAX_TRACE_DRAW points)
    const int count = traceAuton == selectedAuton ? traceCount.load() : 0;
    if (count != shownTraceCount) {
        shownTraceCount = count;
        const int step = count / MAX_TRACE_DRAW + 1;
        int n = 0;
        for (int i = 0; i < count && n < MAX_TRACE_DRAW; i += step) tracePoints[n++] = toMap(traceX[i], traceY[i]);
        lv_line_set_points_mutable(mapTrace, tracePoints, static_cast<uint32_t>(n));
    }
}

// ---- path recorder (called from autonomous) ----
void uiRecordPathStart(AutonMode mode) {
    static bool taskStarted = false;
    traceAuton = mode;
    traceCount = 0;
    traceRecording = true;
    if (!taskStarted) {
        taskStarted = true;
        pros::Task([] {
            while (true) {
                if (traceRecording) {
                    const int i = traceCount.load();
                    if (i < TRACE_CAPACITY) {
                        const lemlib::Pose p = chassis.getPose();
                        traceX[i] = p.x;
                        traceY[i] = p.y;
                        traceCount = i + 1;
                    }
                }
                pros::delay(100);
            }
        });
    }
}

void uiRecordPathStop() {
    traceRecording = false;
}

// ------------------------
// Init UI
// ------------------------
static void buildUi() {
    homeScreen = lv_obj_create(NULL);
    fieldScreen = lv_obj_create(NULL);
    buildHomeScreen();
    buildFieldScreen();
    lv_screen_load(homeScreen);
}

// ------------------------
// Update (called every 50 ms by the UI timer, inside LVGL's task)
// ------------------------
void uiUpdate() {
    static uint32_t lastHome = 0;
    static uint32_t lastField = 0;
    if (lv_screen_active() == homeScreen) {
        if (lv_tick_elaps(lastHome) >= 200) {          // 5x per second is plenty
            lastHome = lv_tick_get();
            updateHome();
        }
    } else if (lv_screen_active() == fieldScreen) {
        if (lv_tick_elaps(lastField) >= 250) {
            lastField = lv_tick_get();
            updateField();
        }
    }
}

// ========================================================================
// Controller screen
// ------------------------------------------------------------------------
// The V5 controller only accepts one screen update about every 50 ms, so
// ONE task does all the printing and updates one line at a time.
//
// While the robot is DISABLED (on the field / competition switch, before
// the match):
//   Line 1: Auto:< a1 >   <- LEFT / RIGHT arrows change the auton
//   Line 2: Team: Blue    <- A switches Blue / Red
//   Line 3: Sees: Red     <- what the color sensor sees
// During driver control:
//   Line 1: X and Y position
//   Line 2: Team  (RIGHT arrow still switches it, in driver.cpp)
//   Line 3: What the color sensor sees
// ========================================================================

// Order the LEFT / RIGHT arrows step through
static const AutonMode autonOrder[] = {
    AUTON_NONE, AUTON_SKILLS, AUTON_test, AUTON_auton1, AUTON_auton2, AUTON_auton3, AUTON_auton4
};
static const int autonCount = sizeof(autonOrder) / sizeof(autonOrder[0]);

const char* autonName(AutonMode mode) {
    switch (mode) {
        case AUTON_SKILLS: return "Skills";
        case AUTON_test:   return "Test";
        case AUTON_auton1: return "a1";
        case AUTON_auton2: return "a2";
        case AUTON_auton3: return "a3";
        case AUTON_auton4: return "a4";
        default:           return "None";
    }
}

static void stepAuton(int direction) {
    int index = 0;
    for (int i = 0; i < autonCount; i++) {
        if (autonOrder[i] == selectedAuton) index = i;
    }
    index = (index + direction + autonCount) % autonCount;
    selectedAuton = autonOrder[index];
}

const char* seenColorName() {
    const std::int32_t proximity = colorSensor.get_proximity();
    const double hue = colorSensor.get_hue();
    const double saturation = colorSensor.get_saturation();

    if (proximity < 0 || hue < 0 || saturation < 0) return "Error";
    if (proximity < 80 || saturation < 0.1) return "None";
    if (hue >= 170 && hue <= 260) return "Blue";
    if (hue <= 30 || hue >= 330) return "Red";
    if (hue >= 40 && hue <= 80) return "Yellow";
    return "Other";
}

void controllerUiStart() {
    pros::Task controllerTask([] {
        char wanted[3][20];
        char shown[3][20] = {"", "", ""};
        int nextLine = 0;

        controller.clear();
        pros::delay(60);

        while (true) {
            const bool selecting = pros::competition::is_disabled();

            // Selector buttons only work while disabled, so they never
            // clash with the driver-control buttons.
            if (selecting) {
                if (controller.get_digital_new_press(pros::E_CONTROLLER_DIGITAL_LEFT))  stepAuton(-1);
                if (controller.get_digital_new_press(pros::E_CONTROLLER_DIGITAL_RIGHT)) stepAuton(+1);
                if (controller.get_digital_new_press(pros::E_CONTROLLER_DIGITAL_A))     isBlueTeam = !isBlueTeam;
            }

            // Line 1
            if (selecting) {
                snprintf(wanted[0], sizeof(wanted[0]), "Auto:< %s >", autonName(selectedAuton));
            } else if (pros::competition::is_autonomous()) {
                snprintf(wanted[0], sizeof(wanted[0]), "Auto: %s", autonName(selectedAuton));
            } else {
                lemlib::Pose pose = chassis.getPose();
                snprintf(wanted[0], sizeof(wanted[0]), "X:%.1f Y:%.1f", pose.x, pose.y);
            }
            // Line 2
            snprintf(wanted[1], sizeof(wanted[1]), "Team: %s", isBlueTeam ? "Blue" : "Red");
            // Line 3
            snprintf(wanted[2], sizeof(wanted[2]), "Sees: %s", seenColorName());

            // Print ONE changed line, taking turns so every line gets updated
            for (int i = 0; i < 3; i++) {
                const int line = (nextLine + i) % 3;
                if (strcmp(wanted[line], shown[line]) != 0) {
                    controller.print(line, 0, "%-15s", wanted[line]); // pad to wipe old text
                    strcpy(shown[line], wanted[line]);
                    nextLine = line + 1;
                    break;
                }
            }

            pros::delay(50);
        }
    });
}

// ========================================================================
// Calibrating screen: big "MBOTPE" logo, the O is a face (src/mbotpe_face.c) with one
// glowing red eye.
//
// The screen is two "doors" on LVGL's top layer, split by a stepped white seam:
//
//        top    |          (seam at X_TOP)
//           ____|
//    middle|               (seam at X_MID - the face sits on it)
//          |___
//    bottom    |           (seam at X_BOT)
//
// Each door is made of 3 panels (one per band). Every panel holds its own copy of the logo
// placed in screen coordinates, so each panel only shows its piece. uiOpenDoors() shakes the
// doors a little, then slides them apart, splitting the logo and the face, and reveals the
// home screen behind.
// ========================================================================
LV_IMAGE_DECLARE(mbotpe_face);

static const int SCREEN_W = 480;
static const int SCREEN_H = 240;
// seam shape (screen pixels)
static const int Y1 = 62, Y2 = 164;                   // band edges
static const int X_TOP = 262, X_MID = 222, X_BOT = 248;
// logo
static const int FACE = 84;                           // must match mbotpe_face.c
static const int FACE_X = X_MID, FACE_Y = 112;        // face center: on the middle seam
static const int LETTER_SCALE = 346;                  // 256 = normal size, 346 = 1.35x
static const uint32_t BG = 0x0B0B12;

static lv_obj_t* leftDoor = nullptr;
static lv_obj_t* rightDoor = nullptr;
static lv_obj_t* calStatus = nullptr;

static lv_obj_t* plainBox(lv_obj_t* parent, int w, int h, uint32_t color, bool round) {
    lv_obj_t* o = lv_obj_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_set_size(o, w, h);
    lv_obj_set_style_bg_color(o, lv_color_hex(color), 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    if (round) lv_obj_set_style_radius(o, LV_RADIUS_CIRCLE, 0);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE);
    return o;
}

static void glowCb(void* eye, int32_t v) {
    lv_obj_set_style_shadow_spread(static_cast<lv_obj_t*>(eye), v, 0);
    lv_obj_set_style_shadow_opa(static_cast<lv_obj_t*>(eye), static_cast<lv_opa_t>(120 + v * 20), 0);
}

// A big scaled letter group; (cx, cy) = where its visual center should be, in panel coords.
static void bigText(lv_obj_t* panel, const char* text, int edgeX, bool rightEdge, int cy) {
    lv_obj_t* l = lv_label_create(panel);
    lv_label_set_text(l, text);
    lv_obj_set_style_text_font(l, &lv_font_montserrat_48, 0);
    lv_obj_set_style_text_color(l, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_transform_scale(l, LETTER_SCALE, 0);
    lv_obj_set_style_transform_pivot_x(l, lv_pct(50), 0);
    lv_obj_set_style_transform_pivot_y(l, lv_pct(50), 0);
    lv_obj_update_layout(l);
    const int w = lv_obj_get_width(l);
    const int h = lv_obj_get_height(l);
    const int visualW = w * LETTER_SCALE / 256;
    const int cx = rightEdge ? edgeX - visualW / 2 : edgeX + visualW / 2;   // visual center x
    lv_obj_set_pos(l, cx - w / 2, cy - h / 2);   // scaling is around the center, so center = center
}

// The whole logo, drawn into one panel whose top-left is at (px, py) on the screen.
static void addLogo(lv_obj_t* panel, int px, int py) {
    const int fx = FACE_X - px, fy = FACE_Y - py;          // face center in panel coords
    bigText(panel, "MB", fx - FACE / 2 - 6, true, fy);
    bigText(panel, "TPE", fx + FACE / 2 + 6, false, fy);

    lv_obj_t* face = lv_image_create(panel);
    lv_image_set_src(face, &mbotpe_face);
    lv_obj_set_pos(face, fx - FACE / 2, fy - FACE / 2);

    // red cyborg eye (the face's left eye = right side of the picture):
    // metal ring, glowing red lens, bright center
    lv_obj_t* ring = plainBox(face, 15, 15, 0x9AA0A8, true);
    lv_obj_set_style_border_color(ring, lv_color_hex(0x3A3D42), 0);
    lv_obj_set_style_border_width(ring, 1, 0);
    lv_obj_align(ring, LV_ALIGN_CENTER, 17, -5);
    lv_obj_t* eye = plainBox(ring, 9, 9, 0xFF1A1A, true);
    lv_obj_center(eye);
    lv_obj_set_style_shadow_color(eye, lv_color_hex(0xFF0000), 0);
    lv_obj_set_style_shadow_width(eye, 16, 0);
    lv_obj_t* core = plainBox(eye, 3, 3, 0xFFD0D0, true);
    lv_obj_center(core);
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, eye);
    lv_anim_set_exec_cb(&a, glowCb);
    lv_anim_set_values(&a, 0, 6);
    lv_anim_set_duration(&a, 600);
    lv_anim_set_playback_duration(&a, 600);
    lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
    lv_anim_start(&a);
}

// One panel of a door: a rectangle of the background with its piece of the logo.
static void addPanel(lv_obj_t* door, int x, int y, int w, int h) {
    lv_obj_t* panel = plainBox(door, w, h, BG, false);
    lv_obj_set_pos(panel, x, y);
    addLogo(panel, x, y);
}

static const lv_point_precise_t SEAM_POINTS[] = {
    {X_TOP, 0}, {X_TOP, Y1}, {X_MID, Y1}, {X_MID, Y2}, {X_BOT, Y2}, {X_BOT, SCREEN_H},
};

static lv_obj_t* makeDoor(bool leftSide) {
    lv_obj_t* door = lv_obj_create(lv_layer_top());
    lv_obj_remove_style_all(door);
    lv_obj_set_size(door, SCREEN_W, SCREEN_H);
    lv_obj_remove_flag(door, LV_OBJ_FLAG_SCROLLABLE);
    if (leftSide) {
        addPanel(door, 0, 0, X_TOP, Y1);
        addPanel(door, 0, Y1, X_MID, Y2 - Y1);
        addPanel(door, 0, Y2, X_BOT, SCREEN_H - Y2);
    } else {
        addPanel(door, X_TOP, 0, SCREEN_W - X_TOP, Y1);
        addPanel(door, X_MID, Y1, SCREEN_W - X_MID, Y2 - Y1);
        addPanel(door, X_BOT, Y2, SCREEN_W - X_BOT, SCREEN_H - Y2);
    }
    // white seam along this door's edge
    lv_obj_t* seam = lv_line_create(door);
    lv_line_set_points(seam, SEAM_POINTS, sizeof(SEAM_POINTS) / sizeof(SEAM_POINTS[0]));
    lv_obj_set_style_line_color(seam, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_line_width(seam, 3, 0);
    return door;
}

static void buildCalibration() {
    leftDoor = makeDoor(true);
    rightDoor = makeDoor(false);

    // status in a dark pill, so the seam doesn't run through the text
    calStatus = plainBox(lv_layer_top(), 370, 36, 0x1E1E2A, false);
    lv_obj_set_style_radius(calStatus, 18, 0);
    lv_obj_set_style_border_color(calStatus, lv_color_hex(0x44445A), 0);
    lv_obj_set_style_border_width(calStatus, 1, 0);
    lv_obj_align(calStatus, LV_ALIGN_BOTTOM_MID, 0, -14);
    lv_obj_t* text = lv_label_create(calStatus);
    lv_label_set_text(text, "Calibrating... don't touch the robot");
    lv_obj_set_style_text_color(text, lv_color_hex(0xDDDDDD), 0);
    lv_obj_set_style_text_font(text, &lv_font_montserrat_16, 0);
    lv_obj_align(text, LV_ALIGN_CENTER, 14, 0);
    lv_obj_t* spin = lv_spinner_create(calStatus);
    lv_spinner_set_anim_params(spin, 1000, 200);
    lv_obj_set_size(spin, 22, 22);
    lv_obj_set_style_arc_width(spin, 3, LV_PART_MAIN);
    lv_obj_set_style_arc_width(spin, 3, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(spin, lv_color_hex(0xFF1A1A), LV_PART_INDICATOR);
    lv_obj_align_to(spin, text, LV_ALIGN_OUT_LEFT_MID, -8, 0);
}

// ---- opening: shake, then slide apart ----
static lv_obj_t* openingLeft = nullptr;
static lv_obj_t* openingRight = nullptr;

static void slideX(void* obj, int32_t x) {
    lv_obj_set_x(static_cast<lv_obj_t*>(obj), x);
}

static void deleteWhenDone(lv_anim_t* a) {
    lv_obj_delete(static_cast<lv_obj_t*>(a->var));
}

static void slideDoor(lv_obj_t* door, int32_t to) {
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, door);
    lv_anim_set_exec_cb(&a, slideX);
    lv_anim_set_values(&a, 0, to);
    lv_anim_set_duration(&a, 900);
    // speeds up, then slows down toward the end (heavy doors)
    lv_anim_set_path_cb(&a, lv_anim_path_ease_in_out);
    lv_anim_set_completed_cb(&a, deleteWhenDone);
    lv_anim_start(&a);
}

// v goes 0 -> 1000: each door rattles on its own (different speed, direction and a little
// up/down), a few pixels, fading out
static void shakeCb(void*, int32_t v) {
    const double t = v / 1000.0;
    const double fade = 1.0 - t;
    const double tau = 2 * 3.14159;
    if (openingLeft) {
        lv_obj_set_x(openingLeft, static_cast<int32_t>(4.0 * fade * std::sin(t * tau * 5)));
        lv_obj_set_y(openingLeft, static_cast<int32_t>(1.5 * fade * std::sin(t * tau * 9 + 1.0)));
    }
    if (openingRight) {
        lv_obj_set_x(openingRight, static_cast<int32_t>(-4.0 * fade * std::sin(t * tau * 7 + 2.0)));
        lv_obj_set_y(openingRight, static_cast<int32_t>(1.5 * fade * std::sin(t * tau * 6 + 0.5)));
    }
}

static void shakeDone(lv_anim_t*) {
    if (openingLeft) lv_obj_set_y(openingLeft, 0);
    if (openingRight) lv_obj_set_y(openingRight, 0);
    if (openingLeft) slideDoor(openingLeft, -SCREEN_W);
    if (openingRight) slideDoor(openingRight, SCREEN_W);
    openingLeft = openingRight = nullptr;
}

static void openDoorsNow() {
    if (calStatus) { lv_obj_delete(calStatus); calStatus = nullptr; }
    openingLeft = leftDoor;
    openingRight = rightDoor;
    leftDoor = rightDoor = nullptr;

    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, openingLeft);
    lv_anim_set_exec_cb(&a, shakeCb);
    lv_anim_set_values(&a, 0, 1000);
    lv_anim_set_duration(&a, 400);
    lv_anim_set_completed_cb(&a, shakeDone);
    lv_anim_start(&a);
}

// ========================================================================
// Thread safety
// ------------------------------------------------------------------------
// LVGL may only be used from one task at a time, and this PROS version has no LVGL lock.
// Before, initialize() built the doors / home screen and a separate task updated the labels
// while PROS's LVGL task was animating - they sometimes collided and the screen froze.
// Now ALL screen changes happen in an LVGL timer (it runs inside LVGL's own task). The
// functions below only set flags; the timer does the work.
// ========================================================================
static std::atomic<bool> wantCalibration{false};
static std::atomic<bool> wantUi{false};
static std::atomic<bool> wantOpen{false};
static bool calibrationBuilt = false;
static bool uiBuilt = false;
static bool doorsOpened = false;
static lv_timer_t* uiTimer = nullptr;

static void uiTimerCb(lv_timer_t*) {
    if (wantCalibration && !calibrationBuilt) {
        buildCalibration();
        calibrationBuilt = true;
    }
    if (wantUi && !uiBuilt) {
        buildUi();              // behind the doors (they're on the top layer)
        uiBuilt = true;
    }
    if (wantOpen && uiBuilt && !doorsOpened) {
        if (calibrationBuilt) openDoorsNow();
        doorsOpened = true;
    }
    static uint32_t lastUpdate = 0;
    if (uiBuilt && lv_tick_elaps(lastUpdate) >= 50) {
        lastUpdate = lv_tick_get();
        uiUpdate();
    }
}

static void startUiTimer() {
    if (!uiTimer) uiTimer = lv_timer_create(uiTimerCb, 20, nullptr);
}

void uiShowCalibration() { wantCalibration = true; startUiTimer(); }
void uiInit()            { wantUi = true;          startUiTimer(); }
void uiOpenDoors()       { wantOpen = true;        startUiTimer(); }
