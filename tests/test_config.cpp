#include "test_main.h"
#include "config.h"

TEST(DefaultsMatchSpec) {
    FlightConfig c = DefaultConfig();
    CHECK(c.enabled == true);
    CHECK_NEAR(c.takeoffHoldTime, 0.4, 1e-6);
    CHECK(c.powerSteps == 10);
    CHECK_NEAR(c.maxSpeed, 80.0, 1e-6);
    CHECK_NEAR(c.verticalSpeed, 20.0, 1e-6);
    CHECK_NEAR(c.acceleration, 4.0, 1e-6);
    CHECK_NEAR(c.maxTiltDeg, 80.0, 1e-6);
    CHECK_NEAR(c.tiltRate, 4.0, 1e-6);
    CHECK_NEAR(c.diveThreshold, 0.6, 1e-6);
    CHECK_NEAR(c.minFlightTime, 0.5, 1e-6);
    CHECK_NEAR(c.landingGraceTime, 1.0, 1e-6);
    CHECK(c.ascendKey == 0x45);    // E
    CHECK(c.descendKey == 0x51);   // Q
    CHECK_NEAR(c.waterMargin, 2.0, 1e-6);
    CHECK(c.log == true);
}

TEST(OverridesKnownKeys) {
    FlightConfig c = ParseConfig("[Flight]\nMaxSpeed=70\nPowerSteps=5\n");
    CHECK_NEAR(c.maxSpeed, 70.0, 1e-6);
    CHECK(c.powerSteps == 5);
    CHECK_NEAR(c.verticalSpeed, 20.0, 1e-6);
    CHECK(c.enabled == true);
}

TEST(IgnoresCommentsWhitespaceAndCase) {
    FlightConfig c = ParseConfig("; c\n[flight]\n  maxspeed = 30 \r\n");
    CHECK_NEAR(c.maxSpeed, 30.0, 1e-6);
}

TEST(HexKey) {
    FlightConfig c = ParseConfig("[Flight]\nDescendKey=0x11\nAscendKey=0x20\n");
    CHECK(c.ascendKey == 0x20);
    CHECK(c.descendKey == 0x11);
}

TEST(BadValuesKeepDefault) {
    FlightConfig c = ParseConfig("[Flight]\nMaxSpeed=abc\nPowerSteps=0\n");
    CHECK_NEAR(c.maxSpeed, 80.0, 1e-6);
    CHECK(c.powerSteps == 10);
    FlightConfig d = ParseConfig("[Flight]\nPowerSteps=-3\nMaxSpeed=-5\n");
    CHECK(d.powerSteps == 10);
    CHECK_NEAR(d.maxSpeed, 80.0, 1e-6);
}

TEST(OtherSectionsIgnored) {
    FlightConfig c = ParseConfig("[Other]\nMaxSpeed=99\n[Flight]\nPowerSteps=4\n");
    CHECK_NEAR(c.maxSpeed, 80.0, 1e-6);
    CHECK(c.powerSteps == 4);
}

TEST(BoolsParse) {
    FlightConfig c = ParseConfig("[Flight]\nEnabled=0\nLog=0\n");
    CHECK(c.enabled == false);
    CHECK(c.log == false);
}

TEST(PoseKeys) {
    FlightConfig d = DefaultConfig();
    CHECK_NEAR(d.diveAnimTime, 0.15, 1e-6);
    CHECK_NEAR(d.glideAnimSpeed, 0.0, 1e-6);
    FlightConfig c = ParseConfig("[Flight]\nDiveAnimTime=0.4\nGlideAnimSpeed=0\n");
    CHECK_NEAR(c.diveAnimTime, 0.4, 1e-6);
    CHECK_NEAR(c.glideAnimSpeed, 0.0, 1e-6);
    FlightConfig b = ParseConfig("[Flight]\nDiveAnimTime=-1\nGlideAnimSpeed=-2\n");
    CHECK_NEAR(b.diveAnimTime, 0.15, 1e-6);
    CHECK_NEAR(b.glideAnimSpeed, 0.0, 1e-6);
}

TEST(LandingDamageKeys) {
    FlightConfig d = DefaultConfig();
    CHECK_NEAR(d.safeLandingSpeed, 15.0, 1e-6);
    CHECK_NEAR(d.landingDamageAtMax, 100.0, 1e-6);
    FlightConfig c = ParseConfig("[Flight]\nSafeLandingSpeed=20\nLandingDamageAtMax=0\n");
    CHECK_NEAR(c.safeLandingSpeed, 20.0, 1e-6);
    CHECK_NEAR(c.landingDamageAtMax, 0.0, 1e-6);
}
