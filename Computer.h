#ifndef COMPUTER_H
#define COMPUTER_H
#include "Subject.h"
#include "Moves.h"
#include <random>

class Validate;

class Computer : public Subject, public Observer, public Moves {
    Subject *sys;
    const Validate &validate;
    int level;
    std::mt19937 random{std::random_device{}()};
    moveNode move;

public:
    Computer(Subject *sys, const Validate &validate, int level);
    ~Computer() override;
    void notify() override;
    moveNode getState() override;
};
#endif
