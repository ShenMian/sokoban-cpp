// Copyright 2023-2026 ShenMian
// License(Apache-2.0)

module;

#include <cstdint>

export module tile;

export enum Tile : std::uint8_t {
    Floor = 1 << 0,
    Wall = 1 << 1,
    Crate = 1 << 2,
    Target = 1 << 3,
    Player = 1 << 4,

    Deadlocked = 1 << 5,
    PlayerMovable = 1 << 6,
    CrateMovable = 1 << 7,

    Unmovable = Wall | Deadlocked,
};
