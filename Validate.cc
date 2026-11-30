#include "Validate.h"
#include "Moves.h"
#include <stdexcept>

using namespace std;

Validate::Validate() : Subject({}) {}
Validate::~Validate() = default;

void Validate::setBoard(Board *b) { board = b; }

const Board &Validate::getBoard() const {
  if (!board) throw logic_error{"Validator has no board"};
  return *board;
}

ChessPosition Validate::position() const {
  ChessPosition result;
  result.rules = rules;
  if (board) {
    for (int row = 1; row <= 8; ++row) {
      for (char col = 'a'; col <= 'h'; ++col) {
        Point p{row, col};
        result.put(p, board->at(p));
      }
    }
  }
  return result;
}

void Validate::setPlayers(Subject *white, Subject *black) {
  p1 = white;
  p2 = black;
  if (p1) p1->attach(this);
  if (p2 && p2 != p1) p2->attach(this);
}

moveNode Validate::getState() { return state; }
void Validate::notify() { validate(); }

void Validate::validate() {
  Subject *player = whiteTurn ? p1 : p2;
  if (!player) return;
  moveNode request = player->getState();
  if (request.move.size() == 2) tryMove(request.move[0], request.move[1], request.promote.value_or('z'));
}

void Validate::resetRuleState(bool standardGame) {
  rules = {};
  if (!standardGame) {
    auto onHomeSquare = [this](bool white, char col) {
      int rank = white ? 1 : 8;
      return board && board->at({rank, 'e'}) == (white ? 'K' : 'k') &&
             board->at({rank, col}) == (white ? 'R' : 'r');
    };
    rules.white = {onHomeSquare(true, 'h'), onHomeSquare(true, 'a')};
    rules.black = {onHomeSquare(false, 'h'), onHomeSquare(false, 'a')};
  }
  state = {};
  halfMoveCount = 0;
  positionHistory.clear();
  if (board) ++positionHistory[positionKey()];
}

string Validate::positionKey() const {
  string key;
  for (int row = 1; row <= 8; ++row) {
    for (char col = 'a'; col <= 'h'; ++col) {
      key += board->at({row, col});
    }
  }
  key += whiteTurn ? 'w' : 'b';
  key += rules.white.kingSide ? '1' : '0';
  key += rules.white.queenSide ? '1' : '0';
  key += rules.black.kingSide ? '1' : '0';
  key += rules.black.queenSide ? '1' : '0';
  key += to_string(rules.enPassantTarget.row);
  key += rules.enPassantTarget.col;
  return key;
}

bool Validate::isLegal(Point from, Point to, char promotion) const {
  return board && position().isLegal({from, to, promotion}, whiteTurn);
}

bool Validate::tryMove(Point from, Point to, char promotion) {
  state = {};
  ChessPosition next = position();
  LegalMove move{from, to, promotion};
  if (!board || !next.isLegal(move, whiteTurn)) {
    notifyObservers();
    return false;
  }
  char piece = next.at(from);
  if (piece == 'P' || piece == 'p' || Moves::isPiece(next.at(to))) {
    halfMoveCount = 0;
  } else {
    ++halfMoveCount;
  }
  next.applyUnchecked(move);
  rules = next.rules;
  // Commit the very same move effects that hypothetical search positions use.
  for (int row = 1; row <= 8; ++row) {
    for (char col = 'a'; col <= 'h'; ++col) {
      Point square{row, col};
      if (board->at(square) != next.at(square)) board->put(square, next.at(square));
    }
  }
  state.move = {from, to};
  if (promotion != 'z') state.promote = promotion;
  whiteTurn = !whiteTurn;
  ++positionHistory[positionKey()];
  notifyObservers();
  return true;
}

bool Validate::inCheck(bool white) const { return board && position().inCheck(white); }

bool Validate::isCheckmate(bool white) const {
  if (!board) return false;
  const auto current = position();
  return current.inCheck(white) && !current.hasAnyLegalMove(white);
}

bool Validate::isStalemate(bool white) const {
  if (!board) return false;
  const auto current = position();
  return Moves::onBoard(white ? current.whiteKing : current.blackKing) &&
         !current.inCheck(white) && !current.hasAnyLegalMove(white);
}

bool Validate::isFiftyMoveDraw() const {
  return halfMoveCount >= 100;
}

bool Validate::isThreefoldRepetition() const {
  if (!board) return false;
  auto it = positionHistory.find(positionKey());
  return it != positionHistory.end() && it->second >= 3;
}

bool Validate::validSetup() const {
  if (!board) return false;
  int whiteKings = 0, blackKings = 0;
  for (int row = 1; row <= 8; ++row) {
    for (char col = 'a'; col <= 'h'; ++col) {
      char piece = board->at({row, col});
      if (piece == 'K') ++whiteKings;
      if (piece == 'k') ++blackKings;
      if ((row == 1 || row == 8) && (piece == 'P' || piece == 'p')) return false;
    }
  }
  return whiteKings == 1 && blackKings == 1 && !inCheck(true) && !inCheck(false);
}

vector<Point> Validate::legalTargets(Point from) const {
  vector<Point> targets;
  const auto current = position();
  char piece = current.at(from);
  if (!Moves::isPiece(piece)) return targets;
  bool white = Moves::isWhite(piece);
  for (int row = 1; row <= 8; ++row) {
    for (char col = 'a'; col <= 'h'; ++col) {
      char promotion = ((piece == 'P' || piece == 'p') && row == (white ? 8 : 1)) ? 'Q' : 'z';
      if (current.isLegal({from, {row, col}, promotion}, white)) targets.push_back({row, col});
    }
  }
  return targets;
}

vector<LegalMove> Validate::legalMoves(bool white) const { return position().legalMoves(white); }
