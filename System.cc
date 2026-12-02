#include "System.h"
#include "Util.h"
#include <vector>
#include <optional>
#include <stdexcept>
#include "Validate.h"

/*System has the following functionalities:
  1. Notify white and black to make moves
  2. Check the game state when a move is applied
  3. Initialize the game by constructing white, black, validate, and board*/

System::System(Validate *val, const bool extraFeature): Subject({}), validate{val}, extraFeature{extraFeature}{
  //construct
  if(validate) validate->attach(this);
}
System::~System(){
  if(validate) validate->detach(this);

  //destruct
}
moveNode System::getState(){
  return moveNode{move=this->move, promote=this->promote};
} //if not used, can be deleted

void System::notifyWhite(const std::vector<Point> move){
  if(move.size() > 0){ // might not need to check
    this -> promote = std::nullopt;
    this->move = move;
    // this -> observers[0] ->notify();
  }
  this -> observers[0] ->notify();
} // no promotion
void System::notifyWhite(const std::vector<Point> move, const std::optional<char> promote){
  if(move.size() > 0 && promote){
    this -> promote = promote;
    this->move = move;
    // this -> observers[0] ->notify();
  }
  this -> observers[0] ->notify();
} 
// promotion
void System::notifyBlack(const std::vector<Point> move){
  if(move.size() > 0){
    this -> promote = std::nullopt;
    this->move = move;
    // this -> observers[1] ->notify();
  }
  this -> observers[1] ->notify();
} // no promotion
void System::notifyBlack(const std::vector<Point> move, const std::optional<char> promote){
  if(move.size() > 0 && promote){
    this -> promote = promote;
    this->move = move;
    // this -> observers[1] ->notify();
  }
  this -> observers[1] ->notify();

}
// bool System::validateGame(){
//   // one white and black king
//   int wk=0, bk=0;
//   for(std::size_t i=0; i<game.size(); ++i){
//     for(auto piece:game[i]){
//       if(i==0 || i==7){
//         // no pawns at row 1 or 8
//         if(piece == 'p' || piece == 'P') return false;
//       }
//       if(piece=='k'){
//         ++bk;
//         continue;
//       }
//       else if(piece=='K'){
//         ++wk;
//         continue;
//       }
//     }
//   }
//   if(wk!=1 || bk!=1) return false;
  
//   if(validate->inCheck(true) || validate -> inCheck(false)) return false; //either in check we negate
//   return true;
// }
void System::resetGame(){
  observers.clear();
  gameReady = false;
  validate->setTurn(true);
  whiteComp=false, blackComp=false;
  validate -> setPlayers(nullptr, nullptr);
  
  
//   return std::vector<std::vector<char>>{
// /*8*/ {'r','n','b','q','k','b','n','r'},
// /*7*/ {'p','p','p','p','p','p','p','p'},
// /*6*/ {' ','_',' ','_',' ','_',' ','_'},
// /*5*/ {'_',' ','_',' ','_',' ','_',' '},
// /*4*/ {' ','_',' ','_',' ','_',' ','_'},
// /*3*/ {'_',' ','_',' ','_',' ','_',' '},
// /*2*/ {'P','P','P','P','P','P','P','P'},
// /*1*/ {'R','N','B','Q','K','B','N','R'}
// /*      a   b   c   d   e   f   g   h    */
// };
}
// void System::gameSummary(){
//   std::cout << "Summary" << std::endl;
//   std::cout << "White: " << whiteScore << " Black: " << blackScore<< std::endl;

// }
void System::notify(){// get notified by validator to check game status, if game ends, must set gameReady back to false
  if(validate->isCheckmate(validate->getTurn())){
    if(validate->getTurn()){
      ++blackScore;
      std::cout << "Checkmate! Black wins!" << std::endl;
    }
    else{
      ++whiteScore;
      std::cout << "Checkmate! White wins!" << std::endl;
    }
    // gameSummary();
    resetGame();
    validate -> resetGame();
    return;
  }
  if(extraFeature){
    if(validate->isStalemate(validate->getTurn()) || validate->isFiftyMoveDraw() ||
      validate->isThreefoldRepetition() || validate->insufficientMaterial()){
      whiteScore += 0.5;
      blackScore += 0.5;
      std::cout << "Stalemate!" << std::endl;
      // gameSummary();
      resetGame();
      validate -> resetGame();
      return;
    }
  }
  else{
    if(validate->isStalemate(validate->getTurn())){
      whiteScore += 0.5;
      blackScore += 0.5;
      std::cout << "Stalemate!" << std::endl;
      // gameSummary();
      resetGame();
      validate -> resetGame();
      return;
    }
  }
  if(validate->getState().move.size()!=2) return;

  if(validate->inCheck(validate->getTurn())){
    if(validate->getTurn())  std::cout << "White is in check." << std::endl;
    else  std::cout << "Black is in check." << std::endl;

  }
} 
//(ie. if someone wins after the latest move, game is over)
void System::gameStart(){ //start the game, make gameReady = true
  if(validate->validSetup()){
    validate->resetRuleState(false);
    gameReady = true;
  }
  


} 
void System::resign(){ //set gameReady=false
  if(validate->getTurn()) {
    ++blackScore; //white resigned
    std::cout << "Black wins!"<<std::endl;
  }
  else {
    ++whiteScore;
    std::cout << "White wins!"<<std::endl;
  }
  //resign
  resetGame();
  validate -> resetGame();
  validate->resetRuleState(false);
} 

void System::equal(std::string &colour){ // set up the colour
  if(colour == "white")  validate->setTurn(true);
  if(colour == "black") validate->setTurn(false);
}
void System::finishSetup(){
  //Validate the final board in setup mode
  if(!validate->validSetup()){
    throw std::runtime_error{"Current setup is invalid"};
  }
  // if(validate->isStalemate(true) || validate->isStalemate(false)) throw std::runtime_error{"Stalemate"};
} 
