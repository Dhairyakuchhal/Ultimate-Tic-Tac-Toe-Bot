#include <bits/stdc++.h>
#include<random>
#include <cstdint>
using namespace std;
typedef long long ll;



static std::array<float,10000001> sqrtLog{};
static std::array<float,1000001> invSqrt{};

class Timer{
    public:
        Timer(){
            m_StartPoint = std::chrono::high_resolution_clock::now();
        }
        ~Timer(){
            Stop();
        }
        void Stop(){
            auto m_EndPoint=std::chrono::high_resolution_clock::now();
            auto start=std::chrono::time_point_cast<std::chrono::microseconds>(m_StartPoint).time_since_epoch().count();
            auto end=std::chrono::time_point_cast<std::chrono::microseconds>(m_EndPoint).time_since_epoch().count();
            auto duration = end-start;
            float durms=duration*0.001;
            std::cout<<duration<<" us("<<durms<<" ms)\n";
        }
    private:
        std::chrono::time_point<std::chrono::high_resolution_clock> m_StartPoint;

};

/*
int getRand(int max) {
    return (rand()*max)>>31;
}
*/

/*
static std::mt19937 rng(std::random_device{}());
int getRand(int max) {
    return std::uniform_int_distribution<int>(0, max)(rng);
}
*/
struct Xoshiro256ss {
    uint64_t s[4];

    static uint64_t rotl(const uint64_t x, int k) {
        return (x << k) | (x >> (64 - k));
    }

    Xoshiro256ss(uint64_t seed = 1) {
        std::seed_seq seq{seed, seed+1, seed+2, seed+3};
        seq.generate(s, s + 4);
    }

    uint64_t next() {
        const uint64_t result = rotl(s[1] * 5, 7) * 9;
        const uint64_t t = s[1] << 17;

        s[2] ^= s[0];
        s[3] ^= s[1];
        s[1] ^= s[2];
        s[0] ^= s[3];

        s[2] ^= t;
        s[3] = rotl(s[3], 45);

        return result;
    }
    using result_type = uint32_t;
    static constexpr result_type min() { return 0; }
    static constexpr result_type max() { return UINT32_MAX; }
    result_type operator()() {
    return next();  // or however your generator returns a number
    }
};
// Global or thread-local RNG instance
static Xoshiro256ss rng;
int getRand(int max) {
    
    std::uniform_int_distribution<int> dist(0, max);
    return dist(rng);
}

struct Move {
    int boardInd;
    int moveRow;
    int moveCol;

    Move(int b, int r, int c) : boardInd(b), moveRow(r), moveCol(c) {}

    bool operator==(const Move& other) const {
        return boardInd == other.boardInd && moveRow == other.moveRow && moveCol == other.moveCol;
    }
};

class Board {
public:
    bool validMove(const int& moveRow, const int& moveCol) const {
        int idx=2*(3*moveRow+moveCol);
        if (!state) return false;
        return (moveRow>=0)&&(moveRow<3)&&(moveCol>=0)&&(moveCol<3)&&(!(board&(1<<idx)))&&(!(board&(1<<(idx+1))));
    }

    void displayState() const {
        for (int i = 0; i < 3; i++) {
            for (int j = 0; j < 3; j++) {
                cout <<getCell(3*i+j);
                if (j < 2) {cout << " | ";}
            }
            cout << "\n";
            if (i < 2) {cout << "---------\n";}
        }
        cout<<"\n\n";
    }
    
    void makeMove(const char& winner, const Move& move) {
        int idx= 2 * (3 * move.moveRow + move.moveCol);
        if(validMove(move.moveRow,move.moveCol)){
        switch(winner){
            case 'X': board|=(1<<(idx + 1)); xboard|=(1<<(idx>>1));eboard &= ~(1 << (idx / 2)); break;
            case 'O': board|=(1<<idx);oboard|=(1<<(idx>>1)); eboard &= ~(1 << (idx / 2));break;
            case '*': board|=(1<<idx);
                    board|=(1<<(idx+1)); sboard|=(1<<(idx>>1)); eboard &= ~(1 << (idx / 2));break;
        }
        boardMoveCount++;
        isGameOver();
        }
    }


