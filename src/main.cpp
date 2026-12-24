#include <Geode/Geode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <algorithm>
#include <deque>

using namespace geode::prelude;

struct Input {
    long long due;
    bool down;
    int button;
    bool p1;
    bool wave;
};

static std::deque<Input> s_queue;
static long long s_halfTicks = 0;
static long long s_tick = 0;

static void clearQueue() {
    s_queue.clear();
    s_halfTicks = 0;
    s_tick = 0;
}

class $modify(DelayLayer, GJBaseGameLayer) {
    void handleButton(bool down, int button, bool isPlayer1) {
        auto mod = Mod::get();
        if (!mod->getSettingValue<bool>("enabled") || static_cast<GJBaseGameLayer*>(PlayLayer::get()) != this) {
            return GJBaseGameLayer::handleButton(down, button, isPlayer1);
        }
        auto player = isPlayer1 ? m_player1 : m_player2;
        bool wave = player && player->m_isDart;
        auto delay = mod->getSettingValue<int64_t>(wave ? "wave-delay" : "delay");
        if (delay <= 0 && s_queue.empty()) {
            return GJBaseGameLayer::handleButton(down, button, isPlayer1);
        }
        auto due = s_tick + std::max(static_cast<long long>(delay), 0LL);
        if (!s_queue.empty()) {
            // Keep the FIFO queue ordered when the active mode changes its delay.
            due = std::max(due, s_queue.back().due);
        }
        auto previous = std::find_if(s_queue.rbegin(), s_queue.rend(), [button, isPlayer1](Input const& input) {
            return input.button == button && input.p1 == isPlayer1;
        });
        if (previous != s_queue.rend() && (wave || previous->wave)) {
            // Wave needs each button-state transition to survive at least one game step.
            due = std::max(due, previous->due + 1);
        }
        s_queue.push_back({ due, down, button, isPlayer1, wave });
    }

    void processCommands(float dt, bool isHalfTick, bool isLastTick) {
        if (static_cast<GJBaseGameLayer*>(PlayLayer::get()) == this) {
            // Both halves of a split tick share the same command tick.
            s_tick = s_halfTicks / 2;
            while (!s_queue.empty() && s_queue.front().due <= s_tick) {
                auto in = s_queue.front();
                s_queue.pop_front();
                // calls the original, so it is not queued again
                GJBaseGameLayer::handleButton(in.down, in.button, in.p1);
            }
            s_halfTicks += isHalfTick ? 1 : 2;
        }
        GJBaseGameLayer::processCommands(dt, isHalfTick, isLastTick);
    }
};

class $modify(PlayLayer) {
    bool init(GJGameLevel* level, bool dontCreateObjects) {
        clearQueue();
        return PlayLayer::init(level, dontCreateObjects);
    }
    void resetLevel() {
        clearQueue();
        PlayLayer::resetLevel();
    }
    void onQuit() {
        clearQueue();
        PlayLayer::onQuit();
    }
};
