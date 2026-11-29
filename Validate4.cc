#include "Validate.h"
#include "Moves.h"

#include <cctype>
#include <cstdlib>

using namespace std;

namespace {
bool same(Point a, Point b) { return a.row == b.row && a.col == b.col; }

char emptyAt(Point p) {
  return ((8 - p.row) + (p.col - 'a')) % 2 == 0 ? ' ' : '_';
}

bool validPromotion(char promotion) {
  char p = static_cast<char>(tolower(promotion));
  return p == 'q' || p == 'r' || p == 'b' || p == 'n';
}

constexpr int knightSteps[][2] = {
  {2, 1}, {2, -1}, {-2, 1}, {-2, -1},
  {1, 2}, {1, -2}, {-1, 2}, {-1, -2}
};
constexpr int directions[][2] = {
  {1, 0}, {-1, 0}, {0, 1}, {0, -1},
  {1, 1}, {1, -1}, {-1, 1}, {-1, -1}
};
Point step(Point p, int dr, int dc) {
  return {p.row + dr, static_cast<char>(p.col + dc)};
}
}

char ChessPosition::at(Point p) const {
  if (!Moves::onBoard(p)) return '\0';
  return squares[p.row - 1][p.col - 'a'];
}

void ChessPosition::put(Point p, char piece) {
  squares[p.row - 1][p.col - 'a'] = piece;
  if (piece == 'K') whiteKing = p;
  if (piece == 'k') blackKing = p;
}

bool ChessPosition::clearPath(Point from, Point to) const {
  int dc = (to.col > from.col) - (to.col < from.col);
  int dr = (to.row > from.row) - (to.row < from.row);
  for (Point p = step(from, dr, dc); !same(p, to); p = step(p, dr, dc)) {
    if (Moves::isPiece(at(p))) return false;
  }
  return true;
}

bool ChessPosition::attacked(Point target, bool byWhite) const {
  char knight = byWhite ? 'N' : 'n';
  for (const auto &[dr, dc] : knightSteps) {
    if (at(step(target, dr, dc)) == knight) return true;
  }
  // Every other attacker must be the first occupied square along a straight or diagonal ray.
  for (const auto &[dr, dc] : directions) {
    for (Point p = step(target, dr, dc); Moves::onBoard(p); p = step(p, dr, dc)) {
      char piece = at(p);
      if (!Moves::isPiece(piece)) continue;
      if (Moves::isWhite(piece) == byWhite && Moves::attacks(piece, p, target)) return true;
      break;
    }
  }
  return false;
}

bool ChessPosition::inCheck(bool white) const {
  Point king = white ? whiteKing : blackKing;
  return Moves::onBoard(king) && attacked(king, !white);
}

bool ChessPosition::isLegal(const LegalMove &move, bool white) const {
  const Point from = move.from, to = move.to;
  if (!Moves::onBoard(from) || !Moves::onBoard(to)) return false;
  char moving = at(from), captured = at(to);
  if (!Moves::isPiece(moving) || Moves::isWhite(moving) != white) return false;
  if (Moves::isPiece(captured) && (Moves::isWhite(captured) == white ||
                                   captured == 'K' || captured == 'k')) return false;

  char type = static_cast<char>(tolower(moving));
  bool enPassant = type == 'p' && from.col != to.col && !Moves::isPiece(captured) &&
                   same(to, rules.enPassantTarget) && at({from.row, to.col}) == (white ? 'p' : 'P');
  if (!Moves::isPatternLegal(moving, from, to, Moves::isPiece(captured) || enPassant)) return false;

  if (type == 'p' && abs(to.row - from.row) == 2 &&
      Moves::isPiece(at({(from.row + to.row) / 2, from.col}))) return false;
  bool promotion = type == 'p' && to.row == (white ? 8 : 1);
  if (promotion ? !validPromotion(move.promotion) : move.promotion != 'z') return false;

  if (type == 'k' && abs(to.col - from.col) == 2) {
    bool kingSide = to.col == 'g';
    const CastlingRights &rights = white ? rules.white : rules.black;
    if (!(kingSide ? rights.kingSide : rights.queenSide)) return false;
    Point rook{from.row, kingSide ? 'h' : 'a'};
    if (at(rook) != (white ? 'R' : 'r') || !clearPath(from, rook)) return false;
    if (inCheck(white) || attacked(step(from, 0, kingSide ? 1 : -1), !white)) return false;
  }
  if ((type == 'b' || type == 'r' || type == 'q') && !clearPath(from, to)) return false;
  if (!Moves::onBoard(white ? whiteKing : blackKing)) return false;
  return !after(move).inCheck(white);
}

