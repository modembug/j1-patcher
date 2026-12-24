#include "j1_core.hpp"

#include "n1_tables.hpp"

#include <algorithm>
#include <array>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <sstream>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

namespace j1 {

namespace {

constexpr uint64_t EXPECTED_INPUT_SIZE = 13720928;
constexpr uint64_t EXPECTED_OUTPUT_SIZE = 13720928;
const char* const EXPECTED_INPUT_SHA256 =
    "ec9720657ae05313fea5adc887cd7f2de4376ee1e7813f8d239eb3dbf357d009";
const char* const EXPECTED_AX_SHA256 =
    "28f7b3500abaf08520078a84a4f3728cc8ea90de40a7bb82de2b79b6a7790fe3";
const char* const EXPECTED_BX_SHA256 =
    "678cae9265427fa5ee14df70a28becebf8487c53d20cb639a9a73ab1330a80c5";
const char* const EXPECTED_OUTPUT_SHA256 =
    "131e68ea2b6249eb015ca937511fd503063891f21c0ddb8e91c34416f626e631";

class Sha256 {
public:
    Sha256() {
        state_ = {
            0x6a09e667u, 0xbb67ae85u, 0x3c6ef372u, 0xa54ff53au,
            0x510e527fu, 0x9b05688cu, 0x1f83d9abu, 0x5be0cd19u,
        };
    }

    void update(const uint8_t* data, size_t len) {
        for (size_t i = 0; i < len; ++i) {
            data_[datalen_++] = data[i];
            if (datalen_ == 64) {
                transform();
                bitlen_ += 512;
                datalen_ = 0;
            }
        }
    }

    std::array<uint8_t, 32> finish() {
        const uint64_t bits = bitlen_ + static_cast<uint64_t>(datalen_) * 8;
        data_[datalen_++] = 0x80;
        if (datalen_ > 56) {
            while (datalen_ < 64) data_[datalen_++] = 0;
            transform();
            datalen_ = 0;
        }
        while (datalen_ < 56) data_[datalen_++] = 0;
        for (int i = 0; i < 8; ++i) {
            data_[63 - i] = static_cast<uint8_t>(bits >> (8 * i));
        }
        transform();

        std::array<uint8_t, 32> digest{};
        for (int i = 0; i < 8; ++i) {
            digest[i * 4 + 0] = static_cast<uint8_t>(state_[i] >> 24);
            digest[i * 4 + 1] = static_cast<uint8_t>(state_[i] >> 16);
            digest[i * 4 + 2] = static_cast<uint8_t>(state_[i] >> 8);
            digest[i * 4 + 3] = static_cast<uint8_t>(state_[i]);
        }
        return digest;
    }

private:
    static uint32_t rotr(uint32_t x, uint32_t n) {
        return (x >> n) | (x << (32 - n));
    }

