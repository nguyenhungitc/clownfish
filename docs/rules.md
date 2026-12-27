# Rules of mixed jieqi

A jieqi variant: the 30 face-down pieces of both sides are shuffled into one shared pool, and a revealed piece belongs to the side of its colour.

In this document **a move** is one turn of one side. "As in jieqi" means the jieqi rules running on the server.

## 1. Setup

- 9 × 10 board as in xiangqi. Files `a`–`i`, ranks `0`–`9` counted from Red's side. Red moves first.
- Both kings are face up, on `e0` (Red) and `e9` (Black).
- Each side has 15 face-down pieces on the other 15 start squares, written `X` (Red) and `x` (Black).
- The **shared pool** has 30 pieces: for each colour 2 rooks, 2 horses, 2 elephants, 2 advisors, 2 cannons, 5 soldiers.

## 2. Movement

### Face-down pieces
- Belong to the side that owns the start square; only that side may move them.
- Move and capture as the piece that starts on that square. A face-down advisor stays in the palace, a face-down elephant does not cross the river.
- **Both sides may capture any face-down piece**, including those on their own side.
- After moving, the piece must be revealed on the square it reached. Revealing in place is not allowed.

### Face-up pieces
- Move as the same piece in jieqi. Revealed advisors and elephants roam the whole board; the elephant's eye still blocks.
- A soldier moves straight before the river, also sideways after it, never backwards. "Across the river" follows the soldier's true colour.
- The king stays in the palace. When the two kings face each other on an open file, the side to move may capture the enemy king with its own.

### Legal moves
- A legal move follows the piece's movement and does not go to a square holding an own **face-up** piece.
- **Moves that lose the king are allowed**: ignoring a check, breaking a pin, stepping into an attack, leaving the kings facing.
- **In check** means that an enemy piece could capture the king, facing kings included. Being in check does not restrict the moves.
- A **safe move** is one after which none of the opponent's present pieces can capture the own king, judged before the reveal. The piece that
  just moved counts as a blocker on its target square. This notion is used only by the 10-move limit (section 5).

## 3. Reveals and captures

- On a reveal the server draws one piece uniformly at random from the whole pool and removes it from the pool.
- The piece belongs to the side of the colour drawn, at once, on the square reached. Red may reveal a Black piece and the other way round.
- When a face-down piece is captured, the server also draws a piece from the pool to identify it. That piece leaves the game.
- When a face-down piece captures a face-down piece there are two draws without replacement: the revealed piece first, the captured piece second.
- All of these are legal:
  - capturing a piece and then revealing a piece of the same colour as the captured one;
  - capturing an opponent's face-down piece that turns out to be of one's own colour;
  - capturing a face-down piece on one's own side, whatever its colour turns out to be.
- Capturing a face-down piece on one's own side is a **capture** like any other: the piece leaves the game, and the counters of sections 5 and 7
  go back to 0.

## 4. Capturing the king

- The side that captures the enemy king **wins at once**, reason `king-captured`. This is checked before every other ending.
- A face-down piece that captures the king wins too, whatever colour it then reveals.
- **Checkmate does not end the game.** The mated side still makes a move, and the opponent has to capture the king to win.
- Revealing an enemy piece that attacks one's own king **does not lose at once**. It loses only if the opponent sees it and captures the king; if
  they miss it, the game goes on.

## 5. The 10-move limit

Judged per side: it applies only to a side that **still has at least one own face-down piece** on the board. The opponent's face-down pieces do not
count. So at times one side is limited and the other is not.

- Each side has its own counter, starting at 0. A side without face-down pieces moves freely and its counter is always 0.
- A reveal or a capture sets the mover's counter to 0. Any other move adds 1, up to 10. The opponent's moves have no effect, unless they capture
  the side's last face-down piece (the counter goes to 0). Capturing one's own last face-down piece does the same.
- A side may make at most **10 moves in a row** without a reveal or a capture. **The 11th must be a reveal or a capture.**
- At the 11th move, a move that neither reveals nor captures is **illegal**: the server refuses it and the player chooses another. Nobody loses for
  picking the wrong move.

