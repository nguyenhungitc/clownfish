#!/usr/bin/env python3
"""Executable rules of mixed jieqi.

This is a specification, not engine code: written to be read, not to be fast. The C++ referee and the engine must agree
with it. `python3 rules_reference.py [folder ...]` runs test_cases.json and sample_games.jsonl in each folder (default:
the folder of this file); add `--perft` to count moves from the start position.

Board: 90 squares, sq = rank * 9 + file, rank 0 on Red's side, "." is empty. Uppercase = Red, lowercase = Black,
X/x = face-down piece.
"""
import json
import os
import sys

FILES, RANKS, SIZE = 9, 10, 90
QUIET_LIMIT, OWN_QUIET_LIMIT = 80, 10
KINDS = "RACPNB"                        # order in the pool field
KIND_MAX = dict(zip(KINDS, (2, 2, 2, 5, 2, 2)))
START = {
    "mixed": "xxxxkxxxx/9/1x5x1/x1x1x1x1x/9/9/X1X1X1X1X/1X5X1/9/XXXXKXXXX w R2A2C2P5N2B2r2a2c2p5n2b2 0 1 0 0",
}
ORTHO = ((1, 0), (-1, 0), (0, 1), (0, -1))
DIAG = ((1, 1), (1, -1), (-1, 1), (-1, -1))
HORSE = ((1, 2), (2, 1), (2, -1), (1, -2), (-1, -2), (-2, -1), (-2, 1), (-1, 2))
ORIGIN = {0: "R", 1: "N", 2: "B", 3: "A", 4: "K", 5: "A", 6: "B", 7: "N", 8: "R",
          19: "C", 25: "C", 27: "P", 29: "P", 31: "P", 33: "P", 35: "P"}


def sq_of(name):
    return int(name[1]) * FILES + ord(name[0]) - 97


