# Network and training for mixed jieqi

A jieqi network is **not usable** for this variant: the pool features keep their layout but change
their meaning, and a face-down piece is worth something quite different. It may serve as a starting point for training, since the face-up part is still roughly
right; this has not been measured. The files have their own first bytes (`CLOWNNN1`), so the engine and the trainer refuse a jieqi network as it is.

## Inputs (`src/hnn/hnnue.*`)

| Part | Today | Mixed jieqi |
|---|---|---|
| Piece × square | 16 kinds × 90, in 6 king buckets | Unchanged: the king is still face up and in its palace |
| Pool | 30 thresholds `urn[c][kind] >= j`, own first | Same layout. New meaning: pieces of colour `c` in the shared pool |
| Own counters | None | New: two counters, preferably thresholds (≥ 5, 8, 10) per side |

- On a reveal, `urn_feat` takes `us` as the owner. It must take the **colour of the revealed piece**. Likewise `np` has the revealed colour and may be an
  enemy piece.
- `f[64]` and `full[2][64]` (`hnnue.h`, `hnnue.cpp`): 32 pieces plus 30 thresholds make at most 62, and with the counters **more than 64**.
  Raise them to 96.
- A reveal changes at most: minus the face-down piece, minus the captured piece, minus one pool threshold, plus the revealed piece. `rem[2][3]` and `add[2][1]` still
  suffice if the counters are not part of the accumulator. If they are, every move also changes thresholds of both sides.
- **The stack choice** `min((pieces − 1) / 4, 7)`, plus 8 while face-down pieces remain, can stay.
- **The material scale** counts `urn · value` as if those pieces were certain. With a shared pool that is still reasonable, because it is only a
  magnitude without a sign.
- **The damping by quiet moves** has to be fitted again: the counter now also resets on reveals.

### Threat features (`threats.h`)
The table of pairs (attacker, victim) leaves out pairs of the same side and kings. Here an own-side face-down piece is a real target, so pairs "own piece → own
face-down piece" must be added. `DIMS`, `MAX_ACTIVE` (192) and `MAX_DIRTY` (256) must all be recomputed, since a side can have more than 16 pieces. The first network
should do **without** threat features.

## Training record

Implemented as proposed here: `src/selfplay.cpp` and `train/recfile.py` (format version 2, variant 1). The filter for positions "bound to capture or
reveal" is the simpler "own counter at 10". The own counters are not inputs of the network yet; the records hold them, so that this can be tested
with the same data.

The jieqi `TrainRecord` (112 bytes) lacks the two counters. The version for mixed jieqi:

| Field | Type | Notes |
|---|---|---|
| `board` | `u8[90]` | as before |
| `stm` | `u8` | |
| `pool` | `i8[2][7]` | as seen by the side to move; slot 7 is reserved, always 0 |
| `score` | `i16` | |
| `result` | `i8` | |
| `flags` | `u8` | |
| `ply`, `move` | `u16`, `u16` | |
| `quiet` | `u8` | |
| `ownQuiet` | `u8[2]` | |
| `kingHome` | `i8[2]` | reserved, always −1 |

118 bytes in total. Files should have a header with the variant and a version: today a file is just a series of records, and reading the wrong kind raises no error.

`train/records.py`: the check of `urn` against `URN_INIT` in `keep_mask` still works per colour; besides "no positions in check", the filter should also drop
positions where the king can be captured at once and positions where the side to move is bound to capture or reveal.

## Self-play (`selfplay.cpp`)

- Shuffle 30 pieces once and deal them to the 30 face-down squares. Identities fixed from the start are equivalent to
  the server drawing at reveal time.
- Each side keeps its own `view`: it sees what it captures itself, and does not see the face-down pieces the enemy captures, **including those the enemy takes on the
  enemy's own side**.
- Ask the referee for the result; do not infer it from "no moves".
- Uniformly random games end after 25 moves on average, always by king capture. The random opening moves must avoid moves that lose the king, or the data fills up with
  ruined games.
- Reveals add more variance than in jieqi. SPRT needs more games; always play pairs of games with the same deal and the sides swapped, as `tools/match.py` does.

## Suggested order

1. A hand-written evaluation: material, position, mobility of face-down pieces, king safety, counters.
2. Shallow self-play with it, then training of a small network without threat features.
3. Self-play with the network, repeated until SPRT stops gaining; only then threat features and search parameter tuning.
