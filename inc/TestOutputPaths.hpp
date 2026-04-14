#pragma once

#include <filesystem>
#include <string>
#include <system_error>

#ifdef _WIN32
#include <windows.h>
#else
#include <limits.h>
#include <unistd.h>
#endif

namespace test_support {

inline std::filesystem::path GetExecutablePath() {
#ifdef _WIN32
    char buffer[MAX_PATH]{};
    const DWORD length = GetModuleFileNameA(nullptr, buffer, MAX_PATH);
    return length > 0 ? std::filesystem::path(std::string(buffer, length)) : std::filesystem::current_path();
#else
    char buffer[PATH_MAX]{};
    const ssize_t length = readlink("/proc/self/exe", buffer, sizeof(buffer) - 1);
    if (length <= 0) {
        return std::filesystem::current_path();
    }
    buffer[length] = '\0';
    return std::filesystem::path(buffer);
#endif
}

inline std::filesystem::path FindProjectRoot() {
    std::filesystem::path current = GetExecutablePath().parent_path();

    while (!current.empty()) {
        const auto dashboardDir = current / "dashbaord";
        const auto incDir = current / "inc";
        if (std::filesystem::exists(dashboardDir) && std::filesystem::exists(incDir)) {
            return current;
        }

        if (current == current.root_path()) {
            break;
        }
        current = current.parent_path();
    }

    return std::filesystem::current_path();
}

inline std::filesystem::path GetDashboardDirectory() {
    const auto dashboardDir = FindProjectRoot() / "dashbaord";
    std::error_code ec;
    std::filesystem::create_directories(dashboardDir, ec);
    return dashboardDir;
}

inline std::string GetDashboardFilePath(const std::string& filename) {
    return (GetDashboardDirectory() / filename).string();
}

}  // namespace test_support