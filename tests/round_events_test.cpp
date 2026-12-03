#include <RoundTracker.hpp>
#include <MapEvent.hpp>
#include <cassert>
#include <chrono>
#include <iostream>
// Minimal stand-in: manager tests do not require a graphical game.
class MainGameState {};
struct FakeEvent : MapEvent {
    MapEventType type; int& starts; bool active = false;
    FakeEvent(MapEventType t, int& s): type(t), starts(s) {}
    MapEventType Type() const override { return type; }
    bool ShouldStart(int round) const override { return round == 6; }
    void Start(MainGameState&, int) override { ++starts; active = true; }
    void Update(MainGameState&, float) override { active = false; }
    void Render() const override {}
    bool IsActive() const override { return active; }
};
int main() {
    RoundTracker r; r.Reset(4); std::vector<bool> alive(4,true);
    int current=0;
    for(int i=1;i<=3;++i) { current=r.Advance(current,alive); assert(current==i && r.GetRound()==1); }
    current=r.Advance(current,alive); assert(current==0 && r.GetRound()==2);
    alive[1]=false; assert(r.Advance(0,alive)==2); alive[3]=false;
    assert(r.Advance(2,alive)==0 && r.GetRound()==3);
    r.Reset(4); assert(r.GetRound()==1);
    assert(r.Advance(0,std::vector<bool>(4,false))==-1);
    MainGameState game; int ufo=0, water=0;
    MapEventManager manager({true,false,false});
    manager.Add(std::make_unique<FakeEvent>(MapEventType::Ufo,ufo));
    manager.Add(std::make_unique<FakeEvent>(MapEventType::Water,water));
    manager.BeginRound(game,5); assert(!manager.IsActive());
    manager.BeginRound(game,6); manager.BeginRound(game,6);
    assert(ufo==1 && water==0 && manager.IsActive());
    manager.Update(game,0.1f); assert(!manager.IsActive());
    r.Reset(8); alive.assign(8,true); current=0;
    auto start=std::chrono::steady_clock::now();
    for(int i=0;i<1000000;++i) current=r.Advance(current,alive);
    auto end=std::chrono::steady_clock::now();
    assert(r.GetRound()==125001);
    std::cout << "OK; 1000000 turns: " << std::chrono::duration<double,std::milli>(end-start).count() << " ms\n";
}
