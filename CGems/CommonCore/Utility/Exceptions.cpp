//
// Created by gltex on 09.11.2026.
//

#include "Exceptions.h"

#include "CrashCatch.hpp"
#include "IO.h"

#include <iostream>

namespace cgems::exc {
    void crash::CCrashReporter::initialize(const std::filesystem::path& crashFolder) {
        CrashCatch::Config config{};

        config.appVersion = "1.0.0";
        config.buildConfig = "Release";

        config.dumpFolder = crashFolder / io::CRASH_LOGS;

        config.enableTextLog = true;
        config.includeStackTrace = true;

        config.showCrashDialog = false;

        config.additionalNotes = "CGemsEngine";

        config.onCrash = [](const CrashCatch::CrashContext& ctx) {
            std::cerr << "Crash detected!\n";
            std::cerr << "Log: " << ctx.logFilePath.string() << '\n';
            std::cerr << "Dump: " << ctx.dumpFilePath.string() << '\n';
        };

        CrashCatch::initialize(config);
    }
}