// Shared validation for native Friends room codes and supported seat counts.
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <string>

namespace yougame::friends_room_contract {

inline bool valid_seats(int seats) {
  return seats == 2 || seats == 4 || seats == 6;
}

inline bool friends_lobby_seats(int seats) {
  return seats == 4 || seats == 6;
}

inline bool declared_mode(const std::string& mode) {
  return mode == "singles" || mode == "ffa" || mode == "squad";
}

inline int launcher_join_seats(const std::string& mode, int listed_size) {
  if (mode == "ffa" || mode == "squad") return 6;  // Friends v2 joins use the six-seat room profile, including Squad's two-player match.
  return mode == "singles" && valid_seats(listed_size) ? listed_size : 0;
}

inline bool valid_code(const std::string& code) {
  if (code.size() < 6 || code.size() > 12) return false;
  for (unsigned char c : code)
    if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9'))) return false;
  return true;
}

inline bool valid_join(const std::string& code, int seats) {
  return valid_code(code) && valid_seats(seats);
}

}  // namespace yougame::friends_room_contract
