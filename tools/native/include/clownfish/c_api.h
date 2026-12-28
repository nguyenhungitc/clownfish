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

#ifndef CLOWNFISH_C_API_H
#define CLOWNFISH_C_API_H
#include <stddef.h>
#include <stdint.h>
#if defined(_WIN32)
# if defined(CLOWNFISH_BUILD_DLL)
#  define CLOWNFISH_API __declspec(dllexport)
# else
#  define CLOWNFISH_API __declspec(dllimport)
# endif
#else
# define CLOWNFISH_API __attribute__((visibility("default")))
#endif
#ifdef __cplusplus
extern "C" {
#endif

/* The referee of mixed jieqi for tools/jieqi/clownfish.py. Squares are rank * 9 + file, rank 0 on Red's side; a move is
 * from * 90 + to; sides are 0 Red, 1 Black; viewers are 0 the referee (the true pool: never for a player), 1 Red,
 * 2 Black, 3 a spectator. Functions return CLOWNFISH_OK or an error, whose text goes to `error` (caller-owned). Text outputs
 * are zero-terminated. A handle has one owner and one thread. */
enum { CLOWNFISH_OK = 0, CLOWNFISH_INVALID = 1, CLOWNFISH_BUFFER_TOO_SMALL = 2, CLOWNFISH_INTERNAL = 3 };
/* The verdicts of clownfish_game_play. Unless it is CLOWNFISH_ACCEPTED, the game is unchanged. */
enum { CLOWNFISH_ACCEPTED = 0, CLOWNFISH_GAME_OVER = 1, CLOWNFISH_BAD_TEXT = 2, CLOWNFISH_ILLEGAL_MOVE = 3, CLOWNFISH_BAD_LETTERS = 4 };
typedef struct clownfish_game clownfish_game;
typedef struct clownfish_state {
    int32_t side, over, winner; /* winner: 1 Red, 2 Black, 0 a draw or not over */
    int32_t quiet, red_quiet, black_quiet;
    int32_t check;              /* the side to move is in check */
    int32_t mover_exposed;      /* the side that just moved left its king capturable */
    uint32_t plies;
    char reason[24];            /* "king-captured", ...; empty while the game is on */
} clownfish_state;

CLOWNFISH_API int clownfish_abi_version(void);
/* fen NULL: the start position. */
CLOWNFISH_API int clownfish_game_create(const char* fen, clownfish_game** output, char* error, size_t error_capacity);
CLOWNFISH_API void clownfish_game_destroy(clownfish_game* game);
CLOWNFISH_API int clownfish_game_play(clownfish_game* game, const char* move, int* verdict, char* error, size_t error_capacity);
CLOWNFISH_API int clownfish_game_legal_moves(const clownfish_game* game, uint16_t* moves, size_t capacity, size_t* count, char* error,
                                  size_t error_capacity);
CLOWNFISH_API int clownfish_game_state(const clownfish_game* game, clownfish_state* state, char* error, size_t error_capacity);
CLOWNFISH_API int clownfish_game_fen(const clownfish_game* game, int viewer, char* text, size_t capacity, char* error,
                          size_t error_capacity);
CLOWNFISH_API int clownfish_game_record(const clownfish_game* game, size_t ply, int viewer, char* text, size_t capacity, char* error,
                             size_t error_capacity);
/* For the tests. board: 90 letters, rank 0 first, '.' for an empty square. threats: 90 cells set to 0 or 1. */
CLOWNFISH_API int clownfish_threats(const char* board, size_t length, int side, uint8_t* threats, char* error,
                         size_t error_capacity);
CLOWNFISH_API int clownfish_perft(const clownfish_game* game, int depth, uint64_t* paths, char* error, size_t error_capacity);

#ifdef __cplusplus
}
#endif
#endif
