#include "../../include/search/alphabeta.hpp"
#include "../../include/search/negamax.hpp"
#include "../../include/search/tt.hpp"
#include "../../include/eval/evaluate.hpp"
#include "../../include/eval/nnue.hpp"
#include "../../include/movegen/move_generator.hpp"
#include <algorithm> // for std::sort, std::find_if and std::rotate
#include <cmath>
namespace AlphaBeta
{

    NNUE nnue;
    void computeLogValues() {
        for (size_t i = 1; i < 64; i++)
        {
            for (size_t j = 1; j < 64; j++)
            {
                logValues[i][j] = 0.75 + std::log(i) * std::log(j)/2.25;
            }
            
        }
    }
    // gives back a sorted vector according to the score of each Move
    std::vector<Capture> captureOrdering(Position& position, const std::vector<Move>& safeMoves, int distance, SearchInfo* searchInfo) {
        std::vector<Capture> captures;
        int captureScore;
        Capture capture;
        for (Move move: safeMoves) // filter the captures
        {
            if (move.moveFlags == MoveFlags::EN_PASSANT || position.getBoard().is_occupied(move.to)) {
                capture.move = move;
                Piece victim = position.getBoard().retrievePiece(move.to);
                Piece attacker = position.getBoard().retrievePiece(move.from);
                if (move.moveFlags == MoveFlags::EN_PASSANT) { // en passant so the victim here is just pawn
                    captureScore = SCORE_OFFSET + (10 * pieceValues[static_cast<int>(PieceType::PAWN) - 1]) - pieceValues[static_cast<int>(attacker.type) - 1];
                    capture.score = captureScore;
                    capture.isCapture = true;
                    captures.push_back(capture);
                    continue;
                }
                captureScore = SCORE_OFFSET + (10 * pieceValues[static_cast<int>(victim.type) - 1]) - pieceValues[static_cast<int>(attacker.type) - 1];
                capture.score = captureScore;
                capture.isCapture = true;
                captures.push_back(capture);
            } else {
                if (searchInfo) {
                    if (isSameMove(move, searchInfo->killerMoves[distance][0])) {
                        capture.score = KILLER1; // the killer 1 score
                    } else if (isSameMove(move, searchInfo->killerMoves[distance][1])) {
                        capture.score = KILLER2; // the killer 2 score
                    } else {
                        capture.score = searchInfo->history[static_cast<int>(position.getSideToMove())][move.from.square][move.to.square]; // else from the history heuristic
                    }
                } else {
                    capture.score = 0; // if the pointer is not set
                }
                capture.move = move;
                capture.isCapture = false;
                captures.push_back(capture);
            }
        }
        std::sort(captures.begin(), captures.end(), [] (Capture c1, Capture c2) {
            return c1.score > c2.score; // sort the vector for the most scored capture in the beginning
        });
        return captures;
    }
    std::optional<Move> bestMove(Position& position, int depth, SearchInfo& searchInfo, const std::optional<Move>& lastBest) {
        Accumulator white;
        Accumulator black;
        nnue.init(white, position, Color::WHITE);
        nnue.init(black, position, Color::BLACK);
        AccumulatorPair accumulatorPair;
        accumulatorPair.white = white;
        accumulatorPair.black = black;
        searchInfo.stack[0] = accumulatorPair;

        std::optional<Move> result;
        if (depth <= 0) return result; // no best move at depth <= 0
        Move bestMove;
        int64_t alpha = -INF; // the lower bound
        int64_t beta = INF; // the upper bound
        int64_t score = 0;
        std::vector<Move> safeMoves = MoveGenerator::pseudoSafeMoves(position); // generate the safe moves from our move generator
        if (safeMoves.empty()) return result; // no safe moves present
        std::vector<Capture> movesWithScores = captureOrdering(position, safeMoves, 0, &searchInfo);

        uint64_t hash = position.getHash(); // get the hash from the position
        Entry* entry = tt.probe(hash);
        Move moveTT;
        bool hastTTMove = false;
        if (entry) { // store everything in local variables, since recursive calls can overwrite values in the TT
            hastTTMove = true;
            moveTT = entry->bestMove;
        }
        if (lastBest.has_value()) {
            auto it = std::find_if(movesWithScores.begin(), movesWithScores.end(), [&](const Capture& c) {
                return (c.move.from.square == lastBest.value().from.square) && (c.move.to.square == lastBest.value().to.square)
                && c.move.promotion == lastBest.value().promotion; // find the lastBest in the movesWithScores
            });
            if (it != movesWithScores.end()) { // only if present in movesWithScores
                std::rotate(movesWithScores.begin(), it, it + 1); // put it in the beginning
            }
        }
        if (hastTTMove) {
            auto it = std::find_if(movesWithScores.begin(), movesWithScores.end(), [&] (const Capture& c) { // search the captures for moveTT
            return c.move.from.square == moveTT.from.square && c.move.to.square == moveTT.to.square
            && c.move.promotion == moveTT.promotion;
            });

            if (it != movesWithScores.end()) { // found the move
                std::rotate(movesWithScores.begin(), it, it + 1); // put it in beginning
            }
        }
        uint8_t i = 0;
        bool isFirst = false;
        Piece movingPiece;
        Piece capturedPiece;
        for (Capture capture: movesWithScores) {
            if (i == 0) {
                i++;
                isFirst = true;
            }
            // update the network
            movingPiece = position.getBoard().retrievePiece(capture.move.from);
            std::optional<UndoInfo> undoInfo = position.makeMove(capture.move); // make the move
            if (!undoInfo.has_value()) continue;
            capturedPiece = undoInfo.value().piece;

            nnue.update(searchInfo.stack[0], searchInfo.stack[1], capture.move, movingPiece, capturedPiece);

            if (isFirst) { // just the first move
                isFirst = false;
                // Note: here we take the negative again, because after makeMove the side has already been flipped
                // so negamax returns the score for the opponent
                score = -(alphaBeta(position, depth - 1, 1, searchInfo, -beta, -alpha));
                
            } else {
                score = -(alphaBeta(position, depth - 1, 1, searchInfo, -alpha - 1, -alpha));
                if (score < beta && score > alpha) { // the prediction was wrong so search it with full window
                    score = -(alphaBeta(position, depth - 1, 1, searchInfo, -beta, -alpha));
                }
            }

            if (score > alpha) { // update alpha and the best move
                bestMove = capture.move;
                alpha = score;
            }
            position.undoMove(capture.move, undoInfo.value()); // undo the move
            if (searchInfo.stopped) { // this depth didn't finish
                return std::nullopt;
            }
        }
        if (!searchInfo.stopped) { // if the search was not stopped
            tt.store(hash, tt.scoreToTT(alpha, 0), bestMove, depth, ScoreFlags::EXACT); // store the root position
        }
        result = bestMove;
        return result;

    }

