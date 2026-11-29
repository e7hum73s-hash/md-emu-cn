// SPDX-License-Identifier: GPL-3.0-or-later
// MD.emu 中文数值搜索扩展。仅操作模拟器自身的 68000 工作内存。
#pragma once
#include <cstdint>
#include <cstddef>
#include <limits>
#include <string_view>
#include <vector>
#include <algorithm>

class MdRamSearch
{
public:
    static constexpr std::size_t ramSize = 0x10000;
    static constexpr std::size_t maxLocks = 256;
    struct Lock { std::uint32_t offset, value; unsigned width; };
    unsigned width = 2;
    bool active = false;
    std::vector<std::uint32_t> results;
    std::vector<Lock> locks;
    std::uint64_t generation = 0;

    static bool validWidth(unsigned w) { return w == 1 || w == 2 || w == 4; }
    static std::uint32_t maximum(unsigned w)
    {
        return w == 1 ? 255u : w == 2 ? 65535u : 0xFFFFFFFFu;
    }
    static bool validAddress(std::uint32_t off, unsigned w)
    {
        return validWidth(w) && off <= ramSize - w;
    }
    // Strict decimal / 0x hexadecimal parsing; reject signs, trailing text and overflow.
    static bool parse(std::string_view s, unsigned w, std::uint32_t& value)
    {
        if(!validWidth(w)) return false;
        auto space = [](char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; };
        while(!s.empty() && space(s.front())) s.remove_prefix(1);
        while(!s.empty() && space(s.back())) s.remove_suffix(1);
        unsigned radix = 10;
        if(s.size() >= 2 && s[0] == '0' && (s[1] == 'x' || s[1] == 'X'))
        { radix = 16; s.remove_prefix(2); }
        if(s.empty()) return false;
        std::uint32_t n = 0, limit = maximum(w);
        for(char c : s)
        {
            unsigned d = c >= '0' && c <= '9' ? unsigned(c - '0') :
                c >= 'a' && c <= 'f' ? unsigned(c - 'a' + 10) :
                c >= 'A' && c <= 'F' ? unsigned(c - 'A' + 10) : 99;
            if(d >= radix || d > limit || n > (limit - d) / radix) return false;
            n = n * radix + d;
        }
        value = n;
        return true;
    }
    static std::uint32_t read(const std::uint8_t* ram, std::uint32_t off,
        unsigned w, bool swapped)
    {
        if(!ram || !validAddress(off, w)) return 0;
        std::uint32_t n = 0;
        for(unsigned i = 0; i < w; ++i)
            n = (n << 8) | ram[(off + i) ^ (swapped ? 1u : 0u)];
        return n;
    }
    static bool write(std::uint8_t* ram, std::uint32_t off, unsigned w,
        std::uint32_t value, bool swapped)
    {
        if(!ram || !validAddress(off, w) || value > maximum(w)) return false;
        for(unsigned i = 0; i < w; ++i)
            ram[(off + i) ^ (swapped ? 1u : 0u)] =
                std::uint8_t(value >> ((w - 1 - i) * 8));
        return true;
    }
    bool first(const std::uint8_t* ram, unsigned w, std::uint32_t value, bool swapped)
    {
        if(!ram || !validWidth(w) || value > maximum(w)) return false;
        results.clear(); width = w; active = true;
        // Include unaligned addresses; do not miss packed game structures.
        for(std::uint32_t off = 0; off <= ramSize - w; ++off)
            if(read(ram, off, w, swapped) == value) results.push_back(off);
        return true;
    }
    bool refine(const std::uint8_t* ram, std::uint32_t value, bool swapped)
    {
        if(!ram || !active || value > maximum(width)) return false;
        results.erase(std::remove_if(results.begin(), results.end(), [&](auto off)
            { return read(ram, off, width, swapped) != value; }), results.end());
        return true;
    }
    static bool overlaps(std::uint32_t a, unsigned aw, std::uint32_t b, unsigned bw)
    { return a < b + bw && b < a + aw; }
    bool conflicts(std::uint32_t off, unsigned w) const
    {
        for(auto& l : locks)
            if((l.offset != off || l.width != w) && overlaps(off, w, l.offset, l.width)) return true;
        return false;
    }
    bool set(std::uint8_t* ram, std::uint32_t off, unsigned w, std::uint32_t value, bool swapped)
    {
        if(conflicts(off, w) || !write(ram, off, w, value, swapped)) return false;
        for(auto& l : locks) if(l.offset == off && l.width == w) l.value = value;
        return true;
    }
    bool lock(std::uint8_t* ram, std::uint32_t off, unsigned w, std::uint32_t value, bool swapped)
    {
        if(!ram || !validAddress(off, w) || value > maximum(w) || conflicts(off, w)) return false;
        for(auto& l : locks) if(l.offset == off && l.width == w)
        { l.value = value; return write(ram, off, w, value, swapped); }
        if(locks.size() >= maxLocks) return false;
        locks.push_back({off, value, w});
        return write(ram, off, w, value, swapped);
    }
    bool isLocked(std::uint32_t off, unsigned w) const
    {
        return std::any_of(locks.begin(), locks.end(), [&](auto& l)
            { return l.offset == off && l.width == w; });
    }
    void unlock(std::uint32_t off, unsigned w)
    {
        locks.erase(std::remove_if(locks.begin(), locks.end(), [&](auto& l)
            { return l.offset == off && l.width == w; }), locks.end());
    }
    void applyLocks(std::uint8_t* ram, bool swapped) const
    {
        for(auto& l : locks) write(ram, l.offset, l.width, l.value, swapped);
    }
    void clearResults() { results.clear(); active = false; }
    // Clear on loading/closing/resetting a game or loading a state, including rewind.
    void resetSession() { clearResults(); locks.clear(); ++generation; }
};
