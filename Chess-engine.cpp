#include <iostream>
#include <vector>
#include <string>
#include <cmath>
#include <algorithm>
#include <cctype>
#include <cstdlib>

#define RESET   "\033[0m"
#define RED     "\033[31m"
#define CYAN    "\033[36m"
#define BG_W    "\033[47m"
#define BG_B    "\033[40m"
#define BOLD    "\033[1m"
#define GOLD    "\033[33m"
#define GREEN   "\033[32m"
#define YELLOW  "\033[33m"

using namespace std;

void clearScreen() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

struct Move {
    int fromR, fromC, toR, toC;
    bool operator==(const Move& o) const { return fromR==o.fromR && fromC==o.fromC && toR==o.toR && toC==o.toC; }
    bool isValid() const { return fromR!=-1; }
};

struct Piece { char type; bool isWhite; bool hasMoved; };

// -----------------------------------------------------------------------
//  Piece value helper used by MVV-LVA move ordering
// -----------------------------------------------------------------------
int pieceValue(char type) {
    switch(toupper(type)) {
        case 'P': return 100;
        case 'N': return 320;
        case 'B': return 320;
        case 'R': return 500;
        case 'Q': return 900;
        case 'K': return 20000;
    }
    return 0;
}

class Board {
public:
    Piece* board[8][8];
    Move lastMove = {-1,-1,-1,-1};

    Board() { for(int r=0;r<8;r++) for(int c=0;c<8;c++) board[r][c]=nullptr; }

    Board(const Board& other) {
        for(int r=0;r<8;r++)
            for(int c=0;c<8;c++)
                board[r][c] = other.board[r][c]
                    ? new Piece{other.board[r][c]->type, other.board[r][c]->isWhite, other.board[r][c]->hasMoved}
                    : nullptr;
        lastMove = other.lastMove;
    }

    ~Board(){ for(int r=0;r<8;r++) for(int c=0;c<8;c++) delete board[r][c]; }

    void initBoard(){
        for(int i=0;i<8;i++){
            board[1][i] = new Piece{'P', true,  false};
            board[6][i] = new Piece{'P', false, false};
        }
        char p[]={'R','N','B','Q','K','B','N','R'};
        for(int i=0;i<8;i++){
            board[0][i] = new Piece{p[i], true,  false};
            board[7][i] = new Piece{p[i], false, false};
        }
    }

    void printBoard(){
        cout << "\n     a  b  c  d  e  f  g  h\n";
        for(int r=7;r>=0;r--){
            cout << " " << r+1 << " ";
            for(int c=0;c<8;c++){
                string bg = ((r+c)%2==1) ? BG_W : BG_B;
                cout << bg << " ";
                if(board[r][c]){
                    string color = board[r][c]->isWhite ? CYAN : RED;
                    cout << BOLD << color << board[r][c]->type << RESET << bg << " ";
                } else cout << "  ";
                cout << RESET;
            }
            cout << " " << r+1 << "\n";
        }
        cout << "     a  b  c  d  e  f  g  h\n\n";
    }

    bool isPathClear(int fR,int fC,int tR,int tC){
        int dR = (tR==fR) ? 0 : (tR>fR ? 1 : -1);
        int dC = (tC==fC) ? 0 : (tC>fC ? 1 : -1);
        int r=fR+dR, c=fC+dC;
        while(r!=tR || c!=tC){ if(board[r][c]) return false; r+=dR; c+=dC; }
        return true;
    }

