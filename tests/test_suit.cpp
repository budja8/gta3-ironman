#include <cstring>
#include "suit.h"
#include "test_main.h"

static Skin M(const char* s) { return MatchCode(s, static_cast<int>(std::strlen(s))); }

TEST(CodeMatchesNewestFirst) {
    CHECK(M("NAMNORI") == Skin::Ironman);
    CHECK(M("namnoriXYZ") == Skin::Ironman);
    CHECK(M("24KRAM") == Skin::Mark42);
    CHECK(M("TOIRTAP") == Skin::Patriot);
}

TEST(CodeRejectsPartialOrStale) {
    CHECK(M("NAMNOR") == Skin::None);
    CHECK(M("XNAMNORI") == Skin::None);
    CHECK(M("") == Skin::None);
    CHECK(MatchCode("NAMNORI", 6) == Skin::None);   // no lee más allá de len
}

TEST(ToggleRules) {
    CHECK(ToggleSkin(Skin::None, Skin::Ironman) == Skin::Ironman);
    CHECK(ToggleSkin(Skin::Ironman, Skin::Ironman) == Skin::None);
    CHECK(ToggleSkin(Skin::Ironman, Skin::Mark42) == Skin::Mark42);
    CHECK(ToggleSkin(Skin::Ironman, Skin::None) == Skin::Ironman);
}

TEST(SkinFiles) {
    CHECK(std::strcmp(SkinFile(Skin::Ironman), "ironman") == 0);
    CHECK(std::strcmp(SkinFile(Skin::Mark42), "mark42") == 0);
    CHECK(std::strcmp(SkinFile(Skin::Patriot), "patriot") == 0);
    CHECK(std::strcmp(SkinFile(Skin::None), "") == 0);
}
