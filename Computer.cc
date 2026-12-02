#include "Computer.h"
#include "ComputerMove.h"
#include <iostream>
#include <stdexcept>

Computer::Computer(Subject *sys, const Validate &validate, int level)
    : Subject({}), sys{sys}, validate{validate}, level{level} {
    if (sys) sys->attach(this);
}

Computer::~Computer() {
    if (sys) sys->detach(this);
}

void Computer::notify() {
    try {
        LegalMove choice = chess::chooseComputerMove(validate, validate.getTurn(), level, random);
        move = {{choice.from, choice.to}, {}};
        if (choice.promotion != 'z') move.promote = choice.promotion;
    } catch (const std::logic_error &error) {
        std::cerr << error.what() << std::endl;
        move = {};
    }
    notifyObservers();
}

moveNode Computer::getState() { return move; }
