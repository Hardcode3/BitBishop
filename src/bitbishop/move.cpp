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

Move Move::from_uci(const std::string& str) {
  if (str.size() != UCI_MOVE_CHAR_REPR_SIZE && str.size() != UCI_MOVE_PROMOTION_CHAR_REPR_SIZE) {
    throw std::runtime_error(std::format("Invalid UCI move '{}', expected {} or {} characters", str,
                                         UCI_MOVE_CHAR_REPR_SIZE, UCI_MOVE_PROMOTION_CHAR_REPR_SIZE));
  }

  const Square from(str.substr(0, 2));
  const Square to(str.substr(2, 2));

  using squares::C1, squares::C8, squares::E1, squares::E8, squares::G1, squares::G8;
  const bool is_castling = (from == E1 && (to == G1 || to == C1)) || (from == E8 && (to == G8 || to == C8));

  if (str.size() == UCI_MOVE_CHAR_REPR_SIZE) {
    return is_castling ? Move::make_castling(from, to) : Move::make(from, to);
  }

  if (is_castling) {
    throw std::runtime_error(std::format("Invalid UCI move '{}', castling cannot include promotion", str));
  }

  const Piece promo_piece = Piece(static_cast<char>(str.at(4)));

  if (!promo_piece.is_promotion()) {
    throw std::runtime_error(std::format("Invalid UCI move '{}', unknown promotion piece '{}'", str, str.at(4)));
  }

  if (to.rank() != RANK_8_IND && to.rank() != RANK_1_IND) {
    throw std::runtime_error(std::format("Invalid UCI move '{}', promotion must land on rank 1 or 8", str));
  }

  return Move::make_promotion(from, to, promo_piece.type());
}

}  // namespace bitbishop
