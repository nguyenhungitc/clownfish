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

#pragma once
#include "position.h"

namespace jq {

// Indexed by PieceType (DARK unused). Constant: Position keeps the mean value of the urn (urnMean) from it.
extern const int PieceValue[9];
// Of a piece drawn from the urn, as c sees it: pieces of c count for, those of the enemy against.
inline int urn_mean_value(const Position& pos, Color c) { return c == RED ? pos.urnMean : -pos.urnMean; }
// A face-down piece to its side: its moves and the right to reveal it, not its identity, which is as likely to be the
// enemy's. A search parameter (DarkValue).
extern int g_darkValue;
// The weights of the hand-written evaluation (options Ev...), apart from the constant PieceValue of the
// exchanges. Tuned with tools/spsa.py (6,000 pairs at 1,500 nodes per move).
struct EvalWeights {
    int rook = 852, cannon = 423, horse = 395, advisor = 239, elephant = 237, soldier = 85;
    int rookMobility = 4, cannonMobility = 2;       // per empty square on its lines
    int rookKingFile = 16, cannonKingFile = 29;     // on the file of the enemy king
    int horseCentre = 9, horseMiddle = 14;          // per file towards the centre; on the middle ranks
    int soldierCrossed = 85, soldierRank = 19, soldierCentre = 7;  // beyond the river
    int guard = 7;                                  // an advisor or elephant in its own palace
    int dark = 55, darkMean = 34;                   // a face-down piece; percent of the mean value of the urn
    int tempo = 18;
};
extern EvalWeights g_evalWeights;
Value classical_eval(const Position& pos);   // side-to-move perspective
Value evaluate(const Position& pos);         // the network if one is loaded, otherwise classical

}  // namespace jq