    bool canPieceMove(int fR,int fC,int tR,int tC){
        if(fR<0||fR>7||fC<0||fC>7||tR<0||tR>7||tC<0||tC>7) return false;
        Piece* p = board[fR][fC];
        Piece* target = board[tR][tC];
        if(!p) return false;
        if(target && target->isWhite == p->isWhite) return false;

        int dR = tR-fR, dC = tC-fC;
        char type = toupper(p->type);

        if(type=='P'){
            int dir = p->isWhite ? 1 : -1;
            // Normal forward push
            if(dC==0 && dR==dir && !target) return true;
            // Double push from starting rank
            if(dC==0 && dR==2*dir && !target && !board[fR+dir][fC]
               && ((p->isWhite && fR==1) || (!p->isWhite && fR==6))) return true;
            // Diagonal capture
            if(abs(dC)==1 && dR==dir && target) return true;
            // ---------------------------------------------------------------
            // (en passant): also verify the captured pawn is opponent's
            // ---------------------------------------------------------------
            if(abs(dC)==1 && dR==dir && !target
               && lastMove.toC==tC && lastMove.toR==fR){
                Piece* lp = board[lastMove.toR][lastMove.toC];
                if(lp && toupper(lp->type)=='P'
                   && lp->isWhite != p->isWhite          // must be opponent's pawn
                   && abs(lastMove.fromR-lastMove.toR)==2)
                    return true;
            }
            return false;
        }
        if(type=='N') return (abs(dR)==2&&abs(dC)==1)||(abs(dR)==1&&abs(dC)==2);
        if(type=='R') return (dR==0||dC==0) && isPathClear(fR,fC,tR,tC);
        if(type=='B') return (abs(dR)==abs(dC)) && isPathClear(fR,fC,tR,tC);
        if(type=='Q') return (dR==0||dC==0||abs(dR)==abs(dC)) && isPathClear(fR,fC,tR,tC);

        if(type=='K'){
            // Normal king move (1 square any direction)
            if(abs(dR)<=1 && abs(dC)<=1) return true;

            // -------------------------------------------------------------------
            //  (castling): king must not be in check, must not pass through
            // an attacked square, and must not land on an attacked square.
            // -------------------------------------------------------------------
            if(!p->hasMoved && dR==0 && abs(dC)==2){
                int rookC  = (tC > fC) ? 7 : 0;
                Piece* rk  = board[fR][rookC];
                if(!rk || rk->hasMoved) return false;
                if(!isPathClear(fR,fC,fR,rookC)) return false;

                // King must not currently be in check
                if(isInCheck(p->isWhite)) return false;

                // King must not pass through a checked square
                int step = (tC > fC) ? 1 : -1;
                int midC = fC + step;
                Board midBoard(*this);
                midBoard.board[fR][midC]  = midBoard.board[fR][fC];
                midBoard.board[fR][fC]    = nullptr;
                if(midBoard.isInCheck(p->isWhite)) return false;

                // Landing square check is handled by the caller (isInCheck after makeMove)
                return true;
            }
        }
        return false;
    }

    bool isInCheck(bool white){
        int kR=-1, kC=-1;
        for(int r=0;r<8;r++)
            for(int c=0;c<8;c++)
                if(board[r][c] && board[r][c]->isWhite==white && toupper(board[r][c]->type)=='K')
                    { kR=r; kC=c; }
        if(kR==-1) return false;
        for(int r=0;r<8;r++)
            for(int c=0;c<8;c++)
                if(board[r][c] && board[r][c]->isWhite!=white)
                    if(canPieceMove(r,c,kR,kC)) return true;
        return false;
    }

    bool hasAnyLegalMove(bool white){
        for(int r=0;r<8;r++) for(int c=0;c<8;c++)
            if(board[r][c] && board[r][c]->isWhite==white)
                for(int tr=0;tr<8;tr++) for(int tc=0;tc<8;tc++)
                    if(canPieceMove(r,c,tr,tc)){
                        Board temp(*this); temp.makeMove({r,c,tr,tc});
                        if(!temp.isInCheck(white)) return true;
                    }
        return false;
    }

