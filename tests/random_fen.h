/*
  Clownfish, a UCI mixed jieqi engine
  Copyright (C) 2026 The Clownfish developers (see AUTHORS file)

  Clownfish is free software: you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation, either version 3 of the License, or
  (at your option) any later version.

  Clownfish is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.

  You should have received a copy of the GNU General Public License
  along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

// Random positions for the tests.
#pragma once
#include "position.h"

#include <algorithm>
#include <random>
#include <string>
#include <vector>

namespace jq {

using Rng = std::mt19937_64;
inline int pick(Rng& rng, int n) { return int(rng() % unsigned(n)); }

// A fen with few pieces, so that checks, chases and repetitions are frequent.
inline std::string random_fen(Rng& rng, int maxPieces, bool counters) {
    std::vector<char> cells(NUM_SQ, '.'), bag;
    std::vector<int> palace;
    for (int s = 0; s < NUM_SQ; ++s)
        if (in_palace(RED, s)) palace.push_back(s);
    cells[std::size_t(palace[std::size_t(pick(rng, 9))])] = 'K';
    cells[std::size_t(palace[std::size_t(pick(rng, 9))] + 63)] = 'k';
    for (int o = 0; o < NUM_OUTCOMES; ++o)
        for (int k = 0; k < URN_INIT[o % NUM_SLOTS]; ++k) bag.push_back(piece_char(outcome_piece(RED, o)));
    std::shuffle(bag.begin(), bag.end(), rng);
    const int pieces = 2 + pick(rng, maxPieces - 1), darkPercent = pick(rng, 3) * 30;
    std::size_t dark[2] = {0, 0};
    for (int i = 0; i < pieces; ++i) {
        const int s = pick(rng, NUM_SQ);
        if (cells[std::size_t(s)] != '.') continue;
        const Color c = s < 45 ? RED : BLACK;
        if (pick(rng, 100) < darkPercent && T.darkRole[c][s]) {
            if (dark[0] + dark[1] >= bag.size()) continue;
            cells[std::size_t(s)] = c == RED ? 'X' : 'x';
            ++dark[c];
        } else if (bag.size() > dark[0] + dark[1]) {
            cells[std::size_t(s)] = bag.back();
            bag.pop_back();
        }
    }
    std::string fen;
    for (int r = 9; r >= 0; --r) {
        int empty = 0;
        for (int f = 0; f < 9; ++f) {
            const char ch = cells[std::size_t(make_sq(f, r))];
            if (ch == '.') { ++empty; continue; }
            if (empty) fen += char('0' + empty);
            empty = 0;
            fen += ch;
        }
        if (empty) fen += char('0' + empty);
        if (r) fen += '/';
    }
    fen += pick(rng, 2) ? " w " : " b ";
    std::string pool;
    for (const char ch : std::string("RACPNBracpnb"))
        if (const auto n = std::count(bag.begin(), bag.end(), ch)) pool += ch + std::to_string(n);
    fen += pool.empty() ? "-" : pool;
    static const int OWN[] = {0, 0, 5, 8, 9, 10, 10}, QUIET[] = {0, 0, 30, 70, 78};
    fen += " " + std::to_string(counters ? QUIET[pick(rng, 5)] : 0) + " " + std::to_string(1 + pick(rng, 60));
    for (int c = 0; c < 2; ++c) fen += " " + std::to_string(counters && dark[c] ? OWN[pick(rng, 7)] : 0);
    return fen;
}
// One that can be played.
inline std::string playable_fen(Rng& rng, int maxPieces, bool counters) {
    Position p;
    std::string fen;
    do fen = random_fen(rng, maxPieces, counters);
    while (!p.set_fen(fen));
    return fen;
}

}  // namespace jq
