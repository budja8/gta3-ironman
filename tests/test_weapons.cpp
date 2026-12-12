#include <string>
#include "test_main.h"
#include "weapons.h"

namespace {
struct Shots { int gun = 0, missile = 0, firstGunFrame = -1; std::string arms; bool aiming = false; };

Shots Run(WeaponsState& s, WeaponsInput in, int frames) {
    Shots r;
    for (int i = 0; i < frames; ++i) {
        WeaponsOutput o = WeaponsStep(s, in, DefaultConfig());
        if (o.fireGun) {
            if (!r.gun++) r.firstGunFrame = i;
            r.arms += o.gunLeft ? 'L' : 'R';
        }
        r.missile += o.fireMissile;
        r.aiming |= o.aiming;
    }
    return r;
}
}  // namespace

TEST(ArmorDefaults) {
    FlightConfig c = DefaultConfig();
    CHECK_NEAR(c.gunFireRate, 12, 1e-6);
    CHECK_NEAR(c.gunRange, 300, 1e-6);
    CHECK_NEAR(c.missileCooldown, 1, 1e-6);
    CHECK_NEAR(c.missileSpeed, 90, 1e-6);
    CHECK_NEAR(c.missileLife, 3, 1e-6);
    CHECK(c.crosshair);
    CHECK_NEAR(c.crosshairY, 0.42, 1e-6);
    CHECK_NEAR(c.crosshairSize, 4, 1e-6);
}

TEST(ArmorKeysParse) {
    FlightConfig c = ParseConfig("[Flight]\nMaxSpeed=50\n[Armor]\nGunFireRate=20\nGunRange=150\nMissileCooldown=0.5\n"
                                 "MissileSpeed=120\nMissileLife=2\nCrosshair=0\nCrosshairY=0.5\nCrosshairSize=6\n");
    CHECK_NEAR(c.maxSpeed, 50, 1e-6);
    CHECK_NEAR(c.gunFireRate, 20, 1e-6);
    CHECK_NEAR(c.gunRange, 150, 1e-6);
    CHECK_NEAR(c.missileCooldown, 0.5, 1e-6);
    CHECK_NEAR(c.missileSpeed, 120, 1e-6);
    CHECK_NEAR(c.missileLife, 2, 1e-6);
    CHECK(!c.crosshair);
    CHECK_NEAR(c.crosshairY, 0.5, 1e-6);
    CHECK_NEAR(c.crosshairSize, 6, 1e-6);
}

TEST(ArmorBadValuesKeepDefault) {
    FlightConfig c = ParseConfig("[Armor]\nGunFireRate=0\nGunRange=-1\nMissileCooldown=x\nMissileSpeed=0\n"
                                 "MissileLife=0\nCrosshairY=1.5\nCrosshairSize=0\nMaxSpeed=10\n");
    FlightConfig d = DefaultConfig();
    CHECK_NEAR(c.gunFireRate, d.gunFireRate, 1e-6);
    CHECK_NEAR(c.gunRange, d.gunRange, 1e-6);
    CHECK_NEAR(c.missileCooldown, d.missileCooldown, 1e-6);
    CHECK_NEAR(c.missileSpeed, d.missileSpeed, 1e-6);
    CHECK_NEAR(c.missileLife, d.missileLife, 1e-6);
    CHECK_NEAR(c.crosshairY, d.crosshairY, 1e-6);
    CHECK_NEAR(c.crosshairSize, d.crosshairSize, 1e-6);
    CHECK_NEAR(c.maxSpeed, d.maxSpeed, 1e-6);                                         // clave de otra sección
    CHECK_NEAR(ParseConfig("[Flight]\nGunRange=10\n").gunRange, d.gunRange, 1e-6);    // y al revés
}

TEST(GunFiresImmediatelyAndAtRate) {
    for (int fps : {30, 60, 180}) {
        WeaponsState s;
        Shots r = Run(s, {1.0f / fps, true, false, true}, fps);
        CHECK(r.firstGunFrame == 0);
        CHECK(r.gun == 12 || r.gun == 13);
        CHECK(r.aiming);
    }
}

TEST(GunAlternatesArms) {
    WeaponsState s;
    CHECK(Run(s, {1 / 60.0f, true, false, true}, 60).arms.substr(0, 4) == "LRLR");
}