    // Returns true if the move was a pawn promotion (so caller can ask for piece choice)
    bool makeMove(Move m, char promoPiece='Q'){
        Piece* p = board[m.fromR][m.fromC];
        if(!p) return false;

        // En passant capture: remove the captured pawn
        if(toupper(p->type)=='P' && abs(m.fromC-m.toC)==1 && !board[m.toR][m.toC]){
            delete board[m.fromR][m.toC];
            board[m.fromR][m.toC] = nullptr;
        }

        // Castling: move the rook
        if(toupper(p->type)=='K' && abs(m.fromC-m.toC)==2){
            int rkFromC = (m.toC > m.fromC) ? 7 : 0;
            int rkToC   = (m.toC > m.fromC) ? 5 : 3;
            board[m.fromR][rkToC]  = board[m.fromR][rkFromC];
            board[m.fromR][rkFromC] = nullptr;
            if(board[m.fromR][rkToC]) board[m.fromR][rkToC]->hasMoved = true;
        }

        // Move the piece
        if(board[m.toR][m.toC]) delete board[m.toR][m.toC];
        board[m.toR][m.toC]   = p;
        board[m.fromR][m.fromC] = nullptr;
        p->hasMoved = true;

        // ---------------------------------------------------------------
        // (promotion): use the caller-supplied piece, default Queen
        // ---------------------------------------------------------------
        if(toupper(p->type)=='P' && (m.toR==7 || m.toR==0)){
            p->type = toupper(promoPiece);
            return true; // signal that promotion occurred
        }
        lastMove = m;
        return false;
    }
};

// -----------------------------------------------------------------------
// Evaluation with positional heuristics
// -----------------------------------------------------------------------
int evaluate(Board &b){
    int score=0, centerControl=0, mobility=0;

    int pawnTable[8][8]={
        { 0, 0, 0, 0, 0, 0, 0, 0},
        { 5, 5, 5, 5, 5, 5, 5, 5},
        { 1, 1, 2, 3, 3, 2, 1, 1},
        { 0, 0, 0, 2, 2, 0, 0, 0},
        { 0, 0, 0, 1, 1, 0, 0, 0},
        { 0, 0,-1,-2,-2,-1, 0, 0},
        { 0, 0,-5,-5,-5,-5, 0, 0},
        { 0, 0, 0, 0, 0, 0, 0, 0}
    };

    for(int r=0;r<8;r++){
        for(int c=0;c<8;c++){
            if(!b.board[r][c]) continue;
            Piece* p = b.board[r][c];
            char t = toupper(p->type);
            int v = pieceValue(t);
            if(t=='P') v += pawnTable[r][c];
            score += p->isWhite ? v : -v;

            if(r>=3 && r<=4 && c>=3 && c<=4)
                centerControl += p->isWhite ? 10 : -10;

            int moves=0;
            for(int tr=0;tr<8;tr++) for(int tc=0;tc<8;tc++)
                if(b.canPieceMove(r,c,tr,tc)) moves++;
            mobility += p->isWhite ? moves : -moves;
        }
    }
    return score + centerControl + mobility;
}

// -----------------------------------------------------------------------
//  MVV-LVA move ordering score
// -----------------------------------------------------------------------
int moveOrderScore(Board &b, Move m){
    if(!b.board[m.toR][m.toC]) return 0;
    int victim   = pieceValue(b.board[m.toR][m.toC]->type);
    int attacker = pieceValue(b.board[m.fromR][m.fromC]->type);
    return victim * 10 - attacker; // high = capture queen with pawn, etc.
}

// -----------------------------------------------------------------------
// FIX 6: Quiescence search with depth cap (no more infinite recursion)
// -----------------------------------------------------------------------
int quiescence(Board &b, bool whiteTurn, int alpha, int beta, int qdepth=0){
    int standPat = evaluate(b);
    if(qdepth >= 5) return standPat; // depth cap

    if(whiteTurn){
        if(standPat >= beta) return beta;
        alpha = max(alpha, standPat);
    } else {
        if(standPat <= alpha) return alpha;
        beta = min(beta, standPat);
    }

    for(int r=0;r<8;r++) for(int c=0;c<8;c++)
        if(b.board[r][c] && b.board[r][c]->isWhite==whiteTurn)
            for(int tr=0;tr<8;tr++) for(int tc=0;tc<8;tc++)
                if(b.board[tr][tc] && b.board[tr][tc]->isWhite!=whiteTurn)
                    if(b.canPieceMove(r,c,tr,tc)){
                        Board temp(b); temp.makeMove({r,c,tr,tc});
                        if(!temp.isInCheck(whiteTurn)){
                            int score = quiescence(temp, !whiteTurn, alpha, beta, qdepth+1);
                            if(whiteTurn){ alpha=max(alpha,score); if(alpha>=beta) return beta; }
                            else         { beta =min(beta, score); if(beta<=alpha) return alpha; }
                        }
                    }
    return whiteTurn ? alpha : beta;
}

