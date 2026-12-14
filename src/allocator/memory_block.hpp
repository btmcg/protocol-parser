// Derived from foonathan/memory (https://github.com/foonathan/memory),
// Copyright (C) 2015-2023 Jonathan Müller and foonathan/memory contributors,
// used under the zlib licence (see LICENSE.foonathan-memory in this directory).
// This file is an altered version of that work and is not the original software.

#pragma once

#include <cstddef> // std::size_t
#include <cstdint>


struct memory_block
{
    void* memory = nullptr;
    std::size_t size = 0;

    constexpr memory_block() noexcept = default;
    constexpr memory_block(void* mem, std::size_t s) noexcept
            : memory(mem)
            , size(s)
    {
        // empty
    }

    constexpr bool
    contains(void const* address) const noexcept
    {
        if (address == nullptr)
            return false;

        auto mem = static_cast<std::uint8_t const*>(memory);
        auto addr = static_cast<std::uint8_t const*>(address);
        return addr >= mem && addr < mem + size;
    }
};
