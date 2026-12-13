// Copyright 2023-2026 ShenMian
// License(Apache-2.0)

module;

#include <array>
#include <cstddef>
#include <cstdint>

export module crc32;

export constexpr auto generate_table() -> std::array<std::uint32_t, 256> {
    std::array<std::uint32_t, 256> table;

    for (std::uint32_t i = 0; i < 256; i++) {
        std::uint32_t c = i;
        for (std::size_t j = 0; j < 8; j++) {
            constexpr std::uint32_t polynomial = 0xEDB88320;
            if (c & 1) {
                c = polynomial ^ (c >> 1);
            } else {
                c >>= 1;
            }
        }
        table[i] = c;
    }
    return table;
}

export constexpr auto
crc32(std::uint32_t initial, const void* buf, std::size_t len) -> std::uint32_t {
    constexpr auto table = generate_table();

    std::uint32_t c = initial ^ 0xFFFFFFFF;
    const auto* u = static_cast<const std::uint8_t*>(buf);
    for (std::size_t i = 0; i < len; i++) {
        c = table[(c ^ u[i]) & 0xFF] ^ (c >> 8);
    }
    return c ^ 0xFFFFFFFF;
}
