#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace j1 {

struct PatchResult {
    bool ok = false;
    std::wstring error;
    std::vector<std::wstring> log;
    std::string output_sha256;
    uint64_t output_size = 0;
    bool matched_reference = false;
};

PatchResult patch_firmware(
    const std::filesystem::path& input,
    const std::filesystem::path& output,
    const std::optional<std::filesystem::path>& reference = std::nullopt);

std::string to_utf8(const std::wstring& text);
std::wstring from_utf8(const std::string& text);

}
