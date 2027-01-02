# The engine

How the engine deals with what is particular to mixed jieqi. The rules are in [`rules.md`](rules.md); the search, the network and the training are described in
the [README](../README.md).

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
| Pieces per side | At most 16 | At most 31 |
| FEN | 5 fields | 7 fields |

With a shared pool a reveal is not "one more piece for me": at the start the revealed piece is equally likely to be one's own or the enemy's.

## 1. Position

- **One pool for both sides**: `urn[c][slot]` counts the pieces of **colour c** still in the pool, `urnTotal` all of them. `urnMean` is their mean value as Red
  sees it: red pieces count for, black ones against.
- A revealed piece goes to the side of its colour, which may be the opponent of the mover. A side can own up to 31 pieces.
- **Counters**: `quiet` goes to 0 on a capture or a reveal. `ownQuiet[c]` is the counter of the 10-move limit: it stops at 10 and is 0 for a side without
  face-down pieces, also when the enemy captured its last one.
- **Keys**: a repetition compares the board, the side to move and the pool, not the counters (`keyHist`). The transposition table adds the two own counters
  (`tt_key`), because the same board is worth different things with a counter of 9 and of 0.

## 2. Moves and kings

Four notions of a move or a check are kept apart:

| Notion | In `Position` | Used for |
|---|---|---|
| Follows the piece's movement | `gen_moves`, `has_move` | The `stalemate` ending |
| Accepted by the rules | `gen_legal` | The 10-move limit |
| Safe: the own king cannot be taken after it, before the reveal | `safe` | The exemption from the 10-move limit, pruning |
| In check; a **new** threat to the king | `checkHist`; `threatHist` | Extensions and evasions; perpetual check |

- Targets are empty squares, all enemy pieces **including the king**, and **all face-down pieces**, own ones too. Only own face-up pieces block. With the
  kings facing on an open file, king takes king is a move.
- **The 10-move limit**: with the counter at 10 and a safe capture or reveal available (`bound`), only captures and reveals are accepted, unsafe ones too. A
  side whose captures and reveals are all unsafe moves freely. The limit applies at every node, and does not matter for the "no moves" ending.
- `gives_check` returns `false` for a face-down mover, whose kind is unknown; `do_move` works out the check after the reveal.
- **Perft** counts with every face-down piece as the piece of its start square: **50 / 2,488 / 119,436** from the start. Taking a king ends a path and the
  counters are ignored.

## 3. Search

- **Capturing the king.** A move that takes the king is worth `mate_in(ply + 1)`, without a search. `mate` scores count up to the **move that captures the
  king**: `mate 1` captures it now, being checkmated is `mate -1`.
- **Unsafe moves** are `mated_in(ply + 2)` without a search: the king is taken next. The exceptions are a move that takes the enemy king, and one that may end
  the game at once (`may_end_game`): the 80th quiet move, or a repetition. On the 80th quiet move a "suicidal" move is a draw.
- Without a safe move, `bestmove` is still a legal move: the opponent may miss the capture.
- **Chance nodes.** An outcome is a pair (colour, kind), up to 12 of them, with probability `urn[c][slot] / urnTotal`. Where a reveal is not expanded, one
  representative identity is played: the one whose value is closest to the mean of the pool, an enemy piece counting against the mover.
- **Captured face-down pieces.** The search does not branch on their identity: the pool stays as it is, one larger than the number of face-down pieces on the
  board. This is **exact** as to the distribution: each remaining face-down piece is still distributed uniformly over the pool. Only the capturer's
  information advantage is ignored.
- **Value of a face-down piece** in move ordering, quiescence and SEE: the option `DarkValue`, not the mean identity, which is close to 0. Taking one's own
  face-down piece costs that much.
- **Having to capture or reveal can hurt**: a side whose counter is 9 or 10 makes no null move, and one bound by the 10-move limit gets no reverse futility
  cut. In quiescence it may stand pat all the same; `QsBoundPly` (0 by default) is the number of quiescence plies at which it searches all its captures and
  reveals instead.
- `has_major`, a condition of the null move, counts every piece but kings and revealed soldiers: revealed advisors and elephants roam the board.
- `ChanceFut`, a fail-low from static values, is off: it was tuned for jieqi, where a reveal always gains a piece.

## 4. Repetition and chase

- Inside the tree the first repetition decides: the loop from the last occurrence is judged as if this were the third one. The same side makes every
  occurrence of a position. The verdict on a real third occurrence uses the loop from the second.
- In this order: exactly one side made a new threat to the king with every move, and it loses; no such threat in the loop and exactly one side chases, and it
  loses (`ChaseRule`); otherwise the side that just moved loses if it has face-down pieces, else it is a draw.
- A threat to the king is **new** when the king is in check and could not be taken before the last move.
- A FEN from the last capture or reveal, plus the quiet moves after it, is enough history. From a FEN without moves the engine cannot know about earlier
  occurrences.

## 5. FEN and UCI

```
<board> <w|b> <pool> <quiet moves> <move number> <Red counter> <Black counter>
xxxxkxxxx/9/1x5x1/x1x1x1x1x/9/9/X1X1X1X1X/1X5X1/9/XXXXKXXXX w R2A2C2P5N2B2r2a2c2p5n2b2 0 1 0 0
```

- The pool total is at least the number of face-down pieces. For each kind and colour, board plus pool is no more than at the start. The counters are 0 to
  10, and 0 for a side without face-down pieces. Each side has exactly one king, in its palace. Positions with facing kings, or whose last mover left its king
  open, are accepted.
- The letters of a move are read by **position**, not by case: `a0a1r` may be Red revealing a Black rook.

| Mover | Target | Letters | Meaning |
|---|---|---|---|
| face down | empty or face up | 1 | revealed piece |
| face down | face down | 2 | revealed piece, captured piece |
| face down | face down | 1 | revealed piece; captured piece not seen |
| face up | face down | 1 | captured piece |
| face up | face down | 0 | captured piece not seen |

- `bestmove` has 4 characters, without letters.

## 6. Network

The inputs, the training records and the self-play are described in [`network.md`](network.md).