The only exemption, with the counter at 10: if no reveal or capture is **safe** (section 2), the side moves freely, so that this rule never forces
anyone to give up the king. The counter stays at 10, and the duty returns as soon as a safe reveal or capture exists. The same holds in check: while
some reveal or capture keeps the king, one must be played; otherwise the side moves freely.

Capturing a face-down piece on one's own side also fulfils the duty.

This limit never leaves a side "without moves".

## 6. Repetition

### When two positions are the same
- The whole board is identical: every piece of both sides, face up and face down, on the same squares.
- The same side is to move.
- Swapping two pieces of the same kind and colour gives the same position. For face-down pieces only the side and the square count, not the identity.
- The 10-move counters and the quiet-move counter do not count.
- The occurrences need not be consecutive. The start position is occurrence 1. After every reveal or capture the count starts again, and the new
  position is occurrence 1.

### Verdict
When a position occurs for the **third time**, look at the moves from occurrence 2 to occurrence 3 (the **loop**), in this order:

1. **Perpetual check:** if exactly one side created a **new threat to capture the king** with **every move** in the loop, that side loses
   (`perpetual-check`), whoever made the last move. A new threat means that before the move that side could not capture the enemy king, and after it
   can. A king that was already capturable without either side noticing does not count.
2. **Perpetual chase:** if exactly one side commits a perpetual chase (defined below), that side loses (`perpetual-chase`), whoever made the last move.
3. **Otherwise**, also when both sides offend, look at the face-down pieces of the **side that just made occurrence 3**:
   - it still has own face-down pieces: it **loses** (`repetition-loss`), even if that was its only legal move;
   - it has none: **draw** (`repetition`), even if the opponent still has face-down pieces.

This is the principle of the 10-move limit again: a side with own face-down pieces must make progress and may not avoid revealing.

### Perpetual chase
As defined by the engine, shared with jieqi and xiangqi.

A side **commits a perpetual chase** when **every move** it makes in the loop creates a **new threat** on **the same** enemy piece.

- **New threat:** before the move the side did not threaten that piece, after it does. A piece that stands still and already threatened it does not
  count. A move that opens the way for another piece's threat does count.
- **The same piece:** the piece itself is followed as it moves. Two pieces of the same kind are different pieces.
- If **any move in the loop creates a new threat to capture a king**, by either side, chases are not considered.

Only threats on enemy pieces count, not on face-down pieces of one's own side.

A side **threatens** a piece when one of its pieces can capture it right away without leaving its own king in check, except that:

1. Kings and soldiers may chase: a capture by a king or a soldier does not count.
2. A threatened king (that is a check) or a soldier that has not crossed the river does not count.
3. If the capturing piece is pinned, the threat counts only against the very piece that pins it.
4. A **protected** piece does not count. Protected means that the capturer can be recaptured, and the recapture does not leave that side's king in check.
5. Two pieces **of the same kind** that can capture each other do not count, since that offers a trade. If the threatened piece cannot capture back, for
   example because it is pinned, the threat counts.

Exceptions to point 4: these threats **always count**, even if the threatened piece is protected:
- a horse or a cannon threatening a rook;
- an advisor or an elephant threatening a rook, a horse or a cannon.

**Face-down pieces** are treated as the piece that starts on their square, whether they threaten, are threatened or protect. For this purpose only,
face-down advisors and elephants are not confined to the palace and their half of the board.

## 7. End of the game

After each move, check in exactly this order and stop at the first that holds:

| Order | Condition | Result |
|---|---|---|
| 1 | The enemy king was just captured | The mover wins (`king-captured`) |
| 2 | The opponent has no legal move | The mover wins (`stalemate`) |
| 3 | Third occurrence of a position | Decided by section 6 |
| 4 | 80 quiet moves in a row | Draw (`move-limit`) |

- Condition 2 ignores the 10-move limit. It is very rare, because moves that lose the king are legal.
- A **quiet move** neither captures nor reveals; both sides' moves are counted together. Any capture (face up or face down, from either side) and any
  reveal sets the counter to 0.
