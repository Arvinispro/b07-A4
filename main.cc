#include "Player.h"
#include "Computer.h"
#include "Board.h"
#include "Util.h"
#include "Subject.h"
#include "System.h"
#include "Validate.h"
#include <iostream>
#include <string>
#include <stdexcept>
#include <algorithm>
#include <cctype>
#include <optional>
#include <memory>


using namespace std;

bool squareToken(const string &token) {
  return token.size() == 2 && token[0] >= 'a' && token[0] <= 'h' &&
         token[1] >= '1' && token[1] <= '8';
}

// A new move, resign, setup or quit command can follow an incomplete human move.
bool nextIsCommand() {
  cin >> ws;
  int first = cin.peek();
  return first == 'm' || first == 'r' || first == 's' || first == 'q';
}

vector<Point> humanMove(string &dummy){
  // validate inputs
  Point piece{'z', 0}, position{'z', 0};
  while(true){
    try{
      if(cin.eof()) return vector<Point>{};
      cerr << "from: " << endl;
      cin >> piece;
      cerr << "to: " << endl;
      cin >> position;
      break;
    }
    catch(invalid_argument &){
      cin.clear();
      getline(cin, dummy);
      cerr << "Input the piece and position again" << endl;
    }
  }
  return vector<Point>{piece, position};
}

optional<char> promotion(string &dummy){
  char promote;
  string allowed = "QRNB";
  while(true){
    try{
      cin >> promote;
      if(cin.eof()) return nullopt;

      if(cin.fail()) throw invalid_argument{"Character only"};
      bool check = !(allowed.find(promote)==string::npos);
      if(!check) throw invalid_argument{"Promotion not allowed"};
      break;
    }
    catch(invalid_argument &){
      cin.clear();
      getline(cin, dummy);
      // cerr << "Input promotion again" << endl;
      cerr << "promote to(QRNB): ";
    }
  }
  return promote;
}
// Zero denotes a human player. Computer levels use the command syntax [1] to [4].
optional<int> readPlayerLevel(const string &player, bool extraFeature) {
  if (player == "human") return 0;
  if (player != "computer") {
    cerr << "Please input either 'human' or 'computer [level]'" << endl;
    return nullopt;
  }

  string level;
  if (!(cin >> level)) return nullopt;
  if(extraFeature){
    if (level.size() == 3 && level.front() == '[' && level.back() == ']' &&
        level[1] >= '1' && level[1] <= '5') {
      return level[1] - '0';
    }
    cerr << "please input 'computer [level]', level can be 1, 2, 3, 4, or 5" << endl;
    return nullopt;
  }
  else{
    if (level.size() == 3 && level.front() == '[' && level.back() == ']' &&
        level[1] >= '1' && level[1] <= '3') {
      return level[1] - '0';
    }
    cerr << "please input 'computer [level]', level can be 1, 2, or 3" << endl;
    return nullopt;
  }
}

unique_ptr<Subject> makePlayer(int level, System &sys, const Validate &validate) {
  if (level == 0) return make_unique<Player>(&sys);
  return make_unique<Computer>(&sys, validate, level);
}

