#include "config.h"
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <sstream>

FlightConfig DefaultConfig() {
    FlightConfig c;
    c.enabled = true;
    c.takeoffHoldTime = 0.4f;
    c.powerSteps = 10;
    c.maxSpeed = 80.0f;
    c.verticalSpeed = 20.0f;
    c.acceleration = 4.0f;
    c.maxTiltDeg = 80.0f;
    c.tiltRate = 4.0f;
    c.diveThreshold = 0.6f;
    c.minFlightTime = 0.5f;
    c.landingGraceTime = 1.0f;
    c.ascendKey = 0x45;    // E
    c.descendKey = 0x51;   // Q
    c.waterMargin = 2.0f;
    c.log = true;
    c.diveAnimTime = 0.15f;
    c.glideAnimSpeed = 0.0f;
    c.safeLandingSpeed = 15.0f;
    c.landingDamageAtMax = 100.0f;
    c.gunFireRate = 12.0f;
    c.gunRange = 300.0f;
    c.missileCooldown = 1.0f;
    c.missileSpeed = 90.0f;
    c.missileLife = 3.0f;
    c.crosshair = true;
    c.crosshairY = 0.42f;
    c.crosshairSize = 4.0f;
    c.handRaiseDeg = 80.0f;
    c.missileHandDropDeg = 60.0f;
    c.thrusters = c.thrusterSmoke = true;
    c.beamCharge = 1.0f;
    c.beamDuration = 3.0f;
    c.beamCooldown = 5.0f;
    c.beamDamage = 1000.0f;
    return c;
}

static std::string Trim(const std::string& s) {
    size_t b = s.find_first_not_of(" \t\r\n");
    if (b == std::string::npos) return "";
    size_t e = s.find_last_not_of(" \t\r\n");
    return s.substr(b, e - b + 1);
}

static std::string Lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char ch) { return std::tolower(ch); });
    return s;
}

// Número completo o nada (strtod acepta también 0x.. para enteros vía strtol).
static bool ParseFloat(const std::string& v, float& out) {
    if (v.empty()) return false;
    char* end = nullptr;
    double d = std::strtod(v.c_str(), &end);
    if (*end != '\0') return false;
    out = static_cast<float>(d);
    return true;
}

static bool ParseInt(const std::string& v, int& out) {
    if (v.empty()) return false;
    char* end = nullptr;
    long l = std::strtol(v.c_str(), &end, 0);   // base 0: admite 0x..
    if (*end != '\0') return false;
    out = static_cast<int>(l);
    return true;
}

static void SetFloat(const std::string& v, float& field, float minValue, bool strict) {
    float f;
    if (ParseFloat(v, f) && (strict ? f > minValue : f >= minValue)) field = f;
}

FlightConfig ParseConfig(const std::string& iniText) {
    FlightConfig c = DefaultConfig();
    std::istringstream in(iniText);
    std::string line;
    std::string section;
    while (std::getline(in, line)) {
        line = Trim(line);
        if (line.empty() || line[0] == ';' || line[0] == '#') continue;
        if (line.front() == '[') {
            section = Lower(line);
            continue;
        }
        if (section != "[flight]" && section != "[armor]") continue;
        size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string key = Lower(Trim(line.substr(0, eq)));
        std::string val = Trim(line.substr(eq + 1));
        int i;
        if (section == "[armor]") {
            float f;
            if (key == "gunfirerate") SetFloat(val, c.gunFireRate, 0, true);
            else if (key == "gunrange") SetFloat(val, c.gunRange, 0, true);
            else if (key == "missilecooldown") SetFloat(val, c.missileCooldown, 0, true);
            else if (key == "missilespeed") SetFloat(val, c.missileSpeed, 0, true);
            else if (key == "missilelife") SetFloat(val, c.missileLife, 0, true);
            else if (key == "crosshair") { if (ParseInt(val, i)) c.crosshair = i != 0; }
            else if (key == "crosshairy") { if (ParseFloat(val, f) && f >= 0 && f <= 1) c.crosshairY = f; }
            else if (key == "handraise") { if (ParseFloat(val, f) && f >= 0 && f <= 90) c.handRaiseDeg = f; }
            else if (key == "missilehanddrop") {
                if (ParseFloat(val, f) && f >= 0 && f <= 90) c.missileHandDropDeg = f;
            }
            else if (key == "thrusters") { if (ParseInt(val, i)) c.thrusters = i != 0; }
            else if (key == "thrustersmoke") { if (ParseInt(val, i)) c.thrusterSmoke = i != 0; }
            else if (key == "beamcharge") SetFloat(val, c.beamCharge, 0, false);
            else if (key == "beamduration") SetFloat(val, c.beamDuration, 0, true);
            else if (key == "beamcooldown") SetFloat(val, c.beamCooldown, 0, false);
            else if (key == "beamdamage") SetFloat(val, c.beamDamage, 0, true);
            else if (key == "crosshairsize") SetFloat(val, c.crosshairSize, 0, true);
            continue;
        }
        if (key == "enabled") { if (ParseInt(val, i)) c.enabled = i != 0; }
        else if (key == "log") { if (ParseInt(val, i)) c.log = i != 0; }
        else if (key == "powersteps") { if (ParseInt(val, i) && i >= 1) c.powerSteps = i; }
        else if (key == "ascendkey") { if (ParseInt(val, i) && i > 0 && i < 256) c.ascendKey = i; }
        else if (key == "descendkey") { if (ParseInt(val, i) && i > 0 && i < 256) c.descendKey = i; }
        else if (key == "takeoffholdtime") SetFloat(val, c.takeoffHoldTime, 0, false);
        else if (key == "maxspeed") SetFloat(val, c.maxSpeed, 0, true);
        else if (key == "verticalspeed") SetFloat(val, c.verticalSpeed, 0, true);
        else if (key == "acceleration") SetFloat(val, c.acceleration, 0, true);
        else if (key == "maxtiltdeg") SetFloat(val, c.maxTiltDeg, 0, false);
        else if (key == "tiltrate") SetFloat(val, c.tiltRate, 0, true);
        else if (key == "divethreshold") SetFloat(val, c.diveThreshold, 0, true);
        else if (key == "minflighttime") SetFloat(val, c.minFlightTime, 0, false);
        else if (key == "landinggracetime") SetFloat(val, c.landingGraceTime, 0, false);
        else if (key == "watermargin") SetFloat(val, c.waterMargin, 0, false);
        else if (key == "diveanimtime") SetFloat(val, c.diveAnimTime, 0, false);
        else if (key == "safelandingspeed") SetFloat(val, c.safeLandingSpeed, 0, false);
        else if (key == "landingdamageatmax") SetFloat(val, c.landingDamageAtMax, 0, false);
        else if (key == "glideanimspeed") SetFloat(val, c.glideAnimSpeed, 0, false);
    }
    return c;
}
