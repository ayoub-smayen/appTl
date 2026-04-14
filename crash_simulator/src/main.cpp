#include "Simulator.hpp"
#include <iostream>
#include <string>
#include <cstring>
#include <cstdlib>

#ifdef _WIN32
#include <windows.h>
#include <shellapi.h>
void printUsage(const char* program_name);
// Parse command line arguments on Windows
void ParseCommandLine(int argc, char* argv[], 
                      unsigned int& seed,
                      bool& random_mode,
                      int& intensity,
                      bool& category_set,
                      bool& no_minidump,
                      CrashSimulator::CrashCategory& category) {
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--seed") == 0 || strcmp(argv[i], "-s") == 0) {
            if (i + 1 < argc) {
                seed = static_cast<unsigned int>(std::stoul(argv[++i]));
            }
        }
        else if (strcmp(argv[i], "--category") == 0 || strcmp(argv[i], "-c") == 0) {
            if (i + 1 < argc) {
                category = static_cast<CrashSimulator::CrashCategory>(std::stoi(argv[++i]));
                category_set = true;
            }
        }
        else if (strcmp(argv[i], "--intensity") == 0 || strcmp(argv[i], "-i") == 0) {
            if (i + 1 < argc) {
                intensity = std::stoi(argv[++i]);
                if (intensity < 1) intensity = 1;
                if (intensity > 10) intensity = 10;
            }
        }
        else if (strcmp(argv[i], "--random") == 0 || strcmp(argv[i], "-r") == 0) {
            random_mode = true;
        }
        else if (strcmp(argv[i], "--deterministic") == 0 || strcmp(argv[i], "-d") == 0) {
            random_mode = false;
        }
        else if (strcmp(argv[i], "--no-minidump") == 0 || strcmp(argv[i], "-m") == 0) {
            no_minidump = true;
        }
        else if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            printUsage(argv[0]);
            exit(0);
        }
    }
}

#else
#include <getopt.h>
#endif

void printUsage(const char* program_name) {
    std::cout << "Windows Crash Simulator - Embedded Systems Fault Generator\n\n";
    std::cout << "Usage: " << program_name << " [OPTIONS]\n\n";
    std::cout << "Options:\n";
    std::cout << "  -s, --seed SEED        Random seed (default: random)\n";
    std::cout << "  -c, --category CAT     Crash category (0-11)\n";
    std::cout << "  -i, --intensity INT    Crash intensity (1-10, default: 5)\n";
    std::cout << "  -r, --random           Random mode (default)\n";
    std::cout << "  -d, --deterministic    Deterministic mode\n";
    std::cout << "  --no-minidump          Disable mini dump generation\n";
    std::cout << "  -h, --help             Show this help\n\n";
    std::cout << "Crash categories:\n";
    std::cout << "   0 - Segmentation Fault\n";
    std::cout << "   1 - Division by Zero\n";
    std::cout << "   2 - Illegal Instruction\n";
    std::cout << "   3 - Stack Overflow\n";
    std::cout << "   4 - Heap Corruption\n";
    std::cout << "   5 - Deadlock / Infinite Loop\n";
    std::cout << "   6 - Assertion Failure\n";
    std::cout << "   7 - Random Math Fault\n";
    std::cout << "   8 - System Call Failure\n";
    std::cout << "   9 - Access Violation\n";
    std::cout << "  10 - Invalid Handle Usage\n";
    std::cout << "  11 - Stack Buffer Overflow\n\n";
    std::cout << "Examples:\n";
    std::cout << "  " << program_name << " --random\n";
    std::cout << "  " << program_name << " --category 0 --intensity 8\n";
    std::cout << "  " << program_name << " --seed 12345 --deterministic\n";
}

int main(int argc, char* argv[]) {
    using namespace CrashSimulator;
    
    unsigned int seed = std::random_device{}();
    bool random_mode = true;
    int intensity = 5;
    bool category_set = false;
    bool no_minidump = false;
    CrashCategory category = CrashCategory::ACCESS_VIOLATION;
    
#ifdef _WIN32
    ParseCommandLine(argc, argv, seed, random_mode, intensity, category_set, no_minidump, category);
#else
    static struct option long_options[] = {
        {"seed", required_argument, 0, 's'},
        {"category", required_argument, 0, 'c'},
        {"intensity", required_argument, 0, 'i'},
        {"random", no_argument, 0, 'r'},
        {"deterministic", no_argument, 0, 'd'},
        {"no-minidump", no_argument, 0, 'm'},
        {"help", no_argument, 0, 'h'},
        {0, 0, 0, 0}
    };
    
    int opt;
    int option_index = 0;
    
    while ((opt = getopt_long(argc, argv, "s:c:i:rdmh", long_options, &option_index)) != -1) {
        switch (opt) {
            case 's':
                seed = static_cast<unsigned int>(std::stoul(optarg));
                break;
            case 'c':
                category = static_cast<CrashCategory>(std::stoi(optarg));
                category_set = true;
                break;
            case 'i':
                intensity = std::stoi(optarg);
                if (intensity < 1) intensity = 1;
                if (intensity > 10) intensity = 10;
                break;
            case 'r':
                random_mode = true;
                break;
            case 'd':
                random_mode = false;
                break;
            case 'm':
                no_minidump = true;
                break;
            case 'h':
                printUsage(argv[0]);
                return 0;
            default:
                printUsage(argv[0]);
                return 1;
        }
    }
#endif
    
    std::cout << "\n";
    std::cout << "╔══════════════════════════════════════════╗\n";
    std::cout << "║     Windows Crash Simulator v1.0         ║\n";
    std::cout << "║     Embedded Systems Fault Generator     ║\n";
    std::cout << "╚══════════════════════════════════════════╝\n\n";
    std::cout << "Configuration:\n";
    std::cout << "  Random Seed: " << seed << "\n";
    std::cout << "  Random Mode: " << (random_mode ? "ON" : "OFF") << "\n";
    std::cout << "  Intensity: " << intensity << "/10\n";
    std::cout << "  Mini Dump: " << (no_minidump ? "DISABLED" : "ENABLED") << "\n";
    if (category_set) {
        std::cout << "  Category: " << categoryToString(category) << "\n";
    }
    std::cout << "\n";
    
    Simulator simulator(seed);
    simulator.setIntensity(intensity);
    simulator.setRandomMode(random_mode);
    simulator.setGenerateMinidump(!no_minidump);
    simulator.enableLogging(true);
    
    if (category_set) {
        simulator.setCrashCategory(category);
    }
    
    std::cout << "Press Ctrl+C to stop...\n\n";
    simulator.run();
    
    return 0;
}