#ifndef VALIDATE_H
#define VALIDATE_H

#include "Board.h"
#include "Observer.h"
#include "Subject.h"
#include "Util.h"

#include <array>
#include <map>
#include <string>
#include <vector>

struct LegalMove {
  Point from;
  Point to;
  char promotion = 'z';
};

// An independent board and its move history. The caller supplies the side to move.
class ChessPosition {
public:
  char at(Point square) const;
  bool inCheck(bool white) const;
  bool isLegal(const LegalMove &move, bool white) const;
  bool hasAnyLegalMove(bool white) const;
  std::vector<LegalMove> legalMoves(bool white) const;
  ChessPosition after(const LegalMove &legalMove) const;

private:
  friend class Validate;

  struct CastlingRights {
    bool kingSide = true;
    bool queenSide = true;
  };
  struct RuleState {
    CastlingRights white, black;
    Point enPassantTarget{0, 'a'};
  };

  std::array<std::array<char, 8>, 8> squares{};
  Point whiteKing{}, blackKing{};
  RuleState rules;

  void put(Point square, char piece);
  bool attacked(Point target, bool byWhite) const;
  bool clearPath(Point from, Point to) const;
  bool collectLegalMoves(bool white, std::vector<LegalMove> *out) const;
  void applyUnchecked(const LegalMove &move);
};

class Validate : public Subject, public Observer {
  Subject *p1 = nullptr;
  Subject *p2 = nullptr;
  Board *board = nullptr;
  moveNode state;
  ChessPosition::RuleState rules;
  int halfMoveCount = 0;
  bool whiteTurn=true;
  std::map<std::string, int> positionHistory;
  std::string positionKey() const;

public:
  Validate();
  ~Validate() override;
  void notify() override;
  moveNode getState() override;
  void validate();
  void setPlayers(Subject *p1, Subject *p2);
  void setBoard(Board *b);
  const Board &getBoard() const;
  ChessPosition position() const;

  bool tryMove(Point from, Point to, char promotion = 'z');
  bool isLegal(Point from, Point to, char promotion = 'z') const;
  bool inCheck(bool white) const;
  bool isCheckmate(bool white) const;
  bool isStalemate(bool white) const;
  bool isFiftyMoveDraw() const;
  bool isThreefoldRepetition() const;
  bool insufficientMaterial() const;
  bool validSetup() const;
  std::vector<Point> legalTargets(Point from) const;
  std::vector<LegalMove> legalMoves(bool white) const;
  void resetRuleState(bool standardGame = true);
  void resetGame();
  bool getTurn() const {return whiteTurn;};
  void setTurn(bool turn){whiteTurn=turn;};
};

#endif