def name_of(sq):
    return chr(97 + sq % FILES) + str(sq // FILES)


def is_dark(c):
    return c in "Xx"


def is_red(c):
    return c.isupper()


def origin_role(sq, red):
    """Role of a start square (Black is point-symmetric), None if it is not a start square."""
    return ORIGIN.get(sq if red else SIZE - 1 - sq)


def on_board(f, r):
    return 0 <= f < FILES and 0 <= r < RANKS


def home_palace(f, r, red):
    return 3 <= f <= 5 and (r <= 2 if red else r >= 7)


def own_half(r, red):
    return r <= 4 if red else r >= 5


def between(cells, a, b):
    """Number of pieces between two aligned squares, -1 if they are not aligned."""
    df, dr = b % FILES - a % FILES, b // FILES - a // FILES
    if (df and dr) or a == b:
        return -1
    step = (df > 0) - (df < 0) + FILES * ((dr > 0) - (dr < 0))
    return sum(cells[s] != "." for s in range(a + step, b, step))


def horse_leg(sq, df, dr):
    return sq + ((df > 0) - (df < 0) if abs(df) == 2 else FILES * ((dr > 0) - (dr < 0)))


def targets(cells, frm):
    """Squares the piece on `frm` reaches, own face-up pieces not yet excluded."""
    c = cells[frm]
    red, dark = is_red(c), is_dark(c)
    kind = origin_role(frm, red) if dark else c.upper()
    f, r = frm % FILES, frm // FILES
    out = []
    if kind == "K":
        for df, dr in ORTHO:
            nf, nr = f + df, r + dr
            if on_board(nf, nr) and home_palace(nf, nr, red):
                out.append(nr * FILES + nf)
        enemy = cells.find("k" if red else "K")            # facing kings
        if enemy >= 0 and enemy % FILES == f and between(cells, frm, enemy) == 0 and enemy not in out:
            out.append(enemy)
    elif kind == "A":
        for df, dr in DIAG:
            nf, nr = f + df, r + dr
            if on_board(nf, nr) and (not dark or home_palace(nf, nr, red)):
                out.append(nr * FILES + nf)
    elif kind == "B":
        for df, dr in DIAG:
            nf, nr = f + 2 * df, r + 2 * dr
            if on_board(nf, nr) and (not dark or own_half(nr, red)) and cells[frm + df + FILES * dr] == ".":
                out.append(nr * FILES + nf)
    elif kind == "N":
        for df, dr in HORSE:
            nf, nr = f + df, r + dr
            if on_board(nf, nr) and cells[horse_leg(frm, df, dr)] == ".":
                out.append(nr * FILES + nf)
    elif kind in "RC":
        for df, dr in ORTHO:
            nf, nr, screens = f + df, r + dr, 0
            while on_board(nf, nr):
                t = nr * FILES + nf
                if cells[t] == ".":
                    if screens == 0:
                        out.append(t)
                else:
                    if screens == (1 if kind == "C" else 0):
                        out.append(t)
                    screens += 1
                    if screens > 1 or kind == "R":
                        break
                nf, nr = nf + df, nr + dr
    elif kind == "P":
        steps = [(0, 1 if red else -1)] + ([] if own_half(r, red) else [(1, 0), (-1, 0)])
        for df, dr in steps:
            if on_board(f + df, r + dr):
                out.append((r + dr) * FILES + f + df)
    return out


def pseudo_moves(cells, red):
    """All moves by piece movement. Only own FACE-UP pieces block the target; own face-down pieces can be taken."""
    out = []
    for frm in range(SIZE):
        if cells[frm] == "." or is_red(cells[frm]) != red:
            continue
        for to in targets(cells, frm):
            c = cells[to]
            if c == "." or is_dark(c) or is_red(c) != red:
                out.append((frm, to))
    return out


def attacked_king(cells, red):
    """Can the opponent take side `red`'s king? False when the king is gone."""
    king = cells.find("K" if red else "k")
    return king >= 0 and any(is_red(cells[s]) != red and king in targets(cells, s)
                             for s in range(SIZE) if cells[s] != ".")


def moved(cells, frm, to, piece=None):
    b = list(cells)
    b[to], b[frm] = piece or b[frm], "."
    return "".join(b)


def keeps_king(cells, move, red):
    """Safe move: after the move, before the reveal (the mover blocks its target), the own king cannot be taken.

    A face-down mover stays an X on its target; it belongs to the mover, so it only blocks and never attacks.
    """
    return not attacked_king(moved(cells, *move), red)


# --- Perpetual chase ---------------------------------------------------------------------------------------------------------
def chase_board(cells):
    """Face-down pieces become their square's role."""
    out = []
    for sq, c in enumerate(cells):
        if is_dark(c):
            role = origin_role(sq, c == "X")
            c = role if c == "X" else role.lower()
        out.append(c)
    return out


def reaches(b, frm, to):
    red = is_red(b[frm])
    df, dr = to % FILES - frm % FILES, to // FILES - frm // FILES
    f, r, af, ar = to % FILES, to // FILES, abs(df), abs(dr)
    k = b[frm].upper()
    if k == "K":
        return af + ar == 1 and home_palace(f, r, red)      # facing kings are handled in king_exposed
    if k == "R":
        return between(b, frm, to) == 0
    if k == "C":
        return between(b, frm, to) == 1
    if k == "N":
        return af * ar == 2 and b[horse_leg(frm, df, dr)] == "."
    if k == "B":                                                 # here face-down A and B roam the board too
        return af == 2 and ar == 2 and b[(frm + to) // 2] == "."
    if k == "A":
        return af == 1 and ar == 1
    if k == "P":
        return (df == 0 and dr == (1 if red else -1)) or (dr == 0 and af == 1 and not own_half(frm // FILES, red))
    return False


def find(b, c):
    return b.index(c) if c in b else -1


def king_exposed(b, red):
    king = find(b, "K" if red else "k")
    if king < 0:
        return False
    for s in range(SIZE):
        if b[s] == "." or is_red(b[s]) == red:
            continue
        if b[s].upper() == "K":
            if between(b, s, king) == 0:
                return True
        elif reaches(b, s, king):
            return True
    return False


def can_capture(b, frm, to):
    if not reaches(b, frm, to):
        return False
    c = list(b)
    c[to], c[frm] = c[frm], "."
    return not king_exposed(c, is_red(b[frm]))


def pins(b, red):
    """(pinned squares, pinning squares). Files and ranks both count, facing kings included."""
    king = find(b, "K" if red else "k")
    pinned, pinners = set(), set()
    if king < 0:
        return pinned, pinners
    lines, snipers = [], set()
    for s in range(SIZE):
        if b[s] == "." or is_red(b[s]) == red:
            continue
        k = b[s].upper()
        df, dr = king % FILES - s % FILES, king // FILES - s // FILES
        if k in "RCK" and (df == 0 or dr == 0):
            step = (df > 0) - (df < 0) + FILES * ((dr > 0) - (dr < 0))
            path = list(range(s + step, king, step))
        elif k == "N" and abs(df * dr) == 2:
            path = [horse_leg(s, df, dr)]
        elif k == "B" and abs(df) == 2 and abs(dr) == 2:
            path = [(s + king) // 2]
        else:
            continue
        lines.append((s, k == "C", path))
        if k != "C":
            snipers.add(s)
    for s, cannon, path in lines:
        screens = [p for p in path if b[p] != "." and (cannon or p not in snipers)]
        if len(screens) == (2 if cannon else 1):
            for p in screens:
                pinned.add(p)
                if is_red(b[p]) == red:
                    pinners.add(s)
    return pinned, pinners


def threats(cells, red):
    """Squares of enemy pieces that side `red` threatens in the sense of the chase rule."""
    b = chase_board(cells)
    pinned, pinners = pins(b, red)

    def threat(frm, to):
        a, v = b[frm].upper(), b[to].upper()
        if a in "KP":
            return False
        if frm in pinned:
            if to not in pinners:
                return False
        elif v == "P" and own_half(to // FILES, not red):
            return False
        if not can_capture(b, frm, to):
            return False
        if (a in "NC" and v == "R") or (a in "AB" and v in "RNC"):
            return True
        c = list(b)
        c[to], c[frm] = c[frm], "."
        if any(s != to and c[s] != "." and is_red(c[s]) != red and can_capture(c, s, to) for s in range(SIZE)):
            return False
        return a != v or not can_capture(b, to, frm)

    return {to for to in range(SIZE)
            if b[to] != "." and is_red(b[to]) != red and b[to].upper() != "K"
            and any(b[s] != "." and is_red(b[s]) == red and threat(s, to) for s in range(SIZE))}


def judge_chase(boards, moves, red_first):
    """(Red offends, Black offends). boards has one more item than moves. Pieces are named by their square at loop start."""
    ids, chased = list(range(SIZE)), {True: None, False: None}
    for i, (frm, to) in enumerate(moves):
        red = red_first == (i % 2 == 0)
        before = {ids[s] for s in threats(boards[i], red)}
        ids[to] = ids[frm]
        fresh = {ids[s] for s in threats(boards[i + 1], red)} - before
        chased[red] = fresh if chased[red] is None else chased[red] & fresh
    return bool(chased[True]), bool(chased[False])


# --- Game -----------------------------------------------------------------------------------------------------------
def parse_board(text):
    cells = ["."] * SIZE
    rows = text.split("/")
    assert len(rows) == RANKS, text
    for i, row in enumerate(rows):
        f = 0
        for ch in row:
            if ch.isdigit():
                f += int(ch)
            else:
                cells[(RANKS - 1 - i) * FILES + f] = ch
                f += 1
        assert f == FILES, text
    return "".join(cells)


def write_board(cells):
    rows = []
    for r in range(RANKS - 1, -1, -1):
        row, empty = "", 0
        for c in cells[r * FILES:(r + 1) * FILES]:
            if c == ".":
                empty += 1
                continue
            row += (str(empty) if empty else "") + c
            empty = 0
        rows.append(row + (str(empty) if empty else ""))
    return "/".join(rows)


def parse_pool(text):
    pool, i = {}, 0
    while text != "-" and i < len(text):
        pool[text[i]] = int(text[i + 1])
        i += 2
    return pool


def write_pool(pool):
    order = KINDS + KINDS.lower()
    return "".join(c + str(pool[c]) for c in order if pool.get(c, 0) > 0) or "-"


class Game:
    """A game as the referee holds it: the true pool. fen None is the start position."""

    def __init__(self, variant, fen=None):
        fields = (fen or START[variant]).split()
        self.variant = variant
        self.cells = parse_board(fields[0])
        self.red = fields[1] == "w"
        self.pool = parse_pool(fields[2])
        self.start_pool = dict(self.pool)
        self.quiet = int(fields[3])
        self.ply0 = (int(fields[4]) - 1) * 2 + (0 if self.red else 1)
        self.own_quiet = [int(fields[5]), int(fields[6])]
        self.outcome = None                 # (winner 1/2 or None, reason)
        self.moves, self.known = [], []     # known: (Red moved?, revealed letter, captured dark letter)
        self.keys, self.checks = [(self.cells, self.red)], []

    def fen(self, viewer="all"):
        """viewer: "all" (referee), 1, 2 or None (spectator). The pool holds every piece that viewer has not seen."""
        pool = dict(self.pool)
        if viewer != "all":
            for red, _, captured in self.known:
                if captured and (viewer is None or (viewer == 1) != red):
                    pool[captured] = pool.get(captured, 0) + 1
        f = [write_board(self.cells), "w" if self.red else "b", write_pool(pool), str(self.quiet),
             str((self.ply0 + len(self.moves)) // 2 + 1), str(self.own_quiet[0]), str(self.own_quiet[1])]
        return " ".join(f)

    def move_for(self, i, viewer):
        red, _, captured = self.known[i]
        if captured and (viewer is None or (viewer == 1) != red):
            return self.moves[i][:-1]
        return self.moves[i]

    def progresses(self, move):
        return is_dark(self.cells[move[0]]) or self.cells[move[1]] != "."

    def must_progress(self, moves):
        return (self.own_quiet[0 if self.red else 1] >= OWN_QUIET_LIMIT
                and any(self.progresses(m) and keeps_king(self.cells, m, self.red) for m in moves))

    def legal_moves(self):
        if self.outcome:
            return []
        moves = pseudo_moves(self.cells, self.red)
        return [m for m in moves if self.progresses(m)] if self.must_progress(moves) else moves

    def play(self, text):
        """Play a move with all its letters. False if refused (the game is unchanged)."""
        if self.outcome or not 4 <= len(text) <= 6:
            return False
        move = sq_of(text[:2]), sq_of(text[2:4])
        if move not in self.legal_moves():
            return False
        frm, to = move
        piece, target, letters = self.cells[frm], self.cells[to], text[4:]
        if len(letters) != is_dark(piece) + is_dark(target):
            return False
        pool = dict(self.pool)
        for c in letters:                                   # each letter is one draw without replacement
            if pool.get(c, 0) < 1:
                return False
            pool[c] -= 1
        revealed = letters[0] if is_dark(piece) else ""      # read by POSITION, not by case
        captured = letters[-1] if is_dark(target) else ""

        mover = 0 if self.red else 1
        standing = attacked_king(self.cells, not self.red)
        self.cells, self.pool = moved(self.cells, frm, to, revealed or piece), pool
        quiet = target == "." and not revealed
        self.quiet = self.quiet + 1 if quiet else 0
        self.own_quiet[mover] = min(OWN_QUIET_LIMIT, self.own_quiet[mover] + 1) if quiet else 0
        for side, x in enumerate("Xx"):
            if x not in self.cells:
                self.own_quiet[side] = 0
        self.red = not self.red
        self.moves.append(text)
        self.known.append((mover == 0, revealed, captured))
        self.checks.append(attacked_king(self.cells, self.red) and not standing)
        self.keys.append((self.cells, self.red))
        self.outcome = self.adjudicate(mover, captured or target)
        return True

    def adjudicate(self, mover, taken):
        me = mover + 1
        if taken in "Kk":
            return me, "king-captured"
        if not pseudo_moves(self.cells, self.red):
            return me, "stalemate"
        if self.keys.count(self.keys[-1]) >= 3:
            return self.repetition(mover)
        if self.quiet >= QUIET_LIMIT:
            return None, "move-limit"
        return None

    def repetition(self, mover):
        me, other = mover + 1, 2 - mover
        start = max(i for i in range(len(self.keys) - 1) if self.keys[i] == self.keys[-1])
        loop = self.checks[start:]
        mine, theirs = all(loop[::-1][0::2]), all(loop[::-1][1::2])
        if mine != theirs:
            return (other if mine else me), "perpetual-check"
        if not any(loop):
            boards = [k[0] for k in self.keys[start:]]
            moves = [(sq_of(m[:2]), sq_of(m[2:4])) for m in self.moves[start:]]
            red, black = judge_chase(boards, moves, self.keys[start][1])
            if red != black:
                return (2 if red else 1), "perpetual-chase"
        if ("X" if mover == 0 else "x") in self.cells:
            return other, "repetition-loss"
        return None, "repetition"


# --- Running the test cases ---------------------------------------------------------------------------------------------
def run_case(case):
    """None if the case passes, otherwise what went wrong. README.md describes the fields of a case."""
    kind = case.get("kind", "line")
    if kind == "threats":
        got = sorted(map(name_of, threats(parse_board(case["board"]), case["side"] == "w")))
        return None if got == case["threats"] else f"threats {got}"
    g = Game(case["variant"], case.get("fen"))
    moves = case["moves"].split() * case.get("times", 1)
    for i, m in enumerate(moves):
        last = i == len(moves) - 1
        if g.outcome:
            return f"game over before move {i + 1} ({m}): {g.outcome}"
        ok = g.play(m)
        if last and case.get("rejected"):
            return "the last move must be refused" if ok else None
        if not ok:
            return f"move {i + 1} ({m}) refused"
    want = case.get("outcome")
    if (list(g.outcome) if g.outcome else None) != want:
        return f"outcome {g.outcome}, expected {want}"
    for key, got in (("fen_after", g.fen()), ("fen_red", g.fen(1)), ("fen_black", g.fen(2)),
                     ("legal", len(g.legal_moves())), ("own_quiet", g.own_quiet), ("quiet", g.quiet),
                     ("check", attacked_king(g.cells, g.red)),
                     ("mover_exposed", attacked_king(g.cells, not g.red))):
        if key in case and case[key] != got:
            return f"{key}: {got}, expected {case[key]}"
    return None


def run_game(rec):
    """Sample game: replay it, comparing the legal move count before each move, the outcome and the final FENs."""
    g = Game(rec["variant"], rec.get("start"))
    for i, m in enumerate(rec["moves"].split()):
        n = len(g.legal_moves())
        if n != rec["legal"][i]:
            return f"move {i + 1}: {n} legal moves, expected {rec['legal'][i]} ({g.fen()})"
        if not g.play(m):
            return f"move {i + 1} ({m}) refused ({g.fen()})"
    if (list(g.outcome) if g.outcome else None) != rec["outcome"]:
        return f"outcome {g.outcome}, expected {rec['outcome']}"
    got = [g.fen(), g.fen(1), g.fen(2), g.fen(None)]
    return None if got == rec["final"] else f"final FENs {got}"


def perft(cells, red, depth):
    """Count paths when every face-down piece is its square's role. Taking a king ends a path. Counters are ignored."""
    moves = pseudo_moves(cells, red)
    if depth == 1:
        return len(moves)

    def identity(sq):
        c = cells[sq]
        if not is_dark(c):
            return c
        role = origin_role(sq, c == "X")
        return role if c == "X" else role.lower()

    n = 0
    for frm, to in moves:
        piece = identity(frm)
        if identity(to) in "Kk":
            continue
        n += perft(moved(cells, frm, to, piece), not red, depth - 1)
    return n


def main():
    args = [a for a in sys.argv[1:] if a != "--perft"]
    if "--perft" in sys.argv:
        for variant in START:
            g = Game(variant)
            print(variant, *(perft(g.cells, True, d) for d in (1, 2, 3)))
    bad = 0
    for folder in args or [os.path.dirname(os.path.abspath(__file__))]:
        with open(os.path.join(folder, "test_cases.json"), encoding="utf-8") as f:
            work = [(c["name"], run_case, c) for c in json.load(f)]
        with open(os.path.join(folder, "sample_games.jsonl"), encoding="utf-8") as f:
            work += [(f"game {i}", run_game, json.loads(line)) for i, line in enumerate(f, 1)]
        wrong = [(name, why) for name, run, x in work for why in [run(x)] if why]
        for name, why in wrong:
            print(f"FAIL {name}: {why}")
        print(f"{folder}: {len(work)} items, {len(wrong)} failed")
        bad += len(wrong)
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
