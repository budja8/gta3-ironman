#include "suit.h"
#include <cctype>
#include <cstring>

namespace {
struct Code { const char* text; Skin skin; const char* file; };
constexpr Code kCodes[] = {
    {"IRONMAN", Skin::Ironman, "ironman"},
    {"MARK42", Skin::Mark42, "mark42"},
    {"PATRIOT", Skin::Patriot, "patriot"},
};
}  // namespace

Skin MatchCode(const char* buf, int len) {
    for (const Code& c : kCodes) {
        const int n = static_cast<int>(std::strlen(c.text));
        if (len < n) continue;
        int i = 0;
        while (i < n && std::toupper(static_cast<unsigned char>(buf[i])) == c.text[n - 1 - i]) ++i;
        if (i == n) return c.skin;
    }
    return Skin::None;
}

Skin ToggleSkin(Skin current, Skin typed) {
    if (typed == Skin::None) return current;
    return typed == current ? Skin::None : typed;
}

const char* SkinFile(Skin s) {
    for (const Code& c : kCodes)
        if (c.skin == s) return c.file;
    return "";
}