    uint16_t getEmptyCells() const {
        return eboard;
    }

    char isGameOver() {

        // Check if either player has won
        for (auto mask : WIN_MASKS) {
            if ((xboard & mask) == mask) {
                state = false;
                winner = 'X';
                return 'X';
            }
            if ((oboard & mask) == mask) {
                state = false;
                winner = 'O';
                return 'O';
            }
        }

        // Check for draw
        if (boardMoveCount == 9) {
            state = false;
            winner = '*';
            return '*';
        }

        return '-'; // Game not over
    }


    bool isActive() const { return state; }
    char getWinner() const { return winner; }
    int getMoveCount() const {return boardMoveCount;}



private:
    uint32_t board;
    uint16_t xboard;
    uint16_t oboard;
    uint16_t sboard;
    uint16_t eboard=0b111111111;
    int boardMoveCount = 0;
    bool state = true;
    char winner = '-';


    static constexpr uint16_t WIN_MASKS[8] = {
        0b000000111, // Row 0
        0b000111000, // Row 1
        0b111000000, // Row 2
        0b001001001, // Col 0
        0b010010010, // Col 1
        0b100100100, // Col 2
        0b100010001, // Diag
        0b001010100  // Anti-diag
    };

    char getCell(const int& ind) const {
        bool o = board& 1<<(2 * ind);
        bool x = board& 1<<(2 * ind + 1);
        if (!x && !o) return '.';
        if (x && !o)  return 'X';
        if (!x && o)  return 'O';
        return '*';
    }
};

class gameState {
public:
    
    gameState() : moveCount(0), AllBoards(9), centralBoard(), lastMove(std::nullopt) {}
    
    bool isActive() const {
        return centralBoard.isActive();
    }
    int getMoveCount() const{
        return centralBoard.getMoveCount();
    }
    char getWinner()const {
        return centralBoard.getWinner();
    }
    
    char getCurrentPlayer() const {
        return (moveCount % 2) ? 'O' : 'X';
    }



    vector<Move> legalMoveGenerator() const {
        vector<Move> legalMoves;

        auto extractMoves = [&](int boardIdx) {
            const auto& board = AllBoards[boardIdx];
            int empty = board.getEmptyCells();
            while(empty){
                int ind=__builtin_ffs(empty)-1;
                int r=ind/3,c=ind%3;
                legalMoves.emplace_back(boardIdx,r,c);
                empty &= (empty - 1);
            }
        };

        if (lastMove.has_value()) {
            int targetBoard = 3 * lastMove->moveRow + lastMove->moveCol;
            if (AllBoards[targetBoard].isActive()) {
                legalMoves.reserve(__builtin_popcount(AllBoards[targetBoard].getEmptyCells()));
                extractMoves(targetBoard);
                return legalMoves;
            }
        }

        legalMoves.reserve(81); 
        for (int b = 0; b < 9; ++b) {
            if (AllBoards[b].isActive()) {
                extractMoves(b);
            }
        }

        return legalMoves;
    }


    void makeMove(const Move& m)  {
        AllBoards[m.boardInd].makeMove(((moveCount%2)?('O'):('X')), m);

        if (AllBoards[m.boardInd].getWinner() == getCurrentPlayer()) {
            centralBoard.makeMove(((moveCount%2)?('O'):('X')), Move(0, m.boardInd / 3, m.boardInd % 3));
        }
        else if(AllBoards[m.boardInd].getWinner()=='*'){
            centralBoard.makeMove('*', Move(0, m.boardInd / 3, m.boardInd % 3));           
        }
        lastMove = m;
        moveCount++;
    }

    void displayState() const {
        for(int i=0; i<9; i++){
            cout<<"Board # "<<i<<'\n';
            AllBoards[i].displayState();
        }

        cout<<"Central Board: \n";
        centralBoard.displayState();
    }

private:
    int moveCount;
    vector<Board> AllBoards;
    Board centralBoard;
    optional<Move> lastMove; // NEW: track last move for board redirection
};

struct MCTSNode {
    MCTSNode(gameState state, vector<shared_ptr<MCTSNode>> children, Move moveTaken, MCTSNode* parent)
        : state(state), children(children), moveTaken(moveTaken), parent(parent), visits(0), wins(0) {}
    