void ChessPosition::applyUnchecked(const LegalMove &move) {
  Point from = move.from, to = move.to;
  char moving = at(from), captured = at(to);
  bool white = Moves::isWhite(moving);
  char type = static_cast<char>(tolower(moving));

  auto revokeRookRight = [this](Point square, char piece) {
    if (piece != 'R' && piece != 'r') return;
    if (square.row != (piece == 'R' ? 1 : 8)) return;
    CastlingRights &rights = piece == 'R' ? rules.white : rules.black;
    if (square.col == 'a') rights.queenSide = false;
    if (square.col == 'h') rights.kingSide = false;
  };
  revokeRookRight(from, moving);
  revokeRookRight(to, captured);
  if (type == 'k') {
    (white ? rules.white : rules.black) = {false, false};
    if (abs(to.col - from.col) == 2) {
      bool kingSide = to.col > from.col;
      Point rookFrom{from.row, kingSide ? 'h' : 'a'};
      Point rookTo{from.row, kingSide ? 'f' : 'd'};
      put(rookTo, at(rookFrom));
      put(rookFrom, emptyAt(rookFrom));
    }
  }

  rules.enPassantTarget = {0, 'a'};
  if (type == 'p') {
    if (from.col != to.col && !Moves::isPiece(captured)) {
      Point victim{from.row, to.col};
      put(victim, emptyAt(victim));
    }
    if (abs(to.row - from.row) == 2) rules.enPassantTarget = {(from.row + to.row) / 2, from.col};
  }

  put(from, emptyAt(from));
  if (move.promotion != 'z') moving = white ? toupper(move.promotion) : tolower(move.promotion);
  put(to, moving);
}

ChessPosition ChessPosition::after(const LegalMove &legalMove) const {
  ChessPosition next = *this;
  next.applyUnchecked(legalMove);
  return next;
}

bool ChessPosition::collectLegalMoves(bool white, vector<LegalMove> *out) const {
  for (int row = 1; row <= 8; ++row) {
    for (char col = 'a'; col <= 'h'; ++col) {
      Point from{row, col};
      char piece = at(from);
      if (!Moves::isPiece(piece) || Moves::isWhite(piece) != white) continue;
      for (int r = 1; r <= 8; ++r) {
        for (char c = 'a'; c <= 'h'; ++c) {
          Point to{r, c};
          bool promotion = (piece == 'P' || piece == 'p') && r == (white ? 8 : 1);
          LegalMove move{from, to, promotion ? 'Q' : 'z'};
          if (!isLegal(move, white)) continue;
          if (!out) return true;
          out->push_back(move);
          // All four promotions occupy the same square and give the moving king the same protection.
          if (promotion) {
            for (char choice : {'R', 'B', 'N'}) out->push_back({from, to, choice});
          }
        }
      }
    }
  }
  return out && !out->empty();
}

vector<LegalMove> ChessPosition::legalMoves(bool white) const {
  vector<LegalMove> moves;
  collectLegalMoves(white, &moves);
  return moves;
}

bool ChessPosition::hasAnyLegalMove(bool white) const {
  return collectLegalMoves(white, nullptr);
}
