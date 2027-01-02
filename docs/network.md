# Network and training

The network as built: the evaluator (`src/hnn`), the records and the self-play (`src/selfplay.cpp`, `train/recfile.py`), the trainer (`train/train.py`). The
commands and the options are in the [README](../README.md#training); one generation after another is made by the scripts of
[`scripts/`](../scripts/README.md).

A network for standard jieqi does **not** fit: the pool inputs keep their layout but not their meaning, and a face-down piece is worth something quite
different. The files have their own first bytes, so the engine and the trainer refuse one.

## Inputs

Each perspective (the side to move, the opponent) sees the board from its own home rank:

| Part | Number | Notes |
|---|---|---|
| Piece × square | 16 kinds × 90 per king bucket | Own and enemy `K R N B A C P` and face-down |
| Pool | 30 thresholds `urn[c][kind] >= j` | By colour, own first |
| Threats | 91,521, optional | `--threats WT`, see below |

- **King buckets**: the king is always face up and in its palace. Four schemes with 1, 3, 2 or 6 buckets, some of them mirrored
  ([`src/hnn/hnnue.h`](../src/hnn/hnnue.h)).
- At most 62 features are active at once, not counting threats: 32 pieces and 30 thresholds.
- **A reveal** removes the threshold of the **colour of the revealed piece**, which may be the enemy's.
- **The material scale** counts `urn · value` for both colours: a magnitude without a sign.
- **The damping** towards a draw goes by the quiet moves, which a capture or a reveal starts again. The network is trained with it, so `Rule40Div` applies to
  the hand-written evaluation only.
- **The two own counters** of the 10-move limit are not inputs. The records hold them, so that this can be tried with the same data; `f[64]` would need more
  room.

### Threat features

One input per attack: an attacker on one square, a victim of either side on another, own face-down pieces included. Kings are neither, but they block and
screen. Face-down pieces move as the piece of their start square. [`src/hnn/threats.h`](../src/hnn/threats.h) gives the exact definition, `train/threats.py` is
the same for the trainer, and `clownfish_threattest` compares the incremental update with a full computation.

## Training positions

`keep_mask` in `train/records.py` drops:

- positions in check, and those whose best move captures, a face-down piece included;
- positions of a side whose own counter is at 10: it may only reveal or capture, and the network does not see that;
- mate scores and won positions, such as those where the king can be taken.

## Training record

118 bytes, in a file with a header:

| Field | Type | Notes |
|---|---|---|
| `board` | `u8[90]` | |
| `stm` | `u8` | |
| `pool` | `i8[2][7]` | The pool by colour as seen by the side to move; the last slot is reserved, 0 |
| `score` | `i16` | |
| `result` | `i8` | |
| `flags` | `u8` | 1 in check, 2 the move captures, 4 it reveals; the depth in bits 3 to 7 |
| `ply`, `move` | `u16`, `u16` | |
| `quiet` | `u8` | Plies since the last capture or reveal |
| `ownQuiet` | `u8[2]` | The own counters of Red and Black |
| `kingHome` | `i8[2]` | Reserved, −1 |

The header has the magic `JQRECORD`, the format version 2 and **variant 1**, so that files of another variant are refused. Network files begin with `CLOWNNN1`
(raw), `CLOWNNL1` or `CLOWNNZ1` (compressed by `jqnz_tool`); the threat features follow the raw network after `CLOWNTH1`.

## Self-play

- The 30 pieces are shuffled once onto the 30 face-down squares. Identities fixed from the start are equivalent to drawing at every reveal.
- Each side keeps its own view: it sees what it captures itself, on either side, and not the face-down pieces that the enemy captures.
- **Random opening moves** do not leave the king to be taken, unless every move does. Otherwise openings decide games.
- The engine's own rules end a game, not the referee: a side without a move or whose king is taken loses, a third occurrence is judged as in
  [`rules.md`](rules.md), section 6, and the 80th quiet move or `maxply` draws.
- Matches are played in pairs with the same deal and the sides swapped.
