#pragma once
#include <algorithm>
#include <cmath>

struct Sm2State { int repetitions = 0; int intervalDays = 0; double ease = 2.5; int lapses = 0; };

// Ratings 0 Again, 1 Hard, 2 Good, 3 Easy map to SM-2 quality 1, 3, 4, 5.
inline Sm2State sm2(Sm2State s, int rating) {
    constexpr int quality[] = {1, 3, 4, 5};
    const int q = quality[std::clamp(rating, 0, 3)];
    if (q < 3) { // restart repetitions; original SM-2 keeps the ease factor
        s.repetitions = 0; s.intervalDays = 0; ++s.lapses;
        return s;
    }
    s.intervalDays = s.repetitions == 0 ? 1 : s.repetitions == 1 ? 6
                   : static_cast<int>(std::ceil(s.intervalDays * s.ease));
    ++s.repetitions;
    s.ease = std::max(1.3, s.ease + 0.1 - (5 - q) * (0.08 + (5 - q) * 0.02));
    return s;
}
