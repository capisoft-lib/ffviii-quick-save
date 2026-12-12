#include "../src/encounter.h"
#include <cassert>
#include <cstdio>
using namespace quick;

struct TestMemory {
    static inline Byte data[0x1e00000];
    static Byte* address(uintptr_t pos) {
        assert(pos<sizeof(data));
        return data+pos;
    }
};

int main() {
    static Encounter<TestMemory> point;
    auto& ram=TestMemory::data;
    auto& hp=ram[0x1d27b28];
    auto& gauge=ram[0x1d27b24];
    auto& foe=ram[0x1d27b28+208*3];
    auto& hand=ram[0x1dcd771];
    auto& table=ram[0x1dfeeb4];
    auto& drawn=ram[0x1d96a80];
    auto& input=ram[0x1dee688];
    auto& gil=ram[0x1cfe764];
    assert(!point.restore(Scene::none) && !point.restore(Scene::battle));
    hp=93; gauge=79; foe=88; gil=12;
    point.capture(Scene::battle);
    for (int i=0;i<2;++i) {
        hp=gauge=foe=gil=2; drawn=hand=1;
        assert(!point.restore(Scene::cards) && hp==2);
        assert(point.restore(Scene::battle));
        assert(hp==93 && gauge==79 && foe==88 && gil==12);
        assert(drawn==1 && hand==1);
    }
    point.release();
    hp=37;
    assert(!point.restore(Scene::battle) && hp==37);
    hand=12; table=1;
    point.capture(Scene::cards);
    hand=30; table=2;
    point.capture(Scene::cards);
    hand=50; table=3; input=64; hp=10;
    assert(!point.restore(Scene::battle) && table==3);
    assert(point.restore(Scene::cards) && hand==30 && table==2);
    assert(input==64 && hp==10);
    point.release();
    assert(!point.restore(Scene::cards));
    puts("PASS - battle, cards, repeated restore, replacement, isolation and expiry");
}
