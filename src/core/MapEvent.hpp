#pragma once
#include <memory>
#include <vector>

struct MapEventConfig {
    bool ufo = false;
    bool water = false;
    bool airstrike = false;
    int ufoStartRound = 6;
    int waterStartRound = 17;
    int airstrikeStartRound = 20;
    int airstrikeInterval = 3;
};

enum class MapEventType { Ufo, Water, Airstrike };
class MainGameState;
class MapEvent {
public:
    virtual ~MapEvent() = default;
    virtual MapEventType Type() const = 0;
    virtual bool ShouldStart(int round) const = 0;
    virtual void Start(MainGameState& game, int round) = 0;
    virtual void Update(MainGameState& game, float dt) = 0;
    virtual void Render() const = 0;
    virtual bool IsActive() const = 0;
};
class MapEventManager {
    MapEventConfig config;
    std::vector<std::unique_ptr<MapEvent>> events;
    int lastRound = 0;
public:
    explicit MapEventManager(MapEventConfig selected = {}) : config(selected) {}
    void Add(std::unique_ptr<MapEvent> event) {
        const auto type = event->Type();
        if ((type == MapEventType::Ufo && config.ufo) ||
            (type == MapEventType::Water && config.water) ||
            (type == MapEventType::Airstrike && config.airstrike)) events.push_back(std::move(event));
    }
    void BeginRound(MainGameState& game, int round) {
        if (round <= lastRound) return;
        lastRound = round;
        for (auto& event : events) if (event->ShouldStart(round)) event->Start(game, round);
    }
    bool IsActive() const {
        for (const auto& event : events) if (event->IsActive()) return true;
        return false;
    }
    void Update(MainGameState& game, float dt) {
        for (auto& event : events) if (event->IsActive()) event->Update(game, dt);
    }
    void Render() const {
        for (const auto& event : events) if (event->IsActive()) event->Render();
    }
};
