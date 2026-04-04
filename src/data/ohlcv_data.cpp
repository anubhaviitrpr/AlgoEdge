/**
 * @file ohlcv_data.cpp
 * @brief Implementation of the OHLCVData class
 */

#include "AlgoEdge/data/ohlcv_data.h"
#include <stdexcept>

namespace AlgoEdge {

// ---------------------------------------------------------------------------
// Fast fixed-position ISO 8601 parser
//
// Replaces std::get_time + std::mktime which are locale-aware and invoke
// timezone / DST lookups on every call (~10–15 µs each).
// This implementation uses direct character arithmetic and Howard Hinnant's
// civil-date → epoch-days formula — no C runtime, no heap, ~1 ns per call.
//
// Expected format: YYYY-MM-DDThh:mm:ss  (timezone suffix ignored)
//   positions:      0123 5 6 8 9 11 12 14 15 17 18
// ---------------------------------------------------------------------------

namespace {

inline int d2(const char* p) {                    // two-digit decimal
    return (p[0] - '0') * 10 + (p[1] - '0');
}

inline int d4(const char* p) {                    // four-digit decimal
    return (p[0]-'0')*1000 + (p[1]-'0')*100 + (p[2]-'0')*10 + (p[3]-'0');
}

// Days from Unix epoch (1970-01-01) to the given civil date.
// Algorithm: Howard Hinnant, https://howardhinnant.github.io/date_algorithms.html
inline int64_t days_from_civil(int y, int m, int d) {
    y -= (m <= 2);
    const int     era = (y >= 0 ? y : y - 399) / 400;
    const unsigned yoe = static_cast<unsigned>(y - era * 400);
    const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return static_cast<int64_t>(era) * 146097LL + static_cast<int64_t>(doe) - 719468LL;
}

} // anonymous namespace

OHLCVData::OHLCVData(const std::string& datetime,
                     Price open,
                     Price high,
                     Price low,
                     Price close,
                     Volume volume)
    : open_(open), high_(high), low_(low), close_(close), volume_(volume)
{
    // Minimum length for "YYYY-MM-DDThh:mm:ss" is 19 characters
    if (datetime.size() < 19) {
        throw std::runtime_error("Invalid datetime (too short): " + datetime);
    }

    const char* s = datetime.c_str();

    const int year  = d4(s);       // s[0..3]
    const int month = d2(s + 5);   // s[5..6]
    const int day   = d2(s + 8);   // s[8..9]
    const int hour  = d2(s + 11);  // s[11..12]
    const int min   = d2(s + 14);  // s[14..15]
    const int sec   = d2(s + 17);  // s[17..18]

    const int64_t unix_sec =
        days_from_civil(year, month, day) * 86400LL
        + hour * 3600LL
        + min  * 60LL
        + sec;

    datetime_ = Timestamp(std::chrono::seconds(unix_sec));
}

} // namespace AlgoEdge
