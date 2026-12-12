#include "armor_swap.h"

static void* GeometryOf(const std::vector<BodyPart>& parts, const std::string& bone) {
    for (const BodyPart& p : parts)
        if (p.bone == bone) return p.geometry;
    return nullptr;
}

bool ArmorSwap::Worn(const std::vector<BodyPart>& body, const std::vector<BodyPart>& armor) const {
    if (saved_.empty()) return false;
    for (const BodyPart& p : body)
        for (const BodyPart& a : armor)
            if (p.geometry == a.geometry) return true;
    return false;
}

int ArmorSwap::Put(const std::vector<BodyPart>& body, const std::vector<BodyPart>& armor, GeometryOps& ops) {
    Forget(ops);
    int n = 0;
    for (const BodyPart& p : body) {
        void* g = GeometryOf(armor, p.bone);
        if (!g) continue;
        ops.AddRef(p.geometry);   // antes de Set, que suelta la referencia del cuerpo
        saved_.push_back({p.bone, p.geometry});
        ops.Set(p.atomic, g);
        ++n;
    }
    return n;
}

void ArmorSwap::Take(const std::vector<BodyPart>& body, const std::vector<BodyPart>& armor, GeometryOps& ops) {
    if (Worn(body, armor))
        for (const BodyPart& p : body)
            for (const Saved& s : saved_)
                if (s.bone == p.bone) ops.Set(p.atomic, s.geometry);
    Forget(ops);
}

void ArmorSwap::Forget(GeometryOps& ops) {
    for (const Saved& s : saved_) ops.Release(s.geometry);
    saved_.clear();
}
