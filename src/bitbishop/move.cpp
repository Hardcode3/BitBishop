#include <bitbishop/color.hpp>
#include <bitbishop/constants.hpp>
#include <bitbishop/move.hpp>
#include <bitbishop/piece.hpp>
#include <bitbishop/square.hpp>
#include <format>
#include <ostream>
#include <stdexcept>
#include <string>

namespace bitbishop {

std::string Move::to_uci() const {
  if (is_null()) {
    return "0000";  // How UCI writes the null move
  }

  std::string uci;
  uci.reserve(UCI_MOVE_PROMOTION_CHAR_REPR_SIZE);

  uci += from().to_string();
  uci += to().to_string();

  if (is_promotion()) {
    // UCI writes the promotion piece in lowercase, as the character of a black piece
    uci += Piece::to_char(promotion_type(), Color::BLACK);
  }

  return uci;
}

std::ostream& operator<<(std::ostream& out, const Move& move) { return out << move.to_uci(); }

}  // namespace bitbishop
