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
};

static std::deque<Input> s_queue;
static long long s_tick = 0;
static long long s_lastDue = 0;

static void clearQueue() {
    s_queue.clear();
    s_tick = 0;
    s_lastDue = 0;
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
        // never let a release overtake its press
        s_lastDue = std::max(s_lastDue, s_tick + static_cast<long long>(delay));
        s_queue.push_back({ s_lastDue, down, button, isPlayer1 });
    }

    void processCommands(float dt, bool isHalfTick, bool isLastTick) {
        if (static_cast<GJBaseGameLayer*>(PlayLayer::get()) == this && !isHalfTick) {
            ++s_tick;
            while (!s_queue.empty() && s_queue.front().due <= s_tick) {
                auto in = s_queue.front();
                s_queue.pop_front();
                // calls the original, so it is not queued again
                GJBaseGameLayer::handleButton(in.down, in.button, in.p1);
            }
        }
        GJBaseGameLayer::processCommands(dt, isHalfTick, isLastTick);
    }
};

class $modify(PlayLayer) {
    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        clearQueue();
        return PlayLayer::init(level, useReplay, dontCreateObjects);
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