// -----------------------------------------------------------------------
// 
// FIX 7: MVV-LVA sorting replaces binary capture sort
// -----------------------------------------------------------------------
int minimax(Board &b, int depth, bool whiteTurn, int alpha, int beta){
    if(depth==0 || !b.hasAnyLegalMove(whiteTurn))
        return quiescence(b, whiteTurn, alpha, beta);

    vector<Move> moves;
    for(int r=0;r<8;r++) for(int c=0;c<8;c++)
        if(b.board[r][c] && b.board[r][c]->isWhite==whiteTurn)
            for(int tr=0;tr<8;tr++) for(int tc=0;tc<8;tc++)
                if(b.canPieceMove(r,c,tr,tc))
                    moves.push_back({r,c,tr,tc});

    Board &bref = b;
    sort(moves.begin(), moves.end(), [&bref](Move a, Move mv){
        return moveOrderScore(bref,a) > moveOrderScore(bref,mv);
    });

    if(whiteTurn){
        int maxEval = -1000000;
        for(auto m : moves){
            Board temp(b); temp.makeMove(m);
            if(!temp.isInCheck(true)){
                int val = minimax(temp, depth-1, false, alpha, beta);
                maxEval = max(maxEval,val); alpha = max(alpha,val);
                if(beta<=alpha) break;
            }
        }
        return maxEval;
    } else {
        int minEval = 1000000;
        for(auto m : moves){
            Board temp(b); temp.makeMove(m);
            if(!temp.isInCheck(false)){
                int val = minimax(temp, depth-1, true, alpha, beta);
                minEval = min(minEval,val); beta = min(beta,val);
                if(beta<=alpha) break;
            }
        }
        return minEval;
    }
}

pair<Move,int> getBestMove(Board &b, bool whiteTurn, int depth){
    Move bestMove={-1,-1,-1,-1};
    int bestScore = whiteTurn ? -1000000 : 1000000;

    vector<Move> moves;
    for(int r=0;r<8;r++) for(int c=0;c<8;c++)
        if(b.board[r][c] && b.board[r][c]->isWhite==whiteTurn)
            for(int tr=0;tr<8;tr++) for(int tc=0;tc<8;tc++)
                if(b.canPieceMove(r,c,tr,tc))
                    moves.push_back({r,c,tr,tc});

    Board &bref = b;
    sort(moves.begin(), moves.end(), [&bref](Move a, Move mv){
        return moveOrderScore(bref,a) > moveOrderScore(bref,mv);
    });

    for(auto m : moves){
        Board temp(b); temp.makeMove(m);
        if(!temp.isInCheck(whiteTurn)){
            int val = minimax(temp, depth-1, !whiteTurn, -1000000, 1000000);
            if(whiteTurn ? val>bestScore : val<bestScore){ bestScore=val; bestMove=m; }
        }
    }
    return {bestMove, bestScore};
}

// -----------------------------------------------------------------------
// 50-move rule draw detection
// -----------------------------------------------------------------------
bool isFiftyMoveDraw(int halfMoveClock){ return halfMoveClock >= 100; } // 100 half-moves = 50 full moves

