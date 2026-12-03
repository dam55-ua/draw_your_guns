#pragma once
#include <vector>
#include <algorithm>

class RoundTracker {
    int round = 1;
    std::vector<bool> played;
public:
    void Reset(int count) { round = 1; played.assign(count, false); }
    int GetRound() const { return round; }
    // Returns the next living player, or -1 if none remain.
    int Advance(int current, const std::vector<bool>& alive) {
        played[current] = true;
        const int count = static_cast<int>(alive.size());
        for (int pass = 0; pass < 2; ++pass) {
            for (int step = 1; step <= count; ++step) {
                int next = (current + step) % count;
                if (alive[next] && !played[next]) return next;
            }
            if (pass == 0 && std::any_of(alive.begin(), alive.end(), [](bool a){return a;})) {
                ++round;
                std::fill(played.begin(), played.end(), false);
            } else break;
        }
        return -1;
    }
};
