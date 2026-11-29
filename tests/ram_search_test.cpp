// SPDX-License-Identifier: GPL-3.0-or-later
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "RamSearch.hh"
#include <array>
#include <cassert>
#include <iostream>
#include <random>
int main()
{
    using S = MdRamSearch;
    std::uint32_t n = 123;
    assert(S::parse(" 1000 ", 2, n) && n == 1000);
    assert(S::parse("0xFFFFFFFF", 4, n) && n == 0xFFFFFFFFu);
    assert(S::parse("0Xff", 1, n) && n == 255);
    assert(S::parse("08", 1, n) && n == 8);
    for(auto text : {"", " ", "-1", "+1", "256", "0x100", "0x", "1.5", "12abc", "1 2", "999999999999999999999"})
        assert(!S::parse(text, 1, n));
    assert(!S::parse("4294967296", 4, n));
    assert(!S::parse("65536", 2, n));
    assert(!S::parse("1", 3, n));
    for(bool swapped : {false, true})
    {
        std::array<std::uint8_t, S::ramSize> ram{};
        ram.fill(0xA5);
        // Independent byte-layout oracle; test unaligned offsets and zero high bytes.
        for(unsigned w : {1u, 2u, 4u})
        {
            std::mt19937 random(20 + w);
            for(unsigned i = 0; i < 1000; ++i)
            {
                std::uint32_t off = random() % (S::ramSize - w + 1);
                std::uint32_t value = random() & S::maximum(w);
                auto before = ram;
                assert(S::write(ram.data(), off, w, value, swapped));
                for(unsigned b = 0; b < w; ++b)
                    assert(ram[(off + b) ^ unsigned(swapped)] == std::uint8_t(value >> ((w - 1 - b) * 8)));
                assert(S::read(ram.data(), off, w, swapped) == value);
                for(std::uint32_t a = 0; a < S::ramSize; ++a)
                    if(a < off || a >= off + w)
                        assert(ram[a ^ unsigned(swapped)] == before[a ^ unsigned(swapped)]);
            }
            auto before = ram;
            assert(!S::write(ram.data(), S::ramSize - w + 1, w, 0, swapped));
            assert(ram == before);
            assert(S::write(ram.data(), S::ramSize - w, w, 0, swapped));
            assert(S::read(ram.data(), S::ramSize - w, w, swapped) == 0);
        }
        ram.fill(0xA5);
        S s;
        assert(!s.refine(ram.data(), 1000, swapped));
        assert(S::write(ram.data(), 100, 2, 1000, swapped));
        assert(S::write(ram.data(), 201, 2, 1000, swapped));
        assert(s.first(ram.data(), 2, 1000, swapped));
        assert((s.results == std::vector<std::uint32_t>{100, 201}));
        assert(S::write(ram.data(), 201, 2, 950, swapped));
        assert(s.refine(ram.data(), 950, swapped));
        assert((s.results == std::vector<std::uint32_t>{201}));
        assert(s.refine(ram.data(), 951, swapped) && s.results.empty() && s.active);
        assert(S::write(ram.data(), 300, 2, 951, swapped));
        assert(s.refine(ram.data(), 951, swapped) && s.results.empty());
        assert(s.first(ram.data(), 2, 951, swapped) && s.results.size() == 1);
        auto oldResults = s.results;
        assert(!s.first(ram.data(), 2, 65536, swapped) && s.results == oldResults);
        assert(!s.first(ram.data(), 3, 1, swapped));
        assert(s.lock(ram.data(), 201, 2, 999, swapped));
        assert(s.isLocked(201, 2));
        assert(!s.lock(ram.data(), 202, 1, 1, swapped));
        assert(!s.set(ram.data(), 200, 4, 1, swapped));
        assert(S::write(ram.data(), 201, 2, 0, swapped));
        s.applyLocks(ram.data(), swapped);
        assert(S::read(ram.data(), 201, 2, swapped) == 999);
        assert(s.set(ram.data(), 201, 2, 900, swapped));
        s.applyLocks(ram.data(), swapped);
        assert(S::read(ram.data(), 201, 2, swapped) == 900);
        assert(s.lock(ram.data(), 201, 2, 800, swapped) && s.locks.size() == 1);
        s.unlock(201, 2);
        assert(s.locks.empty());
        assert(S::write(ram.data(), 201, 2, 1, swapped));
        s.applyLocks(ram.data(), swapped);
        assert(S::read(ram.data(), 201, 2, swapped) == 1);
        for(unsigned i = 0; i < S::maxLocks; ++i) assert(s.lock(ram.data(), i, 1, i, swapped));
        assert(!s.lock(ram.data(), 1000, 1, 1, swapped));
        assert(s.lock(ram.data(), 0, 1, 1, swapped));
        auto generation = s.generation;
        s.resetSession();
        assert(!s.active && s.results.empty() && s.locks.empty() && s.generation == generation + 1);
        ram.fill(0);
        assert(s.first(ram.data(), 1, 0, swapped) && s.results.size() == 65536);
        assert(s.first(ram.data(), 2, 0, swapped) && s.results.size() == 65535);
        assert(s.first(ram.data(), 4, 0, swapped) && s.results.size() == 65533);
        assert(!S::write(nullptr, 0, 1, 0, swapped));
        auto before = ram;
        assert(!S::write(ram.data(), 0, 1, 256, swapped));
        assert(!S::write(ram.data(), 0, 3, 1, swapped));
        assert(ram == before);
    }
    std::cout << "RAM search tests passed\n";
}
