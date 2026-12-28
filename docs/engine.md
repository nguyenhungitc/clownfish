# Changing the engine for mixed jieqi

## 1. Differences from jieqi

| | Jieqi | Mixed jieqi |
|---|---|---|
| Pool | One per side | One shared pool of 30 |
| Colour of a revealed piece | The mover's | That of the piece drawn |
| Capturing own-side face-down pieces | No | Yes |
| Losing the king | Illegal move | Legal |
| Winning | The opponent has no move | Capturing the king; no moves also wins but is very rare |
| Draw counter | Only a capture resets it | A capture **or a reveal** resets it |
| Per-side limit | None | 10 quiet moves in a row while the side has face-down pieces |
| Repetition without an offence | Draw | The side making occurrence 3 **loses** if it has face-down pieces |
| Perpetual check | Every move gives check | Every move creates a **new** threat to the king |
| Lack of material | | Never a draw |
| Pieces per side | At most 16 | At most 31 |
| FEN | 5 fields | 7 fields |

With a shared pool a reveal is no longer "one more piece for me": at the start the revealed piece is equally likely to be one's own or the enemy's.

## 2. Position

### `types.h`
- `make_move(from, to, reveal)`: `reveal` is 4 bits of piece type without a colour. It needs 5 bits (a `Piece` code: type and colour).
  `reveal_of` then returns a `Piece`.
- `URN_INIT` stays: it is the number of pieces of each kind **per colour**.

### `tables.*`
- `zUrn[2][6][8]` keeps its layout; the first index is the colour of the piece in the pool.
- Add Zobrist keys for the two own counters, see "Keys".

### `position.*`
- `MAX_MOVES = 160` → 256. A rough upper bound is 224: 119 moves for a full set of face-up pieces and 105 for 15 face-down ones. Random
  games reached 81.
- `plist[2][16]` → `[2][32]`.
- `urnTotal[2]` and `urnMean[2]` become one total and a **signed mean** for the side to move:
  `Σ (urn[own][t] − urn[enemy][t]) · value[t] / total`.
- `add_piece`/`remove_piece`: `do_move` must take the face-down piece from the mover and add the face-up piece to the side of the revealed
  colour. `undo_move` does the reverse. This is the easiest place to get wrong: every passage that assumes the piece on `to` belongs to `us`
  needs a review.
- `noCapture` also goes to 0 on a reveal. It should be renamed `quiet`.
- `ownQuiet[2]` goes into `Position` and `StateInfo`. After each move:

```
ownQuiet[us] = quiet ? min(10, ownQuiet[us] + 1) : 0
for each side c: if darkCount[c] == 0 then ownQuiet[c] = 0     // also when the enemy's last face-down piece was captured
```

### Keys
- Repetition does **not** look at the counters, so `keyHist` keeps a key of the board, the side to move and the pool only.
- The transposition table needs them: the same board is worth different things with a counter of 9 and of 0. Use a separate table key,
  `ttKey = key ^ zOwn[0][n0] ^ zOwn[1][n1]`. If the hit rate drops too much, merge the small values (0–4) into one group.

## 3. Move generation and legality

### Generation (`gen`)
- Valid targets: empty squares, all enemy pieces **including the king**, and **all face-down pieces**, own ones too. Only own face-up pieces block.
- `gen_captures` includes captures of own-side face-down pieces.
- Kings facing on an open file: king takes king is a move.

### Four notions to keep apart
The jieqi engine uses one function, `legal()`, for all of them. Here there are four:

| Notion | Used for |
|---|---|
| Follows the piece's movement | Legal moves, the no-moves ending |
| Safe | The exemption from the 10-move limit, pruning |
| In check | Extensions, evasions, perpetual check |
| New threat | Perpetual check, the condition that switches chases off |

`legal()` computes exactly **safe**: the mover blocks its target square and the revealed piece is not considered. Its shortcut relies on
`checkHist.back()` meaning "in check now", so that array must stay separate from the "new threat" array of section 5.

### The 10-move limit

```
moves(p) = moves that follow the piece's movement
if ownQuiet[us] == 10 and moves(p) has a safe capture or reveal:
    moves(p) = only the captures and reveals            // unsafe ones are accepted too
```

- A side moves freely only when **every** capture and reveal is unsafe.
- It applies at every node, not just the root. It has to be computed only when the counter is 10.
- The "opponent has no moves" ending ignores this limit.

## 4. Search

### Capturing the king
A node whose side to move can capture the king returns `mate_in(ply + 1)` at once. This handles every way of leaving the king open, including revealing an
enemy piece that attacks one's own king. `mate` scores then count up to the **move that captures the king**: `mate 1` captures it now, being checkmated is
`mate -1`.

### Skipping unsafe moves
An unsafe move lets the opponent capture the king next, so it can usually be scored `mated_in(ply + 2)` without a search. It must **not** be skipped when:

1. it captures the enemy king;
2. it ends the game at once: the 80th quiet move (draw), or the third occurrence of a position (a draw, a win because the opponent gave perpetual check or
   chase, or a loss);
3. it leaves the opponent without moves (impossible when the opponent can capture the king, so it can be ignored in practice).

Case 2 is the subtle one: on the 80th quiet move, a "suicidal" move is a draw.

Without a safe move the score is `mated_in(ply + 2)`, but `bestmove` must still be a legal move: the opponent may miss the capture, and the server is
waiting for a move. The jieqi engine answers `bestmove (none)`.

