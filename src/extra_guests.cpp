#include "extra_guests.h"

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <thread>

#include "../lib/mario-party-3-recomp/src/game/extra_parts.h"
#include "../lib/mario-party-3-recomp/src/game/models.h"

namespace {
    using extra_guests::Bytes;

    struct Look {
        mp3_extra::Body body;
        std::vector<mp3::Joint> joints;
        Bytes blinks, speaks;
    };
    std::vector<Look> looks;

    // MP2's Mario has his joints as MP3's does; MP1's has his legs first.
    const mp3::Build MP1_MARIO{ .body = 0, .head = 1, .right_arm = { 8, 9 }, .left_arm = { 11, 12 },
        .right_leg = { 2, 3, 4 }, .left_leg = { 5, 6, 7 }, .hook = 10 };

    // A model's names (its STRG chunk: a u16 count, a byte the length of each, the names one after another).
    std::vector<std::string> names_of(const Bytes& model) {
        const auto u32 = [&](size_t at) {
            return (uint32_t)model[at] << 24 | model[at + 1] << 16 | model[at + 2] << 8 | model[at + 3];
        };
        std::vector<std::string> names;
        for (size_t at = 12; at + 8 <= model.size();) {
            const size_t size = u32(at + 4), end = at + 8 + size;
            if (end > model.size()) {
                break;
            }
            if (std::equal(&model[at], &model[at] + 4, "STRG") && size >= 2) {
                const size_t count = (size_t)model[at + 8] << 8 | model[at + 9];
                size_t name = at + 10 + count;
                for (size_t i = 0; i < count && at + 10 + i < end; i++) {
                    const size_t length = model[at + 10 + i];
                    if (name + length > end) {
                        break;
                    }
                    names.emplace_back((const char*)&model[name], length);
                    name += length;
                }
                break;
            }
            at = end + (size & 1);
        }
        return names;
    }
}

namespace extra_guests {
    void take(std::span<const uint8_t> mp3_rom) {
        if (!looks.empty()) {
            return;
        }
        looks.resize(LOOKS);
        for (int i = 0; i < LOOKS; i++) {
            Look& look = looks[i];
            look.body = mp3_extra::body(mp3_rom, i);
            look.joints = mp3::read_joints(look.body.model);
            look.blinks = mp3_extra::face(mp3_rom, i, false);
            look.speaks = mp3_extra::face(mp3_rom, i, true);
            if (look.joints.empty()) {
                fprintf(stderr, "[combined] no body for %s in MP3's ROM (not the US one?)\n", name(i));
                looks.clear();
                return;
            }
        }
    }

    bool taken() { return !looks.empty(); }

    int body_of(int look) {
        return look == mp3_extra::GameGuy ? 2 : look == mp3_extra::Toad || look == mp3_extra::BattleT ? 0 : 1;
    }

    const char* name(int look) { return mp3_extra::name(look); }

    std::vector<Bytes> movements(Game game, const Bytes& mario, const std::vector<Bytes>& motions, int body) {
        const int look = body == 0 ? mp3_extra::Toad : body == 1 ? mp3_extra::BabyBowser : mp3_extra::GameGuy;
        const std::vector<mp3::Joint> from = mp3::read_joints(mario);
        const mp3::Build& build = game == Game::MP1 ? MP1_MARIO : mp3_extra::mario_build();
        std::vector<Bytes> made(motions.size());
        if (looks.empty() || from.empty()) {
            return made;
        }
        std::atomic<size_t> next{ 0 };
        auto work = [&] {
            for (size_t i; (i = next++) < motions.size();) {
                made[i] = mp3::retarget(motions[i], from, build, looks[look].joints, looks[look].body.build);
            }
        };
        std::vector<std::thread> threads;
        for (unsigned i = 1; i < std::clamp(std::thread::hardware_concurrency(), 1u, 8u); i++) {
            threads.emplace_back(work);
        }
        work();
        for (std::thread& t : threads) {
            t.join();
        }
        return made;
    }

    Bytes model(int look, const std::string& head, const std::string& body, const std::string& face) {
        const Look& l = looks[look];
        Bytes made = l.body.model;
        for (const std::string& from : names_of(made)) { // c160n_1_DEF, ...
            if (from.empty() || from[0] != 'c' || !from.ends_with("_DEF")) {
                continue;
            }
            std::string to = from;
            to[0] = (char)('A' + look);
            if (from.ends_with("_0_DEF") && face.size() == from.size()) {
                to = face;
            }
            made = mp3::with_name(made, from, to);
        }
        if (!head.empty()) {
            made = mp3::with_mesh_name(made, l.body.build.head, head);
        }
        if (!body.empty()) {
            made = mp3::with_mesh_name(made, l.body.build.body, body);
        }
        return made;
    }

    const Bytes& face(int look, bool speaks) { return speaks ? looks[look].speaks : looks[look].blinks; }
}
