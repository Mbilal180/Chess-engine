Chess Engine
A terminal-based chess engine written in C++ featuring a minimax AI with alpha-beta pruning, quiescence search, and full chess rule support.

Features

AI opponent using minimax with alpha-beta pruning (3-ply default)
Quiescence search (5-ply cap) to avoid horizon-effect blunders
MVV-LVA move ordering for faster pruning (Most Valuable Victim – Least Valuable Attacker)
Full chess rules — en passant, castling (with through-check validation), pawn promotion with piece choice
50-move draw rule
Blunder detection — engine annotates your move as BEST / GOOD / BLUNDER and shows what it would have played
Coloured terminal board — white pieces in cyan, black in red, alternating square backgrounds


Build
Requires a C++17 compiler.
bashg++ -std=c++17 -O2 -o chess chess_engine.cpp
./chess
On Windows (MinGW):
bashg++ -std=c++17 -O2 -o chess.exe chess_engine.cpp
chess.exe

How to Play
Moves use algebraic notation: from-square + to-square, e.g. e2e4, g1f3, e1g1 (kingside castle).
WHITE turn (e.g. e2e4): e2e4
Analysis: e2e4 was !! BEST
When a pawn reaches the back rank you will be prompted:
Pawn promotion! Choose piece (Q/R/B/N): Q
Type exit at any time to quit.

Project Structure
chess_engine.cpp   — single-file implementation
README.md
Key components
ComponentDescriptionBoard8×8 grid of Piece*, copy constructor for search treecanPieceMovePseudo-legal move generation for all piece typesisInCheckChecks if a side's king is under attackhasAnyLegalMoveStalemate / checkmate detectionevaluateMaterial + pawn-table + center control + mobilityquiescenceCapture-only search at leaf nodes (depth cap 5)minimaxAlpha-beta with MVV-LVA ordered movesgetBestMoveRoot search; returns best move + score for annotation

Chess Rules Implemented

Pawn: single push, double push, diagonal capture, en passant, promotion (Q/R/B/N)
Knight, Bishop, Rook, Queen, King: standard movement
Castling: kingside and queenside — blocked if king is in check, passes through check, or rook/king has moved
50-move draw rule
Stalemate and checkmate detection


Known Limitations

No threefold repetition detection
No insufficient material draw detection
Human vs human not supported (both sides use the same input loop)
No transposition table — search speed could be improved significantly


License
MIT