### Chance nodes (`child`, `child_core`)
- An outcome is a pair (colour, kind): up to 12 instead of 6. `slots[]`, `cnt[]` and every loop over `NUM_SLOTS` on `urn[us]` must cover both colours.
- Probability: `urn[c][t] / pool total`.
- The **representative piece** (`repI`, beyond the chance layer cap) is the kind whose value is closest to the mean. With a shared pool the mean is close to
  0, so the "closest" piece may be an enemy soldier. A single representative hides the very large variance between "my rook" and "the enemy's rook". Try
  two representatives (one per colour, weighted by count) before keeping the old way.
- `ChanceMixTop = 1` searches the most numerous kind at full depth: early on those are own and enemy soldiers, in equal numbers. Try `ChanceMixTop = 2`.
- `ChanceFut` and the margins based on static values were tuned for jieqi, where a reveal always gains a piece. Switch them off at first and bring them back
  through SPRT.
- After revealing an enemy piece the opponent moves next as usual, but the piece on `to` can capture in that very turn.

### Captured face-down pieces
The search does not branch on the identity of a captured face-down piece: the pool stays as it is, one larger than the number of face-down pieces on the
board. This is **exact** as to the distribution: while the captured piece is unknown, each remaining face-down piece is still distributed uniformly over the
pool. Only the capturer's information advantage is ignored.

### The rest
- **Value of face-down pieces.** `piece_value` uses `urn_mean_value`. An own-side face-down piece is worth its mobility and its right to reveal, not
  its identity: the average identity is close to 0. SEE (`see_ge`, `least_attacker`) should give a captured face-down piece its own value `P_DarkValue`,
  tuned by SPSA. Capturing an own-side face-down piece gains nothing or loses by SEE, but helps when the pool favours the enemy or when the counter has to
  be reset.
- **Null move.** Forbid it when `ownQuiet[us] >= 9` or in check. A side forced to capture or reveal may be in a position where every move hurts.
- **qsearch.** When the side is bound (`ownQuiet == 10`), standing still is not an option, so the static score must not serve as a lower bound.
- **`rule40`**: the 80 counter is now rarely reached, since reveals reset it too. Its effect moves mostly to endgames with everything revealed.
- **`has_major`**: used for the null move; count revealed advisors and elephants too, since they roam the board.
- **`gives_check`** returns `false` for face-down pieces because their kind is unknown. That can stay, but discovered checks by a face-down mover are
  missed as well. The check history in `do_move` must be recomputed after the reveal.

## 5. Repetition and chase

`repetition_status` decides at the first repetition inside the tree. That works for this variant too: occurrences 2 and 3 of a position are always
made by the same side. What has to change:

```
newThreat[j] = the side to move in position j is in check AND its king was not capturable before the move into j
1. exactly one side creates a new king threat with every move of the loop  → that side loses
2. no new king threat in the loop and exactly one side chases              → that side loses
3. otherwise: the side that just moved loses if it has face-down pieces, else draw
```

- `checkHist` serves today both as "in check" and for the repetition rule. Split it into two arrays.
- At the root the server judges the loop from **occurrence 2 to occurrence 3**, not from occurrence 1. A root move that really makes occurrence 3 must be judged
  the way the server does.
- A FEN anchored at the last capture or reveal, plus the quiet moves after it, is enough history. From a FEN without moves the engine cannot know about earlier
  occurrences.
- `chase_verdict` and the functions `pins`, `safe_capture`, `chase_targets` can be reused. `rules_reference.py` has a readable version of the same
  definition. Its `threats` function agrees with the server's rule code on 20,000 boards, some with more pieces than a real game can have.

## 6. FEN, moves, UCI

```
<board> <w|b> <pool> <quiet moves> <move number> <Red counter> <Black counter>
xxxxkxxxx/9/1x5x1/x1x1x1x1x/9/9/X1X1X1X1X/1X5X1/9/XXXXKXXXX w R2A2C2P5N2B2r2a2c2p5n2b2 0 1 0 0
```

- `set_fen`: drop the limit of 16 pieces; pool total ≥ face-down pieces on the board; for each kind and colour, board plus pool no more than at the
  start; counters 0–10, and 0 for a side without face-down pieces. Still require exactly one king per side in its palace. **Accept** positions with facing
  kings and positions where the side that just moved left its king open.
- `apply_token` tells the revealed from the captured piece by case. That is wrong here: `a0a1r` is Red revealing a Black rook. Read by **position**:

| Mover | Target | Letters | Meaning |
|---|---|---|---|
| face down | empty or face up | 1 | revealed piece |
| face down | face down | 2 | revealed piece, captured piece |
| face down | face down | 1 | revealed piece; captured piece not seen |
| face up | face down | 1 | captured piece |
| face up | face down | 0 | captured piece not seen |

- `bestmove` stays at 4 characters; the PV stops after a reveal.
- `perft` does not expand reveals, so engines cannot be compared by it. Add a mode where "each face-down piece is its square's role":
  **50 / 2,488 / 119,436**.

## 7. Referee and tests

- `tools/native/{rules,repetition,chase}.cpp` and `tools/jieqi/{native,setup}.py`: change as above, written independently of `src/`. The C interface needs the two
  counters, the colour of a revealed piece and the reason for the ending.
- `tools/match.py`: the referee must allow moves that lose the king; each engine gets the record from its own point of view.
- `tests/invalid_input.py`: 7 fields, a pool that is too small, bad counters, letters read by position.
- Cases worth adding for the engine itself: the 80th quiet move leaves the king open (draw); exactly one safe capture or reveal with the counter at 10; capturing
  the enemy's last face-down piece while its counter is 10; a side with 20 or more pieces; `go` when checkmated still returns a legal move.
- `tests/searchtest.cpp`: a move that reveals something is worth the mean over its outcomes, each made on the board and searched by itself; mates of up to three plies hold whatever is revealed.
