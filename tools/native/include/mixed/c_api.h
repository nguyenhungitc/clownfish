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

#ifndef MIXED_C_API_H
#define MIXED_C_API_H
#include <stddef.h>
#include <stdint.h>
#if defined(_WIN32)
# if defined(MIXED_BUILD_DLL)
#  define MIXED_API __declspec(dllexport)
# else
#  define MIXED_API __declspec(dllimport)
# endif
#else
# define MIXED_API __attribute__((visibility("default")))
#endif
#ifdef __cplusplus
extern "C" {
#endif

/* The referee of mixed jieqi for tools/jieqi/mixed.py. Squares are rank * 9 + file, rank 0 on Red's side; a move is
 * from * 90 + to; sides are 0 Red, 1 Black; viewers are 0 the referee (the true pool: never for a player), 1 Red,
 * 2 Black, 3 a spectator. Functions return MX_OK or an error, whose text goes to `error` (caller-owned). Text outputs
 * are zero-terminated. A handle has one owner and one thread. */
enum { MX_OK = 0, MX_INVALID = 1, MX_BUFFER_TOO_SMALL = 2, MX_INTERNAL = 3 };
/* The verdicts of mx_game_play. Unless it is MX_ACCEPTED, the game is unchanged. */
enum { MX_ACCEPTED = 0, MX_GAME_OVER = 1, MX_BAD_TEXT = 2, MX_ILLEGAL_MOVE = 3, MX_BAD_LETTERS = 4 };
typedef struct mx_game mx_game;
typedef struct mx_state {
    int32_t side, over, winner; /* winner: 1 Red, 2 Black, 0 a draw or not over */
    int32_t quiet, red_quiet, black_quiet;
    int32_t check;              /* the side to move is in check */
    int32_t mover_exposed;      /* the side that just moved left its king capturable */
    uint32_t plies;
    char reason[24];            /* "king-captured", ...; empty while the game is on */
} mx_state;

MIXED_API int mx_abi_version(void);
/* fen NULL: the start position. */
MIXED_API int mx_game_create(const char* fen, mx_game** output, char* error, size_t error_capacity);
MIXED_API void mx_game_destroy(mx_game* game);
MIXED_API int mx_game_play(mx_game* game, const char* move, int* verdict, char* error, size_t error_capacity);
MIXED_API int mx_game_legal_moves(const mx_game* game, uint16_t* moves, size_t capacity, size_t* count, char* error,
                                  size_t error_capacity);
MIXED_API int mx_game_state(const mx_game* game, mx_state* state, char* error, size_t error_capacity);
MIXED_API int mx_game_fen(const mx_game* game, int viewer, char* text, size_t capacity, char* error,
                          size_t error_capacity);
MIXED_API int mx_game_record(const mx_game* game, size_t ply, int viewer, char* text, size_t capacity, char* error,
                             size_t error_capacity);
/* For the tests. board: 90 letters, rank 0 first, '.' for an empty square. threats: 90 cells set to 0 or 1. */
MIXED_API int mx_threats(const char* board, size_t length, int side, uint8_t* threats, char* error,
                         size_t error_capacity);
MIXED_API int mx_perft(const mx_game* game, int depth, uint64_t* paths, char* error, size_t error_capacity);

#ifdef __cplusplus
}
#endif
#endif
