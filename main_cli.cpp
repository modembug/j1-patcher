#define NOMINMAX
#include <windows.h>

#include "j1_core.hpp"

#include <filesystem>
#include <iostream>
#include <optional>
#include <string>
#include <vector>

namespace {

const wchar_t* usage_text() {
    return
        L"Usage: j1_patcher_cli <input J1_0140.bin> <output firmware.bin> [--reference known-good.bin]\n"
        L"\n"
        L"The input must be the exact official Nikon 1 J1 v1.40 firmware image\n"
        L"(SHA-256 ec9720657ae05313fea5adc887cd7f2de4376ee1e7813f8d239eb3dbf357d009).\n"
        L"The output is our experimental v1.45.00 patched firmware.\n";
}

}

int wmain(int argc, wchar_t** argv) {
    std::vector<std::filesystem::path> positional;
    std::optional<std::filesystem::path> reference;

    for (int i = 1; i < argc; ++i) {
        const std::wstring arg = argv[i];
        if (arg == L"--help" || arg == L"-h" || arg == L"/?") {
            std::cout << j1::to_utf8(usage_text());
            return 0;
        }
        if (arg == L"--reference") {
            if (i + 1 >= argc || reference.has_value()) {
                std::cerr << "error: --reference requires one path argument\n";
                std::cerr << j1::to_utf8(usage_text());
                return 2;
            }
            reference = std::filesystem::path(argv[++i]);
            continue;
        }
        if (!arg.empty() && arg[0] == L'-') {
            std::cerr << "error: unknown option: " << j1::to_utf8(arg) << "\n";
            std::cerr << j1::to_utf8(usage_text());
            return 2;
        }
        positional.emplace_back(arg);
    }

    if (positional.size() != 2) {
        std::cerr << "error: expected input and output firmware paths\n";
        std::cerr << j1::to_utf8(usage_text());
        return 2;
    }

    const j1::PatchResult result =
        j1::patch_firmware(positional[0], positional[1], reference);

    for (const auto& line : result.log) {
        std::cout << j1::to_utf8(line) << "\n";
    }
    if (!result.ok) {
        std::cerr << "error: " << j1::to_utf8(result.error) << "\n";
        return 1;
    }
    std::cout << "Success.\n";
    return 0;
}