- **There is no draw for lack of material.** With only the two kings left the players agree on a draw; otherwise the game goes on until a repetition, 80
  quiet moves, or one side lets the kings face and is captured.
- Resignation, timeout and draw offers are as in jieqi.
- The reasons `checkmate`, `self-check` and `insufficient-material` occur only in games played under older rules.

## 8. What each side knows

- Revealed pieces: both sides see them.
- A captured face-down piece: only the capturer learns what it was, as in jieqi. The same goes for a capture on one's own side: the opponent only sees
  the face-down piece disappear.
- The server keeps the true pool. **Never send the true pool to a player**: comparing it before and after a move tells which face-down piece was captured.
- The pool sent to each side must hold every piece that side **has not seen**. A player's pool can therefore be larger than the number of face-down
  pieces on the board.
- In the record sent to the capturer's opponent and to spectators, the letter of a captured face-down piece must be hidden.

## 9. Move record

`<from><to>[revealed piece][captured face-down piece]`

- Letters: `R` rook, `N` horse, `B` elephant, `A` advisor, `C` cannon, `P` soldier.
- Uppercase is Red, lowercase is Black, always by the piece's **true colour**.
- A face-down mover must carry the letter of the revealed piece. The capture of a face-down piece must carry the letter of the captured piece. A full
  record that lacks a letter is refused.
- Letters are read by **position**, not by case:
  - face-down mover: the first letter is the revealed piece, the second (if any) the captured one;
  - face-up piece capturing a face-down piece: the only letter is the captured piece.

| Record | Meaning |
|---|---|
| `e0e1` | The Red king moves, no reveal |
| `a0a1R` | Red moves the face-down piece on `a0` and reveals a Red rook |
| `a0a1r` | Red moves the face-down piece on `a0` and reveals a Black rook, which now belongs to Black |
| `b2b9nR` | The face-down piece on `b2` captures the one on `b9`: it reveals a Black horse, the captured piece is a Red rook |
| `e0d0n` | The Red king captures the face-down piece of its own side on `d0`, a Black horse |
| `a0b0Rp` | Red's face-down piece on `a0` captures the own-side one on `b0`: it reveals a Red rook, the captured piece is a Black soldier |

## 10. Position

`<board> <w|b> <pool> <quiet moves> <move number> <Red counter> <Black counter>`

- The first five fields are as in jieqi; the pool lists both colours.
- The **pool** is a series of `<letter><count>` pairs, Red before Black, each colour in the order `R A C P N B`. Kinds that are used up are left out; an
  empty pool is `-`.
- The last two fields are the counters of section 5, from 0 to 10.
- On the server the pool total always equals the number of face-down pieces on the board. In the version sent to a player it is greater or equal.
- `Position` is only for sending and comparing (board, side to move). The server rebuilds games from the record; it has no loader for a mixed jieqi
  `Position`.
- `Position` has no history, so judging repetition needs the record as well.

Start position:

```
xxxxkxxxx/9/1x5x1/x1x1x1x1x/9/9/X1X1X1X1X/1X5X1/9/XXXXKXXXX w R2A2C2P5N2B2r2a2c2p5n2b2 0 1 0 0
```

### Implementation notes
- One side can have up to 31 pieces (king, 15 face up, 15 face down). Do not limit a side to 16 pieces.
- The numbers 10 (limit), 3 (repetition) and 80 (quiet moves) are constants in both the server and the web client; change them in both.
- When a game ends by king capture, the final `Position` has only one king; code that reads boards must accept that.
- Moves that lose the king and captures of own-side face-down pieces are played like ordinary moves; the interface does not warn.
- The interface shows how many moves remain before a reveal or capture is due, once 5 are left.
- Before a move that loses by perpetual chase or by making occurrence 3, the interface warns once; playing the same move again confirms it. A move that
  loses by perpetual check is blocked by the interface, as in xiangqi and jieqi. The server does not block these moves; it applies section 6.
