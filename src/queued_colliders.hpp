#pragma once
#include <algorithm>
#include <functional>
#include <iterator>
#include <string_view>

namespace dawnlight {
inline bool is_windows_collision_build(const char* version) {
    if (!version) return false;
    std::string_view v(version);
    if (v.starts_with('v')) v.remove_prefix(1);
    return v == "2.0.4" || v == "2.0.4.0";
}

// On Windows x64 2.0.4 the Set prologue contains a short conditional jump
// which funchook cannot relocate. Move runs after registration, before CalcArea.
// Preserve native lists (including entries beyond a saturated master queue).
// ChkAtTg rechecks disabled bits. Newly enabled targets need an explicit entry.
template<class Server, class Visit>
void visit_queued_colliders(Server& server, Visit visit) {
    const auto count = std::min<std::size_t>(server.mObjCount, std::size(server.mpObj));
    auto process = [&](auto* object) {
        if (!object) return;
        const bool wasTarget = object->ChkTgSet();
        visit(object);
        if (wasTarget || !object->ChkTgSet() || server.mObjTgCount >= std::size(server.mpObjTg))
            return;
        auto* first = server.mpObjTg;
        auto* end = first + server.mObjTgCount;
        if (std::find(first, end, object) == end)
            server.mpObjTg[server.mObjTgCount++] = object;
    };
    for (std::size_t i = 0; i < count; ++i)
        process(server.mpObj[i]);
    if (count < std::size(server.mpObj)) return;

    // Set fills At/Tg/Co independently, even when mpObj is already full.
    // Sort a private copy only on saturation. Never reorder the host lists.
    decltype(server.mpObj) registered;
    std::copy_n(server.mpObj, count, registered);
    std::sort(registered, registered + count, std::less<>{});
    auto visitExtra = [&](auto& list, auto length, auto alreadyVisited) {
        const auto limit = std::min<std::size_t>(length, std::size(list));
        for (std::size_t i = 0; i < limit; ++i) {
            auto* object = list[i];
            if (object && !std::binary_search(registered, registered + count, object, std::less<>{})
                && !alreadyVisited(object) && std::find(list, list + i, object) == list + i)
                process(object);
        }
    };
    auto contains = [](auto& list, auto length, auto* object) {
        auto* end = list + std::min<std::size_t>(length, std::size(list));
        return std::find(list, end, object) != end;
    };
    auto inAttack = [&](auto* object) { return contains(server.mpObjAt, server.mObjAtCount, object); };
    visitExtra(server.mpObjAt, server.mObjAtCount, [](auto*) { return false; });
    visitExtra(server.mpObjTg, server.mObjTgCount, inAttack);
    visitExtra(server.mpObjCo, server.mObjCoCount, [&](auto* object) {
        return inAttack(object) || contains(server.mpObjTg, server.mObjTgCount, object);
    });
}
}