    void transform() {
        static const uint32_t k[64] = {
            0x428a2f98u, 0x71374491u, 0xb5c0fbcfu, 0xe9b5dba5u,
            0x3956c25bu, 0x59f111f1u, 0x923f82a4u, 0xab1c5ed5u,
            0xd807aa98u, 0x12835b01u, 0x243185beu, 0x550c7dc3u,
            0x72be5d74u, 0x80deb1feu, 0x9bdc06a7u, 0xc19bf174u,
            0xe49b69c1u, 0xefbe4786u, 0x0fc19dc6u, 0x240ca1ccu,
            0x2de92c6fu, 0x4a7484aau, 0x5cb0a9dcu, 0x76f988dau,
            0x983e5152u, 0xa831c66du, 0xb00327c8u, 0xbf597fc7u,
            0xc6e00bf3u, 0xd5a79147u, 0x06ca6351u, 0x14292967u,
            0x27b70a85u, 0x2e1b2138u, 0x4d2c6dfcu, 0x53380d13u,
            0x650a7354u, 0x766a0abbu, 0x81c2c92eu, 0x92722c85u,
            0xa2bfe8a1u, 0xa81a664bu, 0xc24b8b70u, 0xc76c51a3u,
            0xd192e819u, 0xd6990624u, 0xf40e3585u, 0x106aa070u,
            0x19a4c116u, 0x1e376c08u, 0x2748774cu, 0x34b0bcb5u,
            0x391c0cb3u, 0x4ed8aa4au, 0x5b9cca4fu, 0x682e6ff3u,
            0x748f82eeu, 0x78a5636fu, 0x84c87814u, 0x8cc70208u,
            0x90befffau, 0xa4506cebu, 0xbef9a3f7u, 0xc67178f2u,
        };

        uint32_t w[64];
        for (int i = 0; i < 16; ++i) {
            w[i] = (static_cast<uint32_t>(data_[i * 4 + 0]) << 24) |
                   (static_cast<uint32_t>(data_[i * 4 + 1]) << 16) |
                   (static_cast<uint32_t>(data_[i * 4 + 2]) << 8) |
                   static_cast<uint32_t>(data_[i * 4 + 3]);
        }
        for (int i = 16; i < 64; ++i) {
            const uint32_t s0 = rotr(w[i - 15], 7) ^ rotr(w[i - 15], 18) ^ (w[i - 15] >> 3);
            const uint32_t s1 = rotr(w[i - 2], 17) ^ rotr(w[i - 2], 19) ^ (w[i - 2] >> 10);
            w[i] = w[i - 16] + s0 + w[i - 7] + s1;
        }

        uint32_t a = state_[0];
        uint32_t b = state_[1];
        uint32_t c = state_[2];
        uint32_t d = state_[3];
        uint32_t e = state_[4];
        uint32_t f = state_[5];
        uint32_t g = state_[6];
        uint32_t h = state_[7];

        for (int i = 0; i < 64; ++i) {
            const uint32_t s1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25);
            const uint32_t ch = (e & f) ^ ((~e) & g);
            const uint32_t temp1 = h + s1 + ch + k[i] + w[i];
            const uint32_t s0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22);
            const uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
            const uint32_t temp2 = s0 + maj;

            h = g;
            g = f;
            f = e;
            e = d + temp1;
            d = c;
            c = b;
            b = a;
            a = temp1 + temp2;
        }

        state_[0] += a;
        state_[1] += b;
        state_[2] += c;
        state_[3] += d;
        state_[4] += e;
        state_[5] += f;
        state_[6] += g;
        state_[7] += h;
    }

    std::array<uint32_t, 8> state_{};
    uint64_t bitlen_ = 0;
    uint8_t data_[64]{};
    size_t datalen_ = 0;
};

std::string sha256_hex(const uint8_t* data, size_t len) {
    Sha256 sha;
    sha.update(data, len);
    const auto digest = sha.finish();
    static const char* const hex = "0123456789abcdef";
    std::string out;
    out.resize(64);
    for (size_t i = 0; i < digest.size(); ++i) {
        out[i * 2] = hex[digest[i] >> 4];
        out[i * 2 + 1] = hex[digest[i] & 0x0f];
    }
    return out;
}

std::string sha256_hex(const std::vector<uint8_t>& data) {
    return sha256_hex(data.data(), data.size());
}

uint32_t read_be32(const std::vector<uint8_t>& d, size_t off) {
    return (static_cast<uint32_t>(d[off + 0]) << 24) |
           (static_cast<uint32_t>(d[off + 1]) << 16) |
           (static_cast<uint32_t>(d[off + 2]) << 8) |
           static_cast<uint32_t>(d[off + 3]);
}

uint16_t read_be16(const std::vector<uint8_t>& d, size_t off) {
    return static_cast<uint16_t>((static_cast<uint16_t>(d[off]) << 8) | d[off + 1]);
}

void write_be16(std::vector<uint8_t>& d, size_t off, uint16_t v) {
    d[off] = static_cast<uint8_t>(v >> 8);
    d[off + 1] = static_cast<uint8_t>(v);
}

std::vector<uint8_t> from_hex(const char* hex) {
    const size_t n = std::strlen(hex);
    if (n % 2 != 0) return {};
    auto nibble = [](char c) -> int {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    };
    std::vector<uint8_t> out;
    out.reserve(n / 2);
    for (size_t i = 0; i < n; i += 2) {
        const int hi = nibble(hex[i]);
        const int lo = nibble(hex[i + 1]);
        if (hi < 0 || lo < 0) return {};
        out.push_back(static_cast<uint8_t>((hi << 4) | lo));
    }
    return out;
}