- Replaying a stored game skips the 10-move limit, so that games played before the rule existed can still be viewed. Every move legal under the old
  rules is legal under these.

### Test cases

Cases 1–7 and 23–25 start from the start position.

| # | Moves | Expected result |
|---|---|---|
| 1 | `d0e1r e1e0` | The game goes on after the first move, Red is in check; if Black captures the king it wins, `king-captured` |
| 2 | `d0e1p` | The game goes on, Red is in check |
| 3 | `d0e1c` | The game goes on, Red is not in check |
| 4 | `b2e2r` | The game goes on, Red is in check |
| 5 | `e3e4C` | The game goes on, Black is in check |
| 6 | `a0a1` | Refused, the letter of the revealed piece is missing |
| 7 | `e0e1 e9e8 e1e0 e8e9 e0e1 e9e8 e1e0 e8e9` | Third occurrence of the start position, Black loses |
| 8 | Red's counter is 9, Red neither reveals nor captures | Legal, the counter becomes 10 |
| 9 | Red's counter is 10, a safe reveal exists, Red neither reveals nor captures | Refused |
| 10 | As 9, but Red is in check | Refused: a reveal that keeps the king exists, so one must be played |
| 11 | Only the two kings are left, nobody offers a draw | The game goes on |
| 12 | Face-down pieces remain; a Red rook chases an unprotected face-up Black horse with every move; Black makes occurrence 3 | Red loses, `perpetual-chase` |
| 13 | As 12, but the Black horse is always protected and Black still has face-down pieces | Black loses, `repetition-loss` |
| 14 | As 12, but a Red horse chases a protected Black rook | Red loses, `perpetual-chase` |
| 15 | As 12, but the chaser is a Red soldier and Black still has face-down pieces | Black loses, `repetition-loss` |
| 16 | As 12, but one move in the loop is a check and Black still has face-down pieces | Black loses, `repetition-loss` |
| 17 | No face-down pieces, no perpetual check or chase, third occurrence | Draw, `repetition` |
| 18 | A reveal without a capture when the quiet counter is 50 | The counter goes to 0 |
| 19 | Red has no face-down pieces, Black has; Red makes more than 10 moves in a row without a reveal or capture | Legal, Red's counter stays 0 |
| 20 | As 19, but Black's counter is 10, Black has a safe reveal and plays a move that neither reveals nor captures | Refused |
| 21 | Black's counter is 7, Red captures Black's last face-down piece | Black's counter goes to 0, Black is no longer limited |
| 22 | As 13, but Black has no face-down pieces and Red has | Draw, `repetition` |
| 23 | `e3e4C a6a5p e4e9` | Black may ignore the check; Red captures the king and wins, `king-captured` |
| 24 | `e0d0P` | Legal, Red captures an own-side face-down piece; the pool loses a Red soldier |
| 25 | `a0b0Rp` | Legal, the pool loses a Red rook and a Black soldier |
| 26 | Red moves to a square with an own face-up piece | Refused |
| 27 | The kings face on an open file, Red to move, the Red king captures the Black king | Red wins, `king-captured` |
| 28 | Red's counter is 10, in check or not, every reveal or capture is unsafe, Red neither reveals nor captures | Legal, the counter stays 10 |
| 29 | Red's counter is 10, Red captures an own-side face-down piece and has others left | Legal, Red's counter and the quiet counter go to 0 |
| 30 | Black is checkmated (no safe move) | The game goes on, Black may still move |
| 31 | The Black king already stands in a Red rook's line, both sides shuffle other pieces, Black makes occurrence 3, both have face-down pieces | Black loses, `repetition-loss`; Red is not giving perpetual check |
| 32 | As 31, but neither side has face-down pieces | Draw, `repetition` |
| 33 | A Red rook checks with every move, the Black king runs back and forth and makes occurrence 3 with face-down pieces left | Red loses, `perpetual-check` |
| 34 | As 12, but the Black king already stands in the line of a motionless Red rook | Red loses, `perpetual-chase` |