int main(int argc, char *argv[]){ // input check
  bool extraFeature = false;
  for (int i = 1; i < argc; ++i) {
      std::string arg = argv[i];
      if (arg == "-extras")  extraFeature=true;
  }
  string command, player, dummy;
  optional<char> promote;
  vector<Point> move;
  bool ignoreBotCoordinates = false;
  Validate validate;
  System sys{&validate, extraFeature};
  Board board{&validate};
  validate.setBoard(&board);
  unique_ptr<Subject> whiteP=nullptr, blackP=nullptr; //with unique_ptr, the content will auto delete when refer to new stuff. whiteP and blackP are owned by main.

  while (true) {
    cout << "game, move, setup, resign: " << endl;
    cin >> command;
    if (ignoreBotCoordinates) {
      // A bot accepts a bare move and ignores optional from/to squares.
      for (int i = 0; i < 2 && squareToken(command) && cin; ++i) cin >> command;
      ignoreBotCoordinates = false;
    }

    // Terminate the program if enter 'quit' or reach EOF.
    if ( cin.fail() || command == "quit" || cin.eof()){
      cout << "Final Score:" << endl << "White: " << sys.getWhiteScore() << endl << "Black: "<<sys.getBlackScore()<<endl;
      return 0;
    } //delete everything

    if(command == "game"){
      if (sys.getGameReady()) continue;
      while (cin >> player && !cin.eof()) {
        // After a bad pair, accept either a fresh game command or just two players.
        if (player == "game") continue;
        if (player == "quit") {
          cout << "Final Score:" << endl << "White: " << sys.getWhiteScore() << endl << "Black: "<<sys.getBlackScore()<<endl;
          return 0;
        }
        optional<int> white = readPlayerLevel(player, extraFeature);
        optional<int> black;
        if (white && cin >> player && !cin.eof()) black = readPlayerLevel(player, extraFeature);
        if (!cin || cin.eof()) break;
        if (!white || !black) {
          cerr << "White Black: " << endl;
          getline(cin, dummy);
          continue;
        }
        whiteP = makePlayer(*white, sys, validate);
        blackP = makePlayer(*black, sys, validate);
        whiteComp = *white != 0;
        blackComp = *black != 0;
        validate.setPlayers(whiteP.get(), blackP.get());
        sys.gameStart();
        board.display();
        break;
      }
    }

    else if (command == "setup"){
      if(sys.getGameReady()) continue; //can't access setup while game is running
      while(true){
        cout << "select +, -, = or done: " << endl;
        cin >> command;
        if(cin.eof()) break;

        if(command == "+"){
          char piece;
          string allowed = "KQNBRPkqnbrp";
          Point position{'z', 0};
          try{
            cin >> piece >> position;
            if(cin.fail()) throw invalid_argument{"Expecting char"};
            bool check = !(allowed.find(piece)==string::npos);
            if(!check) throw invalid_argument{"Invalid piece"};

          }
          catch(invalid_argument &r) {
            cin.clear();
            getline(cin, dummy);
            cerr << r.what() << endl;
            continue;
          }
          board.plus(piece, position);
        }
        else if(command == "-"){
          Point piece{'z', 0};
          try{
            cin >> piece ;
          }
          catch(invalid_argument &r) {
            cin.clear();
            getline(cin, dummy);
            cerr << r.what() << endl;
            continue;
          }
          board.minus(piece);
        }
        else if(command == "="){
          cout << "white or black?:"<<endl;
          string color;
          cin >> color;
          if(cin.fail()){
            cin.clear();
            continue;
          }
          if(color != "white" && color != "black" && color != "White" && color != "Black") continue;
          for (char &c : color) c = tolower(static_cast<unsigned char>(c)); //turn to all lower case
          sys.equal(color); //color is either white or black
        }
        else if(command == "done"){
          try{
            sys.finishSetup(); //finishSetup must validate the board
          }
          catch(runtime_error &r){
            cerr << r.what() << endl;
            continue;
          }
          break;
        }
        else{
          cout << "command not found" << endl;
          getline(cin, dummy);
        }
      }
      
    }
    
    else if (command == "resign"){
      if(!sys.getGameReady()) continue;
      sys.resign();
    }
    
    else if (command == "move"){ //will keep going until a move is valid
      if(!sys.getGameReady()) continue;

      if (validate.getTurn() ? whiteComp : blackComp) {
        if (validate.getTurn()) sys.notifyWhite({});
        else sys.notifyBlack({});
        ignoreBotCoordinates = true;
        continue;
      }

      if (nextIsCommand()) continue;
      try {
        Point from{}, to{};
        cin >> from >> to;
        move = {from, to};
      } catch (const invalid_argument &) {
        move = humanMove(dummy);
      }
      if (move.empty()) {
        cerr << "Input is not complete" << endl;
        continue;
      }

      char piece = board.at(move[0]);
      bool promotes = (piece == 'P' || piece == 'p') && (move[1].row == 1 || move[1].row == 8);
      if (promotes) {
        promote = promotion(dummy);
        if (!promote) continue;
        if (validate.getTurn()) sys.notifyWhite(move, promote);
        else sys.notifyBlack(move, promote);
      } else {
        if (validate.getTurn()) sys.notifyWhite(move);
        else sys.notifyBlack(move);
      }
    }
    
    
    else{
      cout << "command not found" << endl;
    }
  }// while
}