    // Note: info abt the new params alpha and beta as compared to negamax
    // alpha: the minimum score that the side to move is already guaranteed (the lower bound)
    // beta: the maximum that the opponent allows (the upper bound)
    int64_t alphaBeta(Position& position, int depth, int distance, SearchInfo& searchInfo, int64_t alpha, int64_t beta, bool nullAllowed) {
        searchInfo.counter++; // increment the counter
        if (searchInfo.counter % 2048 == 0) {
            if (negamax::elapsedTime(searchInfo) >= searchInfo.timeBudget) {
                searchInfo.stopped = true;
            }
        }
        if (searchInfo.stopped) {
            return 0;
        }
        if (depth <= 0) {
            return quiescence(position, distance, searchInfo, alpha, beta);
        }
        uint64_t hash = position.getHash(); // get the hash from the position
        auto it = std::find_if(position.getHashHistory().begin(), position.getHashHistory().end() - 1, [=] (uint64_t h) {
            return h == hash;
        });
        if (it != (position.getHashHistory().end() - 1)) { // hash found in the history, indicating that the current position is a repetition
            return 0; // draw
        }
        Entry* entry = tt.probe(hash);
        int32_t scoreTT;
        Move moveTT;
        ScoreFlags flag;
        bool hastTTMove = false;
        if (entry) { // store everything in local variables, since recursive calls can overwrite values in the TT
            hastTTMove = true;
            scoreTT = entry->score;
            moveTT = entry->bestMove;
            flag = entry->flag;
            if (static_cast<int>(entry->depth) >= depth) {
                int64_t ttToScore = tt.ttToScore(scoreTT, distance);
                if (entry->flag == ScoreFlags::EXACT) {
                    return ttToScore;
                } else if (entry->flag == ScoreFlags::LOWER && ttToScore >= beta) {
                    return ttToScore;
                } else if (entry->flag == ScoreFlags::UPPER && ttToScore <= alpha) {
                    return ttToScore;
                }
            }
        }
        bool isPVNode = ((beta - alpha) > 1); // for LMR and PVS
        int64_t bestScore = -INF;
        int64_t score = 0;
        bool isInCheck = false;
        if (!isPVNode && depth >= 3) {
            isInCheck = position.isInCheck(); // the side to move is in check or not
        }
        bool isNull = nullAllowed &&
                    depth >= 3 &&
                    !isPVNode; // not a PV node
        if (position.getSideToMove() == Color::WHITE) {
            isNull = isNull && (nnue.forward_avx(searchInfo.stack[distance].white, searchInfo.stack[distance].black) >= beta);
        } else {
            isNull = isNull && (nnue.forward_avx(searchInfo.stack[distance].black, searchInfo.stack[distance].white) >= beta);
        }
        if (isNull && !isInCheck) {
            bool hasAtleast = false;
            // check whether the side to move has at other pieces than just pawns and king
            for (size_t i = 0; i < 64; i++)
            {
                SquareIndex sq;
                sq.square = i;
                Piece piece = position.getBoard().retrievePiece(sq);
                if (piece.color != position.getSideToMove()) continue;
                if (piece.type != PieceType::KING
                && piece.type != PieceType::PAWN
                && piece.type != PieceType::NONE) {
                    hasAtleast = true;
                    break;
                }
            }
            if (hasAtleast) {
                std::optional<UndoInfo> undoInfo = position.makeNullMove();

                // update stack of accumulators
                searchInfo.stack[distance + 1] = searchInfo.stack[distance];

                score = -(alphaBeta(position, depth - 1 - R, distance + 1, searchInfo, -beta, -beta + 1, false));
                position.undoNullMove(undoInfo.value());
                if (searchInfo.stopped) {
                    return 0;
                }
                if (score >= beta) {
                    return beta;
                }
            }
        }
        std::vector<Move> safeMoves = MoveGenerator::pseudoSafeMoves(position); // get the safe moves from the current position
        // Note: two cases, where there are no legal moves
        // 1. when the king is in check, and has no place to move
        // 2. stalemate
        if (safeMoves.empty()) {
            if (position.isInCheck()) {
                return -(MATE - distance);
            }
            return 0;
        }
        std::vector<Capture> captures = captureOrdering(position, safeMoves, distance, &searchInfo); // get the by score sorted moves (MVV-LVA)
        if (hastTTMove) {
            auto it = std::find_if(captures.begin(), captures.end(), [&] (const Capture& c) { // search the captures for moveTT
                return c.move.from.square == moveTT.from.square && c.move.to.square == moveTT.to.square
                && c.move.promotion == moveTT.promotion;
            });

            if (it != captures.end()) { // found the move
                std::rotate(captures.begin(), it, it + 1); // put it in beginning
            }
        }
        int64_t previousAlpha = alpha;
        Move bestMove;
        bool isFirst = false; // for PVS (principal variation search)
        uint8_t i = 0;
        uint8_t j = 0;
        Piece movingPiece;
        Piece capturedPiece;
        for (Capture capture: captures) {
            movingPiece = position.getBoard().retrievePiece(capture.move.from);
            std::optional<UndoInfo> undoInfo = position.makeMove(capture.move); // play the move
            bool ifReduced = (j >= 3) // not one of the first 3 moves
            && (depth >= 3)
            && !isPVNode // not a PV node
            && (!isInCheck) // not in check
            && (!capture.isCapture) // quiet moves only
            && (!isSameMove(searchInfo.killerMoves[distance][0], capture.move) && !isSameMove(searchInfo.killerMoves[distance][1], capture.move))
            && (capture.move.promotion == PieceType::NONE); // no promotions
            int r = 0;
            if (ifReduced) {
                bool isOpponentInCheck = position.isInCheck(); // is the opponent in check?
                ifReduced = ifReduced && !isOpponentInCheck; // this move should also not give check
            }
            if (i == 0) {
                i++;
                isFirst = true;
            }
            j++;
            if (!undoInfo.has_value()) continue;
            capturedPiece = undoInfo.value().piece;

            // update the network
            nnue.update(searchInfo.stack[distance], searchInfo.stack[distance + 1], capture.move, movingPiece, capturedPiece);

            if (isFirst) { // search full window for the first move (PVS)
                isFirst = false;
                // Note: main idea of negamax:
                // my score = -(my opponent's best score after my move)
                score = -(alphaBeta(position, depth - 1, distance + 1, searchInfo, -beta, -alpha));
            } else {
                if (ifReduced) { // if reduced (LMR check)
                    int tempDepth = depth;
                    if (j >= 64) {
                        j = 63; // clamp j
                    }
                    if(tempDepth >= 64) {
                        tempDepth = 63;
                    }
                    r = logValues[tempDepth][j]; // lookup the value in the table
                    if (r < 1) { // clamp the r
                        r = 1;
                    } else if (r >= (depth - 1)) {
                        r = depth - 2; // the largest allowed
                    }
                    // zero window search with reduced depth (LMR)
                    score = -(alphaBeta(position, depth - 1 - r, distance + 1, searchInfo, -alpha - 1, -alpha));
                } else {
                    // normal zero window search
                    score = -(alphaBeta(position, depth - 1, distance + 1, searchInfo, -alpha - 1, -alpha));
                }
                if (ifReduced && score > alpha) { // LMR prediction was wrong (rare but possible)
                    score = -(alphaBeta(position, depth - 1, distance + 1, searchInfo, -alpha - 1, -alpha));
                }
                if (score < beta && score > alpha) { // the move is better than expected
                    score = -(alphaBeta(position, depth - 1, distance + 1, searchInfo, -beta, -alpha));
                }
            }
            if (score >= beta) { // more than this would not be allowed by the opponent (the cutoff)
                position.undoMove(capture.move, undoInfo.value()); // undo the move
                if (!searchInfo.stopped) {
                    // the beta cutoff happened, so the real score is at least this
                    // store in our tt
                    tt.store(hash, tt.scoreToTT(beta, distance), capture.move, depth, ScoreFlags::LOWER);
                    if (!capture.isCapture // only if quite move
                    && capture.move.moveFlags != MoveFlags::EN_PASSANT // no enPassant
                    && capture.move.moveFlags != MoveFlags::PROMOTION) { // no promotion
                        if (!isSameMove(searchInfo.killerMoves[distance][0], capture.move)) {
                            searchInfo.killerMoves[distance][1] = searchInfo.killerMoves[distance][0]; // store the slot 0 move to slot 1
                            searchInfo.killerMoves[distance][0] = capture.move; // store the current quite move in slot 0
                        }
                        searchInfo.history[static_cast<int>(position.getSideToMove())][capture.move.from.square][capture.move.to.square] += depth * depth; // store the score of the current quite move in the history
                    }
                }
                return beta;
            }
            if (score > alpha) {
                alpha = score;
            }
            if (score > bestScore) {
                bestMove = capture.move; // update the best move
                bestScore = score; // update the best score
            }
            position.undoMove(capture.move, undoInfo.value());
            if (searchInfo.stopped) {
                return 0;
            }
        }
        if (searchInfo.stopped) {
            return 0;
        }
        if (bestScore <= previousAlpha) {  // no move beat the original alpha, so the score is at most this
            tt.store(hash, tt.scoreToTT(bestScore, distance), bestMove, depth, ScoreFlags::UPPER);
        } else {
            tt.store(hash, tt.scoreToTT(bestScore, distance), bestMove, depth, ScoreFlags::EXACT);
        }
        return bestScore;
    }
    int64_t quiescence(Position& position, int distance, SearchInfo& searchInfo, int64_t alpha, int64_t beta) {
        searchInfo.counter++; // increment the counter
        if (searchInfo.counter % 2048 == 0) {
            if (negamax::elapsedTime(searchInfo) >= searchInfo.timeBudget) {
                searchInfo.stopped = true;
            }
        }
        if (searchInfo.stopped) {
            return 0;
        }
        int standPat = 0;
        if (position.getSideToMove() == Color::WHITE) {
            // this is the score the side to move gets, if it doesn't capture anything
            standPat = nnue.forward_avx(searchInfo.stack[distance].white, searchInfo.stack[distance].black); // eval this position as it is
            
        } else {
            standPat = nnue.forward_avx(searchInfo.stack[distance].black, searchInfo.stack[distance].white); // eval this position as it is
        }
        int score;
        if (standPat >= beta) { // the opponent would never allow this position, so stop search exactly like the beta case in alpha beta
            return beta;
        }

        if (standPat > alpha) { // raise the alpha
            alpha = standPat;
        }

        // Note: from now on, a capture only counts if it's better than not capturing

        std::vector<Move> safeMoves = MoveGenerator::pseudoSafeMoves(position); // get the safe moves from the current position
        std::vector<Capture> captures = captureOrdering(position, safeMoves, distance); // get the sorted moves by score
        captures.erase(std::remove_if(captures.begin(), captures.end(), [](const Capture& c) { // sort out the quiet moves
            return !c.isCapture;
        }), captures.end());
        Piece movingPiece;
        Piece capturedPiece;
        for (Capture capture: captures)
        {
            movingPiece = position.getBoard().retrievePiece(capture.move.from);
            std::optional<UndoInfo> undoInfo = position.makeMove(capture.move); // play the move
            if (!undoInfo.has_value()) continue;
            capturedPiece = undoInfo.value().piece;

            // update the network
            nnue.update(searchInfo.stack[distance], searchInfo.stack[distance + 1], capture.move, movingPiece, capturedPiece);

            // my score = -(my opponent's best score after my move)
            score = -(quiescence(position, distance + 1, searchInfo, -beta, -alpha));

            if (score >= beta) { // more than this would not be allowed by the opponent (the cutoff)
                position.undoMove(capture.move, undoInfo.value()); // undo the move
                return beta;
            }
            if (score > alpha) {
                alpha = score;
            }

            position.undoMove(capture.move, undoInfo.value()); // undo the move
            if (searchInfo.stopped) {
                return 0;
            }
        }
        // that's the best the side to move can get either the standPat value or a better capture line
        return alpha;
        
    }
    bool isSameMove(const Move& move1, const Move& move2) {
        return move1.from.square == move2.from.square
        && move1.to.square == move2.to.square
        && move1.moveFlags == move2.moveFlags
        && move1.promotion == move2.promotion;
    }
}