#pragma once
#include <chrono>

namespace Thoth::Utils {
    //! @brief Adds the given duration(s) to the current time. Saturated at `max()`.
    template<class Clock = std::chrono::steady_clock, class... Ts>
    std::chrono::time_point<Clock> SatAddFromNow(Ts... ts);
}

#include <Thoth/Utils/Time.tpp>