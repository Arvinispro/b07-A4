#include "ComputerMove.h"
#include "Moves.h"
#include <algorithm>
#include <bitset>
#include <cctype>
#include <optional>
#include <stdexcept>
#include <vector>

namespace chess {
namespace {

std::optional<Point> captureSquare(const ChessPosition &position, const LegalMove &move) {
    if (Moves::isPiece(position.at(move.to))) return move.to;
    char piece = position.at(move.from);
    if ((piece == 'P' || piece == 'p') && move.from.col != move.to.col) {
        return Point{move.from.row, move.to.col}; // en passant
    }
    return std::nullopt;
}

int countExposedPieces(const ChessPosition &position, bool white) {
    std::bitset<64> threatened;
    for (const LegalMove &reply : position.legalMoves(!white)) {
        if (auto square = captureSquare(position, reply)) {
            threatened.set((square->row - 1) * 8 + square->col - 'a');
        }
    }
    return static_cast<int>(threatened.count());
}

int pieceValue(char piece) {
    switch (std::tolower(piece)) {
        case 'p': return 100;
        case 'n': return 320;
        case 'b': return 330;
        case 'r': return 500;
        case 'q': return 900;
        default: return 0;
    }
}

// Material dominates. Small bonuses encourage advancing pawns and developing minor pieces.
int evaluate(const ChessPosition &position, bool white) {
    int score = 0;
    for (int row = 1; row <= 8; ++row) {
        for (char col = 'a'; col <= 'h'; ++col) {
            char piece = position.at({row, col});
            if (!Moves::isPiece(piece)) continue;
            bool isWhite = Moves::isWhite(piece);
            int value = pieceValue(piece);
            int centerFile = std::min(col - 'a', 'h' - col);
            switch (std::tolower(piece)) {
                case 'p':
                    value += 2 * (isWhite ? row - 2 : 7 - row) + centerFile;
                    break;
                case 'n': case 'b':
                    value += 3 * (centerFile + std::min(row - 1, 8 - row));
                    break;
            }
            score += isWhite == white ? value : -value;
        }
    }
    return score;
}

// Search promotions and profitable captures early so alpha-beta can cut off more branches.
int movePriority(const ChessPosition &position, const LegalMove &move) {
    int priority = pieceValue(move.promotion);
    if (auto captured = captureSquare(position, move)) {
        priority += 10 * pieceValue(position.at(*captured)) - pieceValue(position.at(move.from));
    }
    return priority;
}

void orderMoves(const ChessPosition &position, std::vector<LegalMove> &moves) {
    std::stable_sort(moves.begin(), moves.end(), [&](const LegalMove &a, const LegalMove &b) {
        return movePriority(position, a) > movePriority(position, b);
    });
}

constexpr int mateScore = 100000;
constexpr int searchDepth = 3;
constexpr int infinity = mateScore + searchDepth + 1;

// Negamax form of minimax: each side scores the same position from its own perspective.
int minimax(const ChessPosition &position, bool white, int depth, int alpha, int beta) {
    if (depth == 0) {
        if (position.hasAnyLegalMove(white)) return evaluate(position, white);
        return position.inCheck(white) ? -mateScore : 0;
    }

    auto moves = position.legalMoves(white);
    if (moves.empty()) return position.inCheck(white) ? -mateScore - depth : 0;
    orderMoves(position, moves);
    int best = -infinity;
    for (const LegalMove &move : moves) {
        int score = -minimax(position.after(move), !white, depth - 1, -beta, -alpha);
        best = std::max(best, score);
        alpha = std::max(alpha, score);
        if (alpha >= beta) break;
    }
    return best;
}

LegalMove bestSearchMove(const ChessPosition &position, bool white, std::vector<LegalMove> moves,
                         std::mt19937 &random) {
    std::shuffle(moves.begin(), moves.end(), random);
    orderMoves(position, moves);
    LegalMove bestMove = moves.front();
    int best = -infinity;
    for (const LegalMove &move : moves) {
        int score = -minimax(position.after(move), !white, searchDepth - 1, -infinity, -best);
        if (score > best) {
            best = score;
            bestMove = move;
        }
    }
    return bestMove;
}

LegalMove randomMove(const std::vector<LegalMove> &moves, std::mt19937 &random) {
    std::uniform_int_distribution<std::size_t> pick(0, moves.size() - 1);
    return moves[pick(random)];
}

}

LegalMove chooseComputerMove(const Validate &validate, bool white, int level, std::mt19937 &random) {
    if (level < 1 || level > 4) throw std::invalid_argument{"level must be 1, 2, 3 or 4"};
    const ChessPosition position = validate.position();
    const auto moves = position.legalMoves(white);
    if (moves.empty()) throw std::logic_error{"No legal moves"};
    if (level == 1) return randomMove(moves, random);
    if (level == 4) return bestSearchMove(position, white, moves, random);

    std::vector<LegalMove> mates;
    std::vector<LegalMove> choices;
    std::vector<LegalMove> capturesOrChecks;
    int fewestExposed = 0;
    for (const LegalMove &move : moves) {
        const ChessPosition after = position.after(move);
        bool givesCheck = after.inCheck(!white);
        if (givesCheck && !after.hasAnyLegalMove(!white)) {
            mates.push_back(move);
            continue;
        }
        if (level == 3) {
            int exposed = countExposedPieces(after, white);
            if (choices.empty() || exposed < fewestExposed) {
                fewestExposed = exposed;
                choices.clear();
                capturesOrChecks.clear();
            }
            if (exposed > fewestExposed) continue;
        }
        choices.push_back(move);
        if (captureSquare(position, move) || givesCheck) capturesOrChecks.push_back(move);
    }
    if (!mates.empty()) return randomMove(mates, random);
    return randomMove(capturesOrChecks.empty() ? choices : capturesOrChecks, random);
}

}
