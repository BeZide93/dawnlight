#include "../src/queued_colliders.hpp"
#include <cassert>

struct Object {
    bool target = false;
    bool ChkTgSet() const { return target; }
};
struct Server {
    Object* mpObj[4]{};
    Object* mpObjTg[2]{};
    unsigned mObjCount = 0, mObjTgCount = 0;
    Object* mpObjAt[2]{};
    Object* mpObjCo[2]{};
    unsigned mObjAtCount = 0, mObjCoCount = 0;
};

int main() {
    using namespace dawnlight;
    assert(is_windows_collision_build("2.0.4"));
    assert(is_windows_collision_build("v2.0.4.0"));
    assert(!is_windows_collision_build(nullptr));
    assert(!is_windows_collision_build("2.0.40"));
    assert(!is_windows_collision_build("2.0.3.0"));

    Object a, b, c;
    Server server{{&a, nullptr, &b, &c}, {&a}, 4, 1};
    Object* order[]{&a, &b, &c};
    unsigned calls = 0;
    visit_queued_colliders(server, [&](Object* object) {
        assert(object == order[calls++]);
        object->target = true;
    });
    // Re-enabling a queued target must leave the last slot for b.
    assert(calls == 3 && server.mObjTgCount == 2);
    assert(server.mpObjTg[0] == &a && server.mpObjTg[1] == &b);
    server.mObjCount = 5;
    calls = 0;
    visit_queued_colliders(server, [&](Object* object) {
        ++calls;
        object->target = false;
    });
    assert(calls == 3 && !a.target && !b.target && !c.target);
    assert(server.mObjTgCount == 2);

    Object extra, contact;
    server.mpObjAt[0] = server.mpObjCo[0] = &extra;
    server.mpObjCo[1] = &contact;
    server.mObjAtCount = 1;
    server.mObjCoCount = 2;
    server.mObjTgCount = 0;
    calls = 0;
    visit_queued_colliders(server, [&](Object* object) {
        ++calls;
        if (object == &extra) object->target = true;
    });
    assert(calls == 5 && server.mObjTgCount == 1 && server.mpObjTg[0] == &extra);
}
