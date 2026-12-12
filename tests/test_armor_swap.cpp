#include <map>
#include "armor_swap.h"
#include "test_main.h"

namespace {
int g_mem[64];
void* Obj(int i) { return &g_mem[i]; }

struct FakeOps : GeometryOps {
    std::map<void*, void*> shown;   // atomic → malla
    std::map<void*, int> refs;      // referencias nuestras
    void Set(void* a, void* g) override { shown[a] = g; }
    void AddRef(void* g) override { ++refs[g]; }
    void Release(void* g) override { --refs[g]; }
    int Held() const { int n = 0; for (auto& r : refs) n += r.second; return n; }
};

// Cuerpo con dos partes; los atomics 0 y 1 se reutilizan siempre.
std::vector<BodyPart> Body(const FakeOps& o) {
    return {{Obj(0), "shead", o.shown.at(Obj(0))}, {Obj(1), "srhand", o.shown.at(Obj(1))}};
}
const std::vector<BodyPart> kArmor{{Obj(10), "srhand", Obj(21)}, {Obj(11), "shead", Obj(20)}};
}  // namespace

TEST(ArmorPutAndTake) {
    FakeOps o;
    o.shown = {{Obj(0), Obj(30)}, {Obj(1), Obj(31)}};
    ArmorSwap s;
    CHECK(!s.Worn(Body(o), kArmor));
    CHECK(s.Put(Body(o), kArmor, o) == 2);
    CHECK(o.shown[Obj(0)] == Obj(20) && o.shown[Obj(1)] == Obj(21));
    CHECK(s.Worn(Body(o), kArmor));
    CHECK(o.Held() == 2);
    s.Take(Body(o), kArmor, o);
    CHECK(o.shown[Obj(0)] == Obj(30) && o.shown[Obj(1)] == Obj(31));
    CHECK(o.Held() == 0);
}

TEST(NewBodyAtSameAddress) {   // cambio de ropa: mismas direcciones, orden y mallas distintas
    FakeOps o;
    o.shown = {{Obj(0), Obj(30)}, {Obj(1), Obj(31)}};
    ArmorSwap s;
    s.Put(Body(o), kArmor, o);
    std::vector<BodyPart> fresh{{Obj(0), "srhand", Obj(41)}, {Obj(1), "shead", Obj(40)}};
    CHECK(!s.Worn(fresh, kArmor));              // se nota aunque el puntero no cambie
    s.Put(fresh, kArmor, o);
    CHECK(o.shown[Obj(0)] == Obj(21) && o.shown[Obj(1)] == Obj(20));
    CHECK(o.Held() == 2);                       // soltó las de la ropa vieja
    fresh[0].geometry = Obj(21);
    fresh[1].geometry = Obj(20);
    s.Take(fresh, kArmor, o);
    CHECK(o.shown[Obj(0)] == Obj(41) && o.shown[Obj(1)] == Obj(40));
    CHECK(o.Held() == 0);
}

TEST(TakeLeavesForeignBodyAlone) {   // el juego ya puso otro cuerpo: no imponerle la ropa vieja
    FakeOps o;
    o.shown = {{Obj(0), Obj(30)}, {Obj(1), Obj(31)}};
    ArmorSwap s;
    s.Put(Body(o), kArmor, o);
    o.shown = {{Obj(0), Obj(50)}, {Obj(1), Obj(51)}};
    s.Take(Body(o), kArmor, o);
    CHECK(o.shown[Obj(0)] == Obj(50) && o.shown[Obj(1)] == Obj(51));
    CHECK(o.Held() == 0);
}
