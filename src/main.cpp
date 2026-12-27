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

#include <iostream>
#ifdef MIXED_UNIVERSAL
#include "universal.h"
#endif
#ifdef MIXED_UNIVERSAL_SLICE
#include "embedded.h"
#endif

namespace jq {
int uci_loop(int argc, char** argv);
}

int main(int argc, char** argv) {
#ifdef MIXED_UNIVERSAL
    jq::universal::dispatch(argv);  // the best build for the CPU; returns when this one (the baseline) is to run
#endif
#ifdef MIXED_UNIVERSAL_SLICE
    jq::embedded_net();  // takes the network the universal binary passed, and closes its descriptor
#endif
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);  // reading a command must not flush std::cout, which the search thread writes to under a lock
    return jq::uci_loop(argc, argv);
}
