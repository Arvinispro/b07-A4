#ifndef BOARD_H
#define BOARD_H

#include "Observer.h"
#include "Subject.h"
#include "Util.h"

class Board : public Observer {
  Subject *validate;
  std::vector<std::vector<char>> game = {
/*8*/ {'r','n','b','q','k','b','n','r'},
/*7*/ {'p','p','p','p','p','p','p','p'},
/*6*/ {' ','_',' ','_',' ','_',' ','_'},
/*5*/ {'_',' ','_',' ','_',' ','_',' '},
/*4*/ {' ','_',' ','_',' ','_',' ','_'},
/*3*/ {'_',' ','_',' ','_',' ','_',' '},
/*2*/ {'P','P','P','P','P','P','P','P'},
/*1*/ {'R','N','B','Q','K','B','N','R'}
/*      a   b   c   d   e   f   g   h    */
};

public:
  Board(Subject *validate);
  ~Board() override;
  void notify() override;

  void display();
  void plus(char piece, Point location);
  void minus(Point location);
  void clear();
  void standardSetup();

  char at(Point location) const;
  void put(Point location, char piece);
  const std::vector<std::vector<char>> &position() const;
  void applyUnchecked(Point from, Point to, char promotion = 'z');
  void resetGame();
  const std::vector<std::vector<char>> & getGame();
};

#endif