    gameState state;
    vector<shared_ptr<MCTSNode>> children;
    Move moveTaken;
    MCTSNode* parent;

    int visits;
    float wins;
    const int numLegal=(state.legalMoveGenerator()).size();

    float getUtility() {


        if (visits == 0)
            return std::numeric_limits<float>::infinity();

        float exploitation = wins /visits;
        float exploration = sqrtLog[parent->visits] * invSqrt[visits];

        return exploitation + exploration;
    }

        bool isTerminal() const {
            return !state.isActive();
        }

        bool isFullyExpanded() const {
            return children.size() == numLegal;
        }

        bool isLeaf() const {
            return (children.empty() && isFullyExpanded());
        }
    };

class MCTS {
public:
    shared_ptr<MCTSNode> rootNode;

    Move search(gameState state, int iterations) {
        rootNode = make_shared<MCTSNode>(state, vector<shared_ptr<MCTSNode>>{}, Move(-1, -1, -1), nullptr);
        rootNode->children.reserve(rootNode->numLegal);
        for (int i = 0; i < iterations; i++) {
            MCTSNode* leaf = expand(select(rootNode.get()));
            float result = simulate(leaf);
            backpropagate(leaf, result);
        }

        auto bestChild = rootNode->children[0];

        for (auto& child : rootNode->children) {
            if (child->visits > bestChild->visits)
                bestChild = child;
        }

        cout<<"Win prob: "<<((bestChild->wins)*100.0)/(bestChild->visits)<<'\n';
        return bestChild->moveTaken;
    }


private:
    MCTSNode* select(MCTSNode* node) const {
        if (node->isLeaf() || !node->isFullyExpanded()) {
            return node;
        } else {
            auto toSelect = node->children[0].get();
            for (auto& child : node->children) {
                if (child->getUtility() > toSelect->getUtility())
                    toSelect = child.get();
            }
            return select(toSelect);
        }
    }

    MCTSNode* expand(MCTSNode* node) {
        auto legalMoves = node->state.legalMoveGenerator();
        if (node->children.size() >= legalMoves.size()) return node;
        Move nextMove = legalMoves[node->children.size()];
        gameState newState = node->state;
        newState.makeMove(nextMove);
        auto newChild = make_shared<MCTSNode>(newState, vector<shared_ptr<MCTSNode>>{}, nextMove, node);
        node->children.emplace_back(newChild);
        return newChild.get();
    }

    float simulate(MCTSNode* node) const {
        gameState stateCopy = node->state;
        char simulatingPlayer = stateCopy.getCurrentPlayer();

        while (stateCopy.isActive()) {
            auto legalMoves = stateCopy.legalMoveGenerator();
            if (legalMoves.empty()) break;
            if(legalMoves.size()>0){
                Move move = legalMoves[getRand(legalMoves.size() - 1)];
                stateCopy.makeMove(move);
            }
        }

        char result = stateCopy.getWinner();

        if (result == simulatingPlayer) return 0;
        if (result == '*') return 0.5;
        return 1;
    }

    void backpropagate(MCTSNode* node, float result) const {
        while (node != nullptr) {
            node->visits++;
            node->wins += (result);
            result = 1-result;  // Flip result for the other player
            node = node->parent;
        }
    }
};
//------------------------------------------------------------------------------------------------



int main() {
    // Example usage:
    for (int i = 1; i <= 1e5; ++i) {
        invSqrt[i] = 1.0f / sqrtf(i/2.0);
    }
    for (int i = 1; i <= 1e7; ++i) {
        sqrtLog[i] = std::sqrt(std::log(i));
    }
    for(int i=0;i<10;i++){
    gameState initialState;
    MCTS mcts;
    Timer timer;
    Move bestMove={-1,-1,-1};
    if(initialState.getMoveCount()<2){bestMove = mcts.search(initialState, 100000);}
    else{bestMove = mcts.search(initialState,100000);}
    cout << "Best Move: Board " << bestMove.boardInd << " Row " << bestMove.moveRow << " Col " << bestMove.moveCol << endl;   
    }
    int x;
    cin>>x;
    return 0;
}