bool paths_same(const std::filesystem::path& a, const std::filesystem::path& b) {
    std::error_code ec;
    auto ca = std::filesystem::weakly_canonical(a, ec);
    if (ec) ca = std::filesystem::absolute(a, ec);
    ec.clear();
    auto cb = std::filesystem::weakly_canonical(b, ec);
    if (ec) cb = std::filesystem::absolute(b, ec);
    return _wcsicmp(ca.c_str(), cb.c_str()) == 0;
}

bool read_file(const std::filesystem::path& path, std::vector<uint8_t>& out,
               std::wstring& err) {
    std::ifstream f(path, std::ios::binary | std::ios::ate);
    if (!f) {
        err = L"Unable to open file: " + path.wstring();
        return false;
    }
    const std::streamoff size = f.tellg();
    if (size < 0) {
        err = L"Unable to determine file size: " + path.wstring();
        return false;
    }
    out.resize(static_cast<size_t>(size));
    f.seekg(0, std::ios::beg);
    if (size > 0 && !f.read(reinterpret_cast<char*>(out.data()),
                            static_cast<std::streamsize>(size))) {
        err = L"Unable to read file: " + path.wstring();
        return false;
    }
    return true;
}

bool write_file(const std::filesystem::path& path, const std::vector<uint8_t>& data,
                std::wstring& err) {
    const auto parent = path.parent_path();
    if (!parent.empty()) {
        std::error_code ec;
        std::filesystem::create_directories(parent, ec);
        if (ec) {
            err = L"Unable to create output directory: " + parent.wstring();
            return false;
        }
    }
    std::ofstream f(path, std::ios::binary | std::ios::trunc);
    if (!f) {
        err = L"Unable to create output file: " + path.wstring();
        return false;
    }
    if (!data.empty()) {
        f.write(reinterpret_cast<const char*>(data.data()),
                static_cast<std::streamsize>(data.size()));
    }
    if (!f.good()) {
        f.close();
        std::error_code ec;
        std::filesystem::remove(path, ec);
        err = L"Unable to write output file: " + path.wstring();
        return false;
    }
    return true;
}

std::vector<uint16_t> make_crc_table() {
    std::vector<uint16_t> table(256);
    for (uint32_t i = 0; i < 256; ++i) {
        uint32_t c = i << 8;
        for (int b = 0; b < 8; ++b) {
            c = (c & 0x8000) ? (((c << 1) ^ 0x1021) & 0xffff) : ((c << 1) & 0xffff);
        }
        table[i] = static_cast<uint16_t>(c);
    }
    return table;
}

uint16_t crc16(const uint8_t* data, size_t len) {
    static const std::vector<uint16_t> table = make_crc_table();
    uint16_t crc = 0;
    for (size_t i = 0; i < len; ++i) {
        crc = static_cast<uint16_t>((crc << 8) ^ table[((crc >> 8) ^ data[i]) & 0xff]);
    }
    return crc;
}

void n1_xor_transform(std::vector<uint8_t>& buf) {
    for (size_t i = 0x20; i < buf.size(); ++i) {
        buf[i] ^= N1_T1[i & 0xff] ^ N1_T2[(i >> 8) & 0xff] ^ N1_T3[i >> 16];
    }
}

struct Module {
    std::string name;
    uint32_t offset = 0;
    uint32_t size = 0;
    uint32_t flags = 0;
    uint32_t reserved = 0;
};

struct Container {
    std::vector<uint8_t> plain;
    std::vector<Module> modules;
    size_t max_end = 0;
};

