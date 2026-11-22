#pragma once

namespace Thoth::Utils {
    template<class Clock, class ... Ts>
    std::chrono::time_point<Clock> SatAddFromNow(Ts... ts) {
        using TimePoint = std::chrono::time_point<Clock>;
        using Duration  = typename Clock::duration;

        auto acc{ Clock::now() };

        auto addOne{ [&]<class T>(T d) {
            if (d >= std::chrono::duration_cast<T>(Duration::max())) {
                acc = TimePoint::max();
                return;
            }
            if (d <= std::chrono::duration_cast<T>(Duration::min())) {
                acc = TimePoint::min();
                return;
            }

            const auto delta{ std::chrono::duration_cast<Duration>(d) };

            if (delta.count() > 0 && acc > TimePoint::max() - delta)
                acc = TimePoint::max();
            else if (delta.count() < 0 && acc < TimePoint::min() - delta)
                acc = TimePoint::min();
            else
                acc += delta;
        } };

        (addOne(ts), ...);
        return acc;
    }
}