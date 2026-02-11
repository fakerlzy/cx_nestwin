#ifndef META_PROGRAM_UTIL_H
#define META_PROGRAM_UTIL_H

#include <vector>
#include <chrono>
#include <iostream>
#include <type_traits>
//#include <algorithm>
//#include <numeric>
//#include <optional>
//#include <string_view>
//#include <iterator>
//#include <execution>

//#include "include/is_detected_impl.hpp"

#include <QDebug>

#define USE_TIMER 1

#if USE_TIMER
#define MEASURE_FUNCTION() MyScopedTimer timer{__func__}
#else
#define MEASURE_FUNCTION()
#endif

#if 0
class MyScopedTimer {
public:
    using ClockType = std::chrono::steady_clock;

    MyScopedTimer(const char* func)
        : function_{ func }, start_{ ClockType::now() } {
    }

    MyScopedTimer(const MyScopedTimer&) = delete;
    MyScopedTimer(MyScopedTimer&&) = delete;
    auto operator=(const MyScopedTimer&)->MyScopedTimer & = delete;
    auto operator=(MyScopedTimer&&)->MyScopedTimer & = delete;

    ~MyScopedTimer() {
        using namespace std::chrono;
        auto stop = ClockType::now();
        auto duration = (stop - start_);
        auto ms = duration_cast<milliseconds>(duration).count();

        std::cout << ms << " ms " << function_ << '\n';
        qDebug() << "fly cut time: " << ms << "ms in: " << function_ << "--";
    }

private:
    const char* function_ = {};
    const ClockType::time_point start_ = {};
};

#if 0
namespace {
    template <typename SrcIt, typename DstIt, typename Pred>
    auto par_copy_if_split(SrcIt first, SrcIt last, DstIt dst, Pred pred, size_t chunk_sz) -> DstIt {
        auto n = static_cast<size_t>(std::distance(first, last));
        using CopiedRange = std::pair<DstIt, DstIt>;
        using FutureType = std::future< CopiedRange >;
        auto futures = std::vector<FutureType>{};
        futures.reserve(n / chunk_sz);

        for (size_t start_idx = 0; start_idx < n; start_idx += chunk_sz) {
            const auto stop_idx = std::min(start_idx + chunk_sz, n);
            auto future = std::async([=, &pred] {
                auto dst_first = dst + start_idx;
                auto dst_last = std::copy_if(first + start_idx, first + stop_idx,
                    dst_first, pred);
                return std::make_pair(dst_first, dst_last);
                });
            futures.emplace_back(std::move(future));
        }

        auto new_end = futures.front().get().second;
        for (auto it = std::next(futures.begin()); it != futures.end(); ++it) {
            auto chunk_range = it->get();
            new_end = std::move(chunk_range.first, chunk_range.second, new_end);
        }
        return new_end;
    }
} // namespace
#endif

template <typename T>
auto constexpr_if_generic_mod(const T& v, const T& n) -> T {
    if constexpr (std::is_floating_point_v<T>) {
        return std::fmod(v, n);
    }
    else {
        return v % n; // If T is a floating point, this line is completely removed
    }
}

template <typename Range>
auto toVector(const Range& r) {
    using IteratorType = decltype(r.begin());
    using ReferenceType = decltype(*IteratorType());
    using ValueType = std::decay_t<ReferenceType>;
    return std::vector<ValueType>{r.begin(), r.end()};
}
#endif

#endif // META_PROGRAM_UTIL_H
