#include "CoreDump.hpp"
#include "Platform.hpp"
#include <csignal>
#include <cstring>
#include <iostream>
#include <thread>
#include <chrono>
#include <cstdlib>

void SignalHandler(int signum) {
    FaultType fault = FaultType::Unknown;
    switch (signum) {
        case SIGSEGV: fault = FaultType::SegmentationFault; break;
        case SIGABRT: fault = FaultType::AbortSignal; break;
        case SIGFPE:  fault = FaultType::HardwareException; break;
        default:      fault = FaultType::Unknown; break;
    }

    CoreDumpManager::Instance().Store(nullptr, __FILE__, __LINE__, static_cast<uint32_t>(signum), fault);
    CoreDumpManager::Instance().ExportTo(ExportFormat::CSV, "crash_report.csv");
    CoreDumpManager::Instance().ExportTo(ExportFormat::JSON, "crash_report.json");

    std::_Exit(128 + signum);
}

void TriggerTestCrash(int crashType, bool safeMode) {
    if (safeMode) {
        CoreDumpManager::Instance().Store(nullptr, __FILE__, __LINE__, static_cast<uint32_t>(crashType), FaultType::SoftwareAssertion);
        CoreDumpManager::Instance().ExportTo(ExportFormat::CSV, "crash_report.csv");
        CoreDumpManager::Instance().ExportTo(ExportFormat::JSON, "crash_report.json");
        CoreDumpManager::Instance().Reset();
        return;
    }

    switch (crashType) {
        case 1: {
            volatile int* p = nullptr;
            *p = 42;
            break;
        }
        case 2: {
            volatile int zero = 0;
            volatile int value = 1 / zero;
            (void)value;
            break;
        }
        default:
            std::abort();
    }
}

void HandlePreviousCrash() {
    const CoreDumpData* dump = CoreDumpManager::Instance().Get();
    if (!dump) return;

    std::cout << "Recovered previous crash: " << dump->date_time
              << " (type=" << static_cast<unsigned>(dump->type) << ")\n";
    CoreDumpManager::Instance().Reset();
}

int main(int argc, char* argv[]) {
    // Install signal handlers
    PlatformInstallSignal(SIGSEGV, SignalHandler);
    PlatformInstallSignal(SIGABRT, SignalHandler);
    PlatformInstallSignal(SIGFPE,  SignalHandler);

    // Check if there is a crash report from a previous run
    HandlePreviousCrash();

    const bool autoTestMode = (argc == 1);
    const bool testMode = autoTestMode || (argc > 1 && std::strcmp(argv[1], "--test") == 0);
    if (testMode) {
        bool safeMode = autoTestMode || (argc <= 2) || (argc > 2 && std::strcmp(argv[2], "safe") == 0);
        bool allTests = (argc > 2 && std::strcmp(argv[2], "all") == 0);
        
        if (safeMode || allTests) {
            // Safe/All mode: run all tests, collecting data
            std::cout << "\n" << std::string(60, '=') << "\n";
            std::cout << "  RUNNING ALL CRASH TESTS (" << (safeMode ? "SAFE MODE" : "CRASH MODE") << ")"
                      << (autoTestMode ? " [AUTO]" : "") << "\n";
            std::cout << std::string(60, '=') << "\n\n";
            
            int numTests = 7;
#ifndef _WIN32
            numTests = 6;  // Skip Windows-specific test on Linux
#endif
            
            for (int crashType = 0; crashType < numTests; ++crashType) {
                std::cout << "\n[" << crashType << "/" << (numTests-1) << "] Executing crash test type " << crashType << "...\n";
                TriggerTestCrash(crashType, safeMode);
                if (!safeMode) break;  // Will crash on first test in crash mode
                PlatformSleepMs(200);
            }
            
            if (safeMode) {
                std::cout << "\n" << std::string(60, '=') << "\n";
                std::cout << "  All crash tests completed and appended to files\n";
                std::cout << std::string(60, '=') << "\n\n";
            }

            return 0;
        } else {
            int crashType = 0;
            if (argc > 2) {
                crashType = std::atoi(argv[2]);
            }
            std::cout << "TEST MODE: intentional crash (type " << crashType << ") in 2 s...\n";
            PlatformSleepMs(2000);
            TriggerTestCrash(crashType, false);   // normal crash mode
        }
    }

    std::cout << "Application running normally. Press Ctrl+C to quit.\n";
    while (true) {
        PlatformSleepMs(1000);
    }

    return 0;
}
