#include "DateTime.h"
#include <chrono>
#include <format>

std::string currentDateTime() {
    using namespace std::chrono;
    auto now = floor<seconds>(zoned_time{ current_zone(), system_clock::now() }.get_local_time());
    return std::format("{:%Y-%m-%d %H:%M:%S}", now);
}