bool decode_n1_container(const std::vector<uint8_t>& raw, Container& c,
                         std::wstring& err) {
    if (raw.size() < 0x50) {
        err = L"Input is too small to be a Nikon 1 firmware container.";
        return false;
    }
    for (size_t i = 0; i < 0x20; ++i) {
        if (raw[i] != 0x20) {
            err = L"Input does not have the Nikon 1 0x20-space prefix.";
            return false;
        }
    }

    c.plain = raw;
    n1_xor_transform(c.plain);

    const uint32_t count = read_be32(c.plain, 0x20);
    const uint32_t dir_size = read_be32(c.plain, 0x24);
    if (count < 1 || count > 32 || dir_size != 0x30 + count * 0x20 ||
        dir_size > c.plain.size()) {
        err = L"Input is not a valid Nikon 1 container.";
        return false;
    }

    c.modules.clear();
    c.max_end = dir_size;
    for (uint32_t i = 0; i < count; ++i) {
        const size_t entry = 0x30 + static_cast<size_t>(i) * 0x20;
        size_t name_len = 0;
        while (name_len < 16 && c.plain[entry + name_len] != 0) ++name_len;
        if (name_len == 0 || name_len == 16) {
            err = L"Invalid module name in firmware directory.";
            return false;
        }
        Module m;
        m.name.assign(reinterpret_cast<const char*>(c.plain.data() + entry), name_len);
        m.offset = read_be32(c.plain, entry + 16);
        m.size = read_be32(c.plain, entry + 20);
        m.flags = read_be32(c.plain, entry + 24);
        m.reserved = read_be32(c.plain, entry + 28);
        if (m.offset < dir_size || m.size < 2 ||
            static_cast<uint64_t>(m.offset) + m.size > c.plain.size()) {
            err = L"Invalid module offset/size in firmware directory.";
            return false;
        }
        c.modules.push_back(m);
        c.max_end = std::max<size_t>(c.max_end,
                                     static_cast<size_t>(m.offset) + m.size);
    }
    if (c.max_end + 2 > c.plain.size()) {
        err = L"Firmware container is truncated.";
        return false;
    }
    return true;
}

bool verify_container_crcs(const Container& c, std::wstring& err) {
    for (const auto& m : c.modules) {
        const uint16_t stored = read_be16(c.plain, static_cast<size_t>(m.offset) + m.size - 2);
        const uint16_t calc = crc16(c.plain.data() + m.offset, m.size - 2);
        if (stored != calc) {
            err = L"Input module CRC mismatch: " + from_utf8(m.name);
            return false;
        }
    }
    const uint16_t stored = read_be16(c.plain, c.max_end);
    const uint16_t calc = crc16(c.plain.data(), c.max_end);
    if (stored != calc) {
        err = L"Input package CRC mismatch.";
        return false;
    }
    return true;
}

bool patch_checked(std::vector<uint8_t>& data, size_t offset,
                   const std::vector<uint8_t>& original,
                   const std::vector<uint8_t>& replacement,
                   const wchar_t* label, std::wstring& err) {
    const size_t need = std::max(original.size(), replacement.size());
    if (offset > data.size() || need > data.size() - offset) {
        err = std::wstring(L"Patch site out of range: ") + label;
        return false;
    }
    if (std::memcmp(data.data() + offset, original.data(), original.size()) != 0) {
        std::wostringstream ss;
        ss << L"Unexpected original bytes at " << label << L" offset 0x"
           << std::hex << offset << L".";
        err = ss.str();
        return false;
    }
    std::memcpy(data.data() + offset, replacement.data(), replacement.size());
    return true;
}

bool contains_bytes(const std::vector<uint8_t>& data, const char* needle) {
    const size_t n = std::strlen(needle);
    if (n == 0 || data.size() < n) return false;
    for (size_t i = 0; i + n <= data.size(); ++i) {
        if (std::memcmp(data.data() + i, needle, n) == 0) return true;
    }
    return false;
}

