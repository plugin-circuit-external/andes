/*
    Andes - synthesiser plugin based on Perlin noise
    Copyright (C) 2017  Artem Popov <art@artfwo.net>

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#pragma once

#include <atomic>
#include <cstdint>
#include <random>

class Noise
{
public:
    Noise();
    ~Noise();

    float fbm(float z, int octaves, float persistence, float offset, float warping);

    uint32_t getSeed();

    // Makes new gradients. They are heard from the next update() on, so that this
    // can run while another thread plays.
    void setSeed(uint32_t seed);

    // Called by the thread that plays, between blocks
    void update();

private:
    // One table is played, one is written and one is waiting
    static constexpr int fresh = 4;
    float tables[3][65536];
    const float* gradients = tables[0];
    int playing = 0, writing = 1;
    std::atomic<int> waiting { 2 };

    std::mt19937 random;
    uint32_t seed_;

    float noise(float z, float offset);
};
