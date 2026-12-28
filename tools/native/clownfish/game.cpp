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

#include "clownfish/referee.hpp"

#include <algorithm>
#include <charconv>
#include <optional>
#include <stdexcept>

namespace clownfish {
namespace {
constexpr std::array<int, 6> INVENTORY = {2, 2, 2, 5, 2, 2};  // per colour: R A C P N B, the order of the pool field
constexpr std::string_view POOL_LETTERS = "RACPNB";

std::size_t pool_slot(Kind kind) { return static_cast<std::size_t>(kind) - static_cast<std::size_t>(Kind::Rook); }
bool in_pool(Piece p) { return !p.empty() && !p.dark() && p.kind != Kind::King; }
Piece at(const Board& b, int s) { return b[static_cast<std::size_t>(s)]; }

[[noreturn]] void bad(const char* why) { throw std::invalid_argument(why); }

std::vector<std::string_view> split(std::string_view text, char separator) {
    std::vector<std::string_view> parts;
    while (true) {
        const auto end = text.find(separator);
        parts.push_back(text.substr(0, end));
        if (end == std::string_view::npos) return parts;
        text.remove_prefix(end + 1);
    }
}

int number(std::string_view text, int low, int high, const char* why) {
    int value = 0;
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
    if (error != std::errc() || text[0] == '-' || end != text.data() + text.size() || value < low || value > high) bad(why);
    return value;
}

Board read_board(std::string_view text) {
    const auto rows = split(text, '/');
    if (rows.size() != 10) bad("the board needs 10 ranks");
    Board board{};
    std::array<int, 2> kings{};
    for (std::size_t i = 0; i < rows.size(); ++i) {
        int f = 0;
        const int r = 9 - static_cast<int>(i);
        for (const char letter : rows[i]) {
            if (letter >= '1' && letter <= '9') {
                f += letter - '0';
                continue;
            }
            if (letter == '.' || f >= 9) bad("a rank is not 9 files wide");
            const Piece piece = letter_piece(letter);
            const int s = r * 9 + f++;
            if (piece.dark() && start_role(piece.color, s) == Kind::Empty) bad("a face-down piece off its start square");
            // A king out of its palace is accepted, as by rules_reference.py: docs/test_cases.json has such boards.
            if (piece.kind == Kind::King) ++kings[index(piece.color)];
            board[static_cast<std::size_t>(s)] = piece;
        }
        if (f != 9) bad("a rank is not 9 files wide");
    }
    if (kings[0] != 1 || kings[1] != 1) bad("each side needs one king");
    return board;
}

std::string write_board(const Board& board) {
    std::string text;
    for (int r = 9; r >= 0; --r) {
        int empty = 0;
        const auto flush = [&] {
            if (empty > 0) text += static_cast<char>('0' + empty);
            empty = 0;
        };
        for (int f = 0; f < 9; ++f) {
            const Piece piece = at(board, r * 9 + f);
            if (piece.empty()) {
                ++empty;
                continue;
            }
            flush();
            text += piece_letter(piece);
        }
        flush();
        if (r > 0) text += '/';
    }
    return text;
}

std::optional<Move> read_move(std::string_view text) {
    const auto square = [&](std::size_t i) {
        const char f = text[i], r = text[i + 1];
        return f < 'a' || f > 'i' || r < '0' || r > '9' ? -1 : (r - '0') * 9 + (f - 'a');
    };
    if (text.size() < 4 || text.size() > 6 || square(0) < 0 || square(2) < 0) return std::nullopt;
    return Move{square(0), square(2)};
}
}  // namespace

std::string_view reason_name(Reason reason) {
    constexpr std::array<std::string_view, 8> NAMES = {"", "king-captured", "stalemate", "perpetual-check",
                                                      "perpetual-chase", "repetition-loss", "repetition", "move-limit"};
    return NAMES[static_cast<std::size_t>(reason)];
}

Game::Game(std::string_view fen) : position_({}, Color::Red) {
    const auto fields = split(fen, ' ');
    if (fields.size() != 7) bad("a FEN of mixed jieqi has 7 fields");
    const Board board = read_board(fields[0]);
    if (fields[1] != "w" && fields[1] != "b") bad("the side to move is w or b");
    const Color turn = fields[1] == "w" ? Color::Red : Color::Black;

    const auto pool = fields[2] == "-" ? std::string_view{} : fields[2];
    if (fields[2].empty() || pool.size() % 2 != 0) bad("the pool is a series of <letter><count>");
    int total = 0;
    for (std::size_t i = 0; i < pool.size(); i += 2) {
        const Piece piece = letter_piece(pool[i]);
        if (!in_pool(piece)) bad("this piece cannot be in the pool");
        int& count = pool_[index(piece.color)][pool_slot(piece.kind)];
        if (count != 0) bad("a kind is listed twice in the pool");
        count = number(pool.substr(i + 1, 1), 1, 9, "a bad count in the pool");
        total += count;
    }
    Pool all = pool_;
    for (const Piece piece : board)
        if (in_pool(piece)) ++all[index(piece.color)][pool_slot(piece.kind)];
    for (const auto& side : all)
        for (std::size_t slot = 0; slot < side.size(); ++slot)
            if (side[slot] > INVENTORY[slot]) bad("more pieces of a kind than at the start");

    quiet_ = number(fields[3], 0, QUIET_LIMIT, "a bad quiet-move counter");
    const int move = number(fields[4], 1, 1000000, "a bad move number");
    first_ply_ = (static_cast<std::uint64_t>(move) - 1) * 2 + index(turn);
    const std::array<int, 2> own = {number(fields[5], 0, OWN_QUIET_LIMIT, "a bad counter of Red"),
                                    number(fields[6], 0, OWN_QUIET_LIMIT, "a bad counter of Black")};
    position_ = Position(board, turn, own);
    for (const Color c : {Color::Red, Color::Black})
        if (own[index(c)] != 0 && position_.dark_count(c) == 0) bad("a counter of a side without face-down pieces");
    if (total < position_.dark_count(Color::Red) + position_.dark_count(Color::Black))
        bad("the pool is smaller than the number of face-down pieces");
}

std::vector<Move> Game::legal_moves() const {
    return outcome_.over() ? std::vector<Move>{} : position_.legal_moves();
}

Verdict Game::play(std::string_view text) {
    if (outcome_.over()) return Verdict::GameOver;
    const auto move = read_move(text);
    if (!move) return Verdict::BadText;
    const auto legal = position_.legal_moves();
    if (std::find(legal.begin(), legal.end(), *move) == legal.end()) return Verdict::IllegalMove;

    const Piece moving = at(position_.board(), move->from), target = at(position_.board(), move->to);
    const auto letters = text.substr(4);
    if (letters.size() != static_cast<std::size_t>(moving.dark()) + static_cast<std::size_t>(target.dark()))
        return Verdict::BadLetters;
    // Read by position, never by case: the revealed piece first, then the captured one. Draws without replacement.
    Pool pool = pool_;
    std::vector<Piece> drawn;
    for (const char letter : letters) {
        const bool known = POOL_LETTERS.find(letter >= 'a' ? static_cast<char>(letter - 'a' + 'A') : letter) !=
                           std::string_view::npos;
        if (!known) return Verdict::BadLetters;
        const Piece piece = letter_piece(letter);
        if (--pool[index(piece.color)][pool_slot(piece.kind)] < 0) return Verdict::BadLetters;
        drawn.push_back(piece);
    }

    const Color mover = position_.turn();
    const Piece landed = moving.dark() ? drawn.front() : moving;
    const Piece captured_dark = target.dark() ? drawn.back() : Piece{};
    const bool progress = position_.progresses(*move);
    Snapshot before{position_, *move, false};
    const bool standing = position_.capturable(opposite(mover));

    pool_ = pool;
    position_.make(*move, landed);
    quiet_ = progress ? 0 : quiet_ + 1;
    before.new_king_threat = !standing && position_.capturable(opposite(mover));
    if (progress) since_progress_.clear();  // no earlier position can come back
    else since_progress_.push_back(std::move(before));
    played_.push_back({std::string(text), mover, captured_dark});
    outcome_ = judge(mover, target);
    return Verdict::Accepted;
}

// docs/rules.md, section 7: the first condition that holds.
Outcome Game::judge(Color mover, Piece taken) const {
    const int me = mover == Color::Red ? 1 : 2;
    if (taken.kind == Kind::King) return {me, Reason::KingCaptured};
    if (position_.moves().empty()) return {me, Reason::Stalemate};
    if (const Outcome repeated = judge_repetition(mover); repeated.over()) return repeated;
    if (quiet_ >= QUIET_LIMIT) return {0, Reason::MoveLimit};
    return {};
}

// docs/rules.md, section 6. since_progress_[i].position is the position before quiet move i, position_ the current one.
Outcome Game::judge_repetition(Color mover) const {
    const auto& line = since_progress_;
    const auto same = [&](const Position& p) { return p.turn() == position_.turn() && p.board() == position_.board(); };
    int occurrences = 1;
    std::size_t begin = line.size();  // of the loop: the last earlier occurrence
    for (std::size_t i = line.size(); i-- > 0;)
        if (same(line[i].position) && ++occurrences == 2) begin = i;
    if (occurrences < REPETITION_LIMIT) return {};

    const int me = mover == Color::Red ? 1 : 2, other = 3 - me;
    std::array<bool, 2> every_move_checks = {true, true};
    bool king_threatened = false;
    for (std::size_t i = begin; i < line.size(); ++i) {
        auto& checks = every_move_checks[index(line[i].position.turn())];
        checks = checks && line[i].new_king_threat;
        king_threatened = king_threatened || line[i].new_king_threat;
    }
    const auto winner_against = [](const std::array<bool, 2>& offends) { return offends[0] ? 2 : 1; };
    if (every_move_checks[0] != every_move_checks[1]) return {winner_against(every_move_checks), Reason::PerpetualCheck};

    if (!king_threatened) {
        // Pieces are followed by the square they stood on at the start of the loop.
        std::array<std::size_t, 90> id{};
        for (std::size_t s = 0; s < 90; ++s) id[s] = s;
        const auto ids = [&](const Squares& squares) {
            Squares result;
            for (std::size_t s = 0; s < 90; ++s)
                if (squares[s]) result.set(id[s]);
            return result;
        };
        std::array<Squares, 2> chased;
        for (auto& side : chased) side.set();
        for (std::size_t i = begin; i < line.size(); ++i) {
            const Color actor = line[i].position.turn();
            const Position& after = i + 1 < line.size() ? line[i + 1].position : position_;
            const Squares old = ids(line[i].position.threats(actor));
            id[static_cast<std::size_t>(line[i].move.to)] = id[static_cast<std::size_t>(line[i].move.from)];
            chased[index(actor)] &= ids(after.threats(actor)) & ~old;
        }
        const std::array<bool, 2> chases = {chased[0].any(), chased[1].any()};
        if (chases[0] != chases[1]) return {winner_against(chases), Reason::PerpetualChase};
    }
    if (position_.dark_count(mover) > 0) return {other, Reason::RepetitionLoss};
    return {0, Reason::Repetition};
}

bool Game::hidden(const Played& played, Viewer viewer) {
    if (played.captured_dark.empty() || viewer == Viewer::Referee) return false;
    return viewer != (played.mover == Color::Red ? Viewer::Red : Viewer::Black);
}

std::string Game::record(std::size_t ply, Viewer viewer) const {
    const Played& played = played_.at(ply);
    return hidden(played, viewer) ? played.text.substr(0, played.text.size() - 1) : played.text;
}

std::string Game::fen(Viewer viewer) const {
    Pool pool = pool_;
    for (const Played& played : played_)  // the pool of a viewer holds every piece it has not seen
        if (hidden(played, viewer)) ++pool[index(played.captured_dark.color)][pool_slot(played.captured_dark.kind)];
    std::string letters;
    for (const Color c : {Color::Red, Color::Black})
        for (std::size_t slot = 0; slot < POOL_LETTERS.size(); ++slot)
            if (const int count = pool[index(c)][slot]; count > 0) {
                letters += piece_letter({static_cast<Kind>(static_cast<std::size_t>(Kind::Rook) + slot), c});
                letters += static_cast<char>('0' + count);
            }
    return write_board(position_.board()) + (position_.turn() == Color::Red ? " w " : " b ") +
           (letters.empty() ? "-" : letters) + ' ' + std::to_string(quiet_) + ' ' +
           std::to_string((first_ply_ + played_.size()) / 2 + 1) + ' ' + std::to_string(position_.own_quiet(Color::Red)) +
           ' ' + std::to_string(position_.own_quiet(Color::Black));
}

}  // namespace clownfish