bool patch_ax_module(std::vector<uint8_t>& ax, std::wstring& err) {
    const struct {
        size_t offset;
        const char* original;
        const char* replacement;
        const wchar_t* label;
    } patches[] = {

        {0x1311E8, "84059FE5", "0400A0E31EFF2FE1", L"lens status"},

        {0x6184,
         "70402de94c5b1fe50040a0e3c80095e5010050e30100001a",
         "10402de924409fe5c80094e5010050e30300000ad0feffebb5feffeb0100a0e31080bde8b2feffeb0000a0e31080bde8749002a0",
         L"magnifier gate"},

        {0x6910, "defdffeb000050e3", "14401fe5700000ea", L"magnifier J/OK"},

        {0x8AFD8, "10402de9", "0400A0E31EFF2FE1", L"magnifier mode"},

        {0x2013E8, "010050e3", "0000a0e1", L"exposure scale HUD gate"},
        {0x201400, "0100001a", "010000ea", L"exposure scale state gate"},
        {0x201424, "0600000a", "0000a0e1", L"exposure scale lens gate"},
    };
    for (const auto& p : patches) {
        const auto orig = from_hex(p.original);
        const auto repl = from_hex(p.replacement);
        if (orig.empty() || repl.empty()) {
            err = L"Invalid internal patch constant.";
            return false;
        }
        if (!patch_checked(ax, p.offset, orig, repl, p.label, err)) return false;
    }

    const std::string old_version = "Ver.1.4004";
    const std::string new_version = "Ver.1.4500";
    size_t count = 0;
    for (size_t i = 0; i + old_version.size() <= ax.size();) {
        if (std::memcmp(ax.data() + i, old_version.data(), old_version.size()) == 0) {
            std::memcpy(ax.data() + i, new_version.data(), new_version.size());
            ++count;
            i += old_version.size();
        } else {
            ++i;
        }
    }
    if (count != 7) {
        std::wostringstream ss;
        ss << L"Expected 7 version strings, found " << count << L".";
        err = ss.str();
        return false;
    }
    if (contains_bytes(ax, "Ver.1.4004")) {
        err = L"Old version string still present after replacement.";
        return false;
    }
    if (std::memcmp(ax.data() + 0x808, new_version.data(), new_version.size()) != 0) {
        err = L"Canonical version string at 0x808 was not updated.";
        return false;
    }
    const uint8_t expected_ptr[4] = {0x08, 0x08, 0x08, 0x00};
    const uint8_t expected_magic[4] = {0x02, 0x06, 0x00, 0x00};
    if (std::memcmp(ax.data() + 0x800, expected_ptr, 4) != 0) {
        err = L"Version-string pointer at 0x800 changed unexpectedly.";
        return false;
    }
    if (std::memcmp(ax.data() + 0x804, expected_magic, 4) != 0) {
        err = L"Update header magic at 0x804 changed unexpectedly.";
        return false;
    }
    return true;
}

}

std::string to_utf8(const std::wstring& text) {
    if (text.empty()) return {};
    const int n = WideCharToMultiByte(CP_UTF8, 0, text.data(),
                                      static_cast<int>(text.size()),
                                      nullptr, 0, nullptr, nullptr);
    if (n <= 0) return {};
    std::string out(static_cast<size_t>(n), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()),
                        out.data(), n, nullptr, nullptr);
    return out;
}

std::wstring from_utf8(const std::string& text) {
    if (text.empty()) return {};
    const int n = MultiByteToWideChar(CP_UTF8, 0, text.data(),
                                      static_cast<int>(text.size()), nullptr, 0);
    if (n <= 0) return {};
    std::wstring out(static_cast<size_t>(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()),
                        out.data(), n);
    return out;
}