int main() {
    Board game;
    game.initBoard();
    bool whiteTurn = true;
    string lastAnalysis = "Ready.";
    int searchDepth = 3;

    // track half-move clock for 50-move rule
    int halfMoveClock = 0;

    while(true){
        clearScreen();
        cout << GOLD << BOLD << "=== CHESS ENGINE ===" << RESET << endl;
        game.printBoard();

        bool inCheck = game.isInCheck(whiteTurn);
        bool canMove = game.hasAnyLegalMove(whiteTurn);

        if(inCheck && !canMove){
            cout << RED << BOLD << "CHECKMATE! " << (whiteTurn ? "BLACK WINS" : "WHITE WINS") << RESET << endl;
            break;
        } else if(!inCheck && !canMove){
            cout << YELLOW << BOLD << "STALEMATE! Draw." << RESET << endl;
            break;
        } else if(inCheck){
            cout << RED << BOLD << "CHECK!" << RESET << endl;
        }

        // FIX 8: 50-move rule
        if(isFiftyMoveDraw(halfMoveClock)){
            cout << YELLOW << BOLD << "DRAW by 50-move rule." << RESET << endl;
            break;
        }

        cout << BOLD << "Analysis: " << RESET << lastAnalysis << endl;

        string input;
        cout << (whiteTurn ? CYAN : RED) << BOLD
             << (whiteTurn ? "WHITE" : "BLACK") << RESET << " turn (e.g. e2e4): ";
        cin >> input;
        if(input == "exit") break;
        if(input.length() != 4) { lastAnalysis = "Bad format. Use e2e4 style."; continue; }

        Move m = { input[1]-'1', input[0]-'a', input[3]-'1', input[2]-'a' };

        if(!game.canPieceMove(m.fromR, m.fromC, m.toR, m.toC)){
            lastAnalysis = "Invalid move.";
            continue;
        }

        Board test(game); test.makeMove(m);
        if(test.isInCheck(whiteTurn)){
            lastAnalysis = "Illegal: your king would be in check.";
            continue;
        }

        // ---------------------------------------------------------------
        //  getBestMove is now called AFTER the human move (only once
        // per turn, for annotation only — not before input every loop)
        // ---------------------------------------------------------------
        pair<Move,int> best = getBestMove(game, whiteTurn, searchDepth);

        // Blunder detection
        Board afterMove(game); afterMove.makeMove(m);
        int diff = whiteTurn
            ? (best.second - evaluate(afterMove))
            : (evaluate(afterMove) - best.second);

        string rating;
        if     (diff <= 50)  rating = string(GREEN)  + "!! BEST"    + RESET;
        else if(diff <= 150) rating = string(CYAN)   + "! GOOD"     + RESET;
        else                 rating = string(RED)    + "?? BLUNDER" + RESET;

        lastAnalysis = input + " was " + rating;
        if(diff > 50 && best.first.isValid()){
            Move b2 = best.first;
            string bStr = string(1, char('a'+b2.fromC)) + to_string(b2.fromR+1)
                        + string(1, char('a'+b2.toC))   + to_string(b2.toR+1);
            lastAnalysis += "\n Engine preferred: " + string(GREEN) + bStr + RESET;
        }

        // ---------------------------------------------------------------
        //  Pawn promotion — ask the player what piece they want
        // ---------------------------------------------------------------
        Piece* moving = game.board[m.fromR][m.fromC];
        char promoPiece = 'Q';
        if(moving && toupper(moving->type)=='P' && (m.toR==7 || m.toR==0)){
            cout << "Pawn promotion! Choose piece (Q/R/B/N): ";
            string pc; cin >> pc;
            if(!pc.empty()) {
                char ch = toupper(pc[0]);
                if(ch=='Q'||ch=='R'||ch=='B'||ch=='N') promoPiece = ch;
            }
        }

        // FIX 8: update half-move clock
        bool isCapture = (game.board[m.toR][m.toC] != nullptr);
        bool isPawn    = (moving && toupper(moving->type)=='P');
        halfMoveClock = (isCapture || isPawn) ? 0 : halfMoveClock + 1;

        game.makeMove(m, promoPiece);
        whiteTurn = !whiteTurn;
    }

    return 0;
}