TEST(HitchDoesNotBurst) {
    WeaponsState s;
    Run(s, {1 / 60.0f, true, false, true}, 10);
    CHECK(Run(s, {2.0f, true, false, true}, 1).gun == 1);
    CHECK(Run(s, {0.01f, true, false, true}, 8).gun == 0);   // 0,08 s < 1/12
    CHECK(Run(s, {0.01f, true, false, true}, 1).gun == 1);
}

TEST(MissileCooldown) {
    WeaponsState s;
    CHECK(Run(s, {1 / 180.0f, false, true, true}, 450).missile == 3);
    WeaponsState t;
    CHECK(Run(t, {0.01f, false, true, true}, 1).missile == 1);
    CHECK(Run(t, {0.01f, false, false, true}, 40).missile == 0);
    CHECK(Run(t, {0.01f, false, true, true}, 40).missile == 0);
    CHECK(Run(t, {0.01f, false, true, true}, 30).missile == 1);
}

TEST(NotAllowedNeverFires) {
    WeaponsState s;
    Shots r = Run(s, {1 / 60.0f, true, true, false}, 120);
    CHECK(r.gun == 0 && r.missile == 0 && !r.aiming);
}

TEST(CrosshairCentre) {
    Vec3 f{0, 1, 0}, up{0, 0, 1};
    Vec3 c = CrosshairDir(f, up, 0.5f, 0.5f);
    CHECK_NEAR(c.y, 1, 1e-6);
    CHECK_NEAR(c.z, 0, 1e-6);
    Vec3 d = CrosshairDir(f, up, 0.5f, 0.42f);
    CHECK(d.z > 0);
    CHECK_NEAR(d.z / d.y, 0.08, 1e-5);
    CHECK_NEAR(d.Length(), 1, 1e-5);
    CHECK_NEAR(Normalize({0, 0, 0}).y, 1, 1e-6);
}

TEST(MissileOutrunsPlayer) {
    Vec3 dir{0, 1, 0};
    CHECK_NEAR(MissileVelocity(dir, {0, 80, 0}, 90).y, 170, 1e-4);
    CHECK_NEAR(MissileVelocity(dir, {0, -80, 0}, 90).y, 90, 1e-4);
    CHECK_NEAR(MissileVelocity(dir, {50, 0, 0}, 90).x, 0, 1e-4);
}

TEST(MissileHandDropKey) {
    CHECK_NEAR(DefaultConfig().missileHandDropDeg, 60, 1e-6);
    CHECK_NEAR(ParseConfig("[Armor]\nMissileHandDrop=30\n").missileHandDropDeg, 30, 1e-6);
    CHECK_NEAR(ParseConfig("[Armor]\nMissileHandDrop=91\n").missileHandDropDeg, 60, 1e-6);
}

TEST(HandRaiseKey) {
    CHECK_NEAR(DefaultConfig().handRaiseDeg, 80, 1e-6);
    CHECK_NEAR(ParseConfig("[Armor]\nHandRaise=0\n").handRaiseDeg, 0, 1e-6);
    CHECK_NEAR(ParseConfig("[Armor]\nHandRaise=120\n").handRaiseDeg, 80, 1e-6);
    CHECK_NEAR(ParseConfig("[Armor]\nHandRaise=-5\n").handRaiseDeg, 80, 1e-6);
}

TEST(PointBlankNeverFiresBackwards) {
    const Vec3 chest{0, 0, 0}, hand{0.2f, 0.6f, 0.3f}, aim{0, 1, 0};
    Shot far = GunShot(chest, hand, {0, 50, 1}, aim);
    CHECK_NEAR(far.from.y, 0.6, 1e-6);                 // normal: sale de la mano
    CHECK(far.dir.y > 0.99f);
    for (float y : {0.3f, 0.6f, 0.7f}) {               // más cerca que la mano, o casi
        Shot near = GunShot(chest, hand, {0, y, 0.4f}, aim);
        CHECK_NEAR(near.from.Length(), 0, 1e-6);       // sale del pecho
        CHECK_NEAR(near.dir.y, 1, 1e-6);
    }
}