PatchResult patch_firmware(
    const std::filesystem::path& input,
    const std::filesystem::path& output,
    const std::optional<std::filesystem::path>& reference) {
    PatchResult result;
    auto log = [&](const std::wstring& line) { result.log.push_back(line); };
    auto fail = [&](const std::wstring& message) {
        result.ok = false;
        result.error = message;
        return result;
    };

    if (paths_same(input, output)) {
        return fail(L"Output path must be different from the input path.");
    }

    std::vector<uint8_t> raw;
    std::wstring err;
    if (!read_file(input, raw, err)) return fail(err);

    const std::string input_sha = sha256_hex(raw);
    if (raw.size() != EXPECTED_INPUT_SIZE || input_sha != EXPECTED_INPUT_SHA256) {
        std::wostringstream ss;
        ss << L"Input firmware is not the exact official Nikon 1 J1 v1.40 image used as the base.\n"
           << L"  Input:    " << input.wstring() << L"\n"
           << L"  Size:     " << raw.size() << L" bytes (expected " << EXPECTED_INPUT_SIZE << L")\n"
           << L"  SHA-256:  " << from_utf8(input_sha) << L"\n"
           << L"  Expected: " << from_utf8(EXPECTED_INPUT_SHA256) << L"\n"
           << L"Refusing to patch a different firmware file.";
        return fail(ss.str());
    }
    {
        std::wostringstream ss;
        ss << L"Input verified: " << input.wstring() << L" (" << raw.size()
           << L" bytes, SHA-256 " << from_utf8(input_sha) << L")";
        log(ss.str());
    }

    Container container;
    if (!decode_n1_container(raw, container, err)) return fail(err);
    if (!verify_container_crcs(container, err)) return fail(err);

    if (container.modules.size() != 2 ||
        container.modules[0].name != "ax75014004.bin" ||
        container.modules[1].name != "bx75014000.bin") {
        return fail(L"Unexpected module layout in input firmware.");
    }

    const Module& ax_mod = container.modules[0];
    const Module& bx_mod = container.modules[1];
    const std::vector<uint8_t> ax_original(
        container.plain.begin() + ax_mod.offset,
        container.plain.begin() + ax_mod.offset + ax_mod.size);
    const std::vector<uint8_t> bx_original(
        container.plain.begin() + bx_mod.offset,
        container.plain.begin() + bx_mod.offset + bx_mod.size);
    const std::string ax_sha = sha256_hex(ax_original);
    const std::string bx_sha = sha256_hex(bx_original);
    if (ax_sha != EXPECTED_AX_SHA256 || bx_sha != EXPECTED_BX_SHA256) {
        return fail(L"Unpacked module hashes do not match the expected base modules.");
    }
    log(L"Unpacked module hashes verified (AX and BX).");

    std::vector<uint8_t> ax_patched = ax_original;
    if (!patch_ax_module(ax_patched, err)) return fail(err);
    std::copy(ax_patched.begin(), ax_patched.end(),
              container.plain.begin() + ax_mod.offset);
    log(L"Applied v1.45.00 patches and version bump to AX module.");

    const char* const new_names[2] = {"ax75014500.bin", "bx75014500.bin"};
    for (size_t i = 0; i < 2; ++i) {
        const size_t entry = 0x30 + i * 0x20;
        std::memset(container.plain.data() + entry, 0, 16);
        std::memcpy(container.plain.data() + entry, new_names[i],
                    std::strlen(new_names[i]));
    }

    for (const auto& m : container.modules) {
        const uint16_t crc = crc16(container.plain.data() + m.offset, m.size - 2);
        write_be16(container.plain, static_cast<size_t>(m.offset) + m.size - 2, crc);
    }
    const uint16_t pkg_crc = crc16(container.plain.data(), container.max_end);
    write_be16(container.plain, container.max_end, pkg_crc);
    log(L"Recomputed module and package CRCs.");

    std::vector<uint8_t> out = container.plain;
    n1_xor_transform(out);

    if (out.size() != EXPECTED_OUTPUT_SIZE) {
        return fail(L"Internal error: unexpected output size.");
    }
    const std::string output_sha = sha256_hex(out);
    if (output_sha != EXPECTED_OUTPUT_SHA256) {
        std::wostringstream ss;
        ss << L"Internal self-check failed: output SHA-256 does not match known J1_0145 build.\n"
           << L"  Output:   " << from_utf8(output_sha) << L"\n"
           << L"  Expected: " << from_utf8(EXPECTED_OUTPUT_SHA256);
        return fail(ss.str());
    }

    if (reference.has_value()) {
        std::vector<uint8_t> ref_data;
        if (!read_file(*reference, ref_data, err)) return fail(err);
        if (ref_data != out) {
            size_t diff = 0;
            while (diff < ref_data.size() && diff < out.size() && ref_data[diff] == out[diff]) {
                ++diff;
            }
            std::wostringstream ss;
            ss << L"Output firmware differs from reference:\n"
               << L"  Reference: " << reference->wstring() << L"\n"
               << L"  First difference at byte offset 0x" << std::hex << diff;
            return fail(ss.str());
        }
        result.matched_reference = true;
        std::wostringstream ss;
        ss << L"Reference match: byte-identical to " << reference->wstring()
           << L" (SHA-256 " << from_utf8(sha256_hex(ref_data)) << L")";
        log(ss.str());
    }

    if (!write_file(output, out, err)) return fail(err);
    {
        std::wostringstream ss;
        ss << L"Output written: " << output.wstring() << L" (" << out.size()
           << L" bytes, SHA-256 " << from_utf8(output_sha) << L")";
        log(ss.str());
    }

    result.output_sha256 = output_sha;
    result.output_size = out.size();
    result.ok = true;
    return result;
}

}
