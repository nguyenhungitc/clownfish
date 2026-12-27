/*
  Mixed, a UCI mixed jieqi engine
  Copyright (C) 2026 The Mixed developers (see AUTHORS file)

  Mixed is free software: you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation, either version 3 of the License, or
  (at your option) any later version.

  Mixed is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.

  You should have received a copy of the GNU General Public License
  along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#include "mixed/c_api.h"
#include "mixed/referee.hpp"

#include <algorithm>
#include <exception>
#include <memory>
#include <stdexcept>
#include <string_view>

struct mx_game {
    mixed::Game game;
};

namespace {
void copy_text(std::string_view text, char* buffer, std::size_t capacity) {
    if (buffer == nullptr || capacity == 0) return;
    const auto count = std::min(text.size(), capacity - 1);
    std::copy_n(text.begin(), count, buffer);
    buffer[count] = '\0';
}
int put_text(std::string_view text, char* buffer, std::size_t capacity) {
    if (buffer == nullptr || capacity <= text.size()) return MX_BUFFER_TOO_SMALL;
    copy_text(text, buffer, capacity);
    return MX_OK;
}
template <typename Function>
int guarded(char* error, std::size_t capacity, Function operation) noexcept {
    copy_text("", error, capacity);
    try {
        return operation();
    } catch (const std::logic_error& failure) {  // invalid_argument, out_of_range
        copy_text(failure.what(), error, capacity);
        return MX_INVALID;
    } catch (const std::exception& failure) {
        copy_text(failure.what(), error, capacity);
        return MX_INTERNAL;
    } catch (...) {
        copy_text("unknown failure of the referee", error, capacity);
        return MX_INTERNAL;
    }
}
template <typename... Pointers>
void need(const Pointers*... pointers) {
    if (((pointers == nullptr) || ...)) throw std::invalid_argument("null argument");
}
mixed::Viewer viewer_of(int viewer) {
    if (viewer < 0 || viewer > 3) throw std::invalid_argument("the viewer is 0 to 3");
    return static_cast<mixed::Viewer>(viewer);
}
}  // namespace

extern "C" {
int mx_abi_version(void) { return 1; }

int mx_game_create(const char* fen, mx_game** output, char* error, size_t error_capacity) {
    return guarded(error, error_capacity, [&]() -> int {
        need(output);
        *output = std::make_unique<mx_game>(mx_game{mixed::Game(fen ? std::string_view(fen) : mixed::START_FEN)}).release();
        return MX_OK;
    });
}

void mx_game_destroy(mx_game* game) { delete game; }

int mx_game_play(mx_game* game, const char* move, int* verdict, char* error, size_t error_capacity) {
    return guarded(error, error_capacity, [&]() -> int {
        need(game, move, verdict);
        *verdict = static_cast<int>(game->game.play(move));
        return MX_OK;
    });
}

int mx_game_legal_moves(const mx_game* game, uint16_t* moves, size_t capacity, size_t* count, char* error,
                        size_t error_capacity) {
    return guarded(error, error_capacity, [&]() -> int {
        need(game, moves, count);
        const auto legal = game->game.legal_moves();
        *count = legal.size();
        if (legal.size() > capacity) return MX_BUFFER_TOO_SMALL;
        std::transform(legal.begin(), legal.end(), moves,
                       [](mixed::Move m) { return static_cast<std::uint16_t>(m.from * 90 + m.to); });
        return MX_OK;
    });
}

int mx_game_state(const mx_game* game, mx_state* state, char* error, size_t error_capacity) {
    return guarded(error, error_capacity, [&]() -> int {
        need(game, state);
        const auto& position = game->game.position();
        const auto outcome = game->game.outcome();
        *state = {};
        state->side = position.turn() == mixed::Color::Red ? 0 : 1;
        state->over = outcome.over() ? 1 : 0;
        state->winner = outcome.winner;
        state->quiet = game->game.quiet();
        state->red_quiet = position.own_quiet(mixed::Color::Red);
        state->black_quiet = position.own_quiet(mixed::Color::Black);
        state->check = position.capturable(position.turn()) ? 1 : 0;
        state->mover_exposed = position.capturable(mixed::opposite(position.turn())) ? 1 : 0;
        state->plies = static_cast<std::uint32_t>(game->game.plies());
        return put_text(mixed::reason_name(outcome.reason), state->reason, sizeof state->reason);
    });
}

int mx_game_fen(const mx_game* game, int viewer, char* text, size_t capacity, char* error, size_t error_capacity) {
    return guarded(error, error_capacity, [&]() -> int {
        need(game);
        return put_text(game->game.fen(viewer_of(viewer)), text, capacity);
    });
}

int mx_game_record(const mx_game* game, size_t ply, int viewer, char* text, size_t capacity, char* error,
                   size_t error_capacity) {
    return guarded(error, error_capacity, [&]() -> int {
        need(game);
        return put_text(game->game.record(ply, viewer_of(viewer)), text, capacity);
    });
}

int mx_threats(const char* board, size_t length, int side, uint8_t* threats, char* error, size_t error_capacity) {
    return guarded(error, error_capacity, [&]() -> int {
        need(board, threats);
        if (length != 90 || side < 0 || side > 1) throw std::invalid_argument("expected 90 cells and side 0 or 1");
        mixed::Board cells{};
        std::transform(board, board + 90, cells.begin(), mixed::letter_piece);
        const auto actor = side == 0 ? mixed::Color::Red : mixed::Color::Black;
        const auto squares = mixed::Position(cells, actor).threats(actor);
        for (std::size_t s = 0; s < 90; ++s) threats[s] = squares[s] ? 1 : 0;
        return MX_OK;
    });
}

int mx_perft(const mx_game* game, int depth, uint64_t* paths, char* error, size_t error_capacity) {
    return guarded(error, error_capacity, [&]() -> int {
        need(game, paths);
        if (depth < 0 || depth > 8) throw std::invalid_argument("the perft depth is 0 to 8");
        *paths = mixed::perft_roles(game->game.position(), depth);
        return MX_OK;
    });
}
}  // extern "C"
