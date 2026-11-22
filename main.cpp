#include <bits/stdc++.h>
using namespace std;

// ======== 享元模式：棋子符号工厂 ========
enum Stone { EMPTY = 0, BLACK = 1, WHITE = 2 };

string stoneName(Stone s) {
    if (s == BLACK) return "黑棋";
    if (s == WHITE) return "白棋";
    return "无";
}

Stone stoneOpponent(Stone s) {
    return s == BLACK ? WHITE : BLACK;
}

class StoneFactory {
    // 享元对象：共享棋子显示字符串，避免重复创建
    static const string sym[3];
public:
    static const string& symbol(Stone s) {
        return sym[static_cast<int>(s)];
    }
};
const string StoneFactory::sym[3] = {".", "●", "○"};

// ======== 棋盘类 ========
class Board {
    int n;
    vector<vector<Stone>> grid;
public:
    Board(int size) : n(size), grid(size, vector<Stone>(size, EMPTY)) {}

    int size() const { return n; }

    Stone get(int r, int c) const { return grid[r][c]; }

    void set(int r, int c, Stone s) { grid[r][c] = s; }

    bool inBounds(int r, int c) const {
        return r >= 0 && r < n && c >= 0 && c < n;
    }

    bool operator==(const Board& o) const {
        if (n != o.n) return false;
        return grid == o.grid;
    }

    int count(Stone s) const {
        int cnt = 0;
        for (auto& row : grid)
            for (Stone st : row)
                if (st == s) cnt++;
        return cnt;
    }

    bool isFull() const {
        for (auto& row : grid)
            for (Stone st : row)
                if (st == EMPTY) return false;
        return true;
    }

    vector<int> toVec() const {
        vector<int> v;
        for (auto& row : grid)
            for (Stone st : row)
                v.push_back(static_cast<int>(st));
        return v;
    }

    void fromVec(const vector<int>& v) {
        int idx = 0;
        for (auto& row : grid)
            for (Stone& st : row)
                st = static_cast<Stone>(v[idx++]);
    }
};

// ======== 备忘录模式：游戏状态快照 ========
struct GameMemento {
    string gameType;
    int boardSize;
    vector<int> grid;
    vector<int> prevGrid;
    int currentPlayer;  // 1=黑, 2=白
    bool lastPassed;
    bool gameOver;
    int winner;         // 0=无, 1=黑, 2=白
    int blackCaptures;
    int whiteCaptures;
    int moveCount;

    bool writeTo(ostream& out) const {
        out << "type " << gameType << "\n";
        out << "size " << boardSize << "\n";
        out << "current " << currentPlayer << "\n";
        out << "lastPassed " << (lastPassed ? 1 : 0) << "\n";
        out << "gameOver " << (gameOver ? 1 : 0) << "\n";
        out << "winner " << winner << "\n";
        out << "captures " << blackCaptures << " " << whiteCaptures << "\n";
        out << "moveCount " << moveCount << "\n";
        out << "grid";
        for (int v : grid) out << " " << v;
        out << "\n";
        out << "prevGrid";
        for (int v : prevGrid) out << " " << v;
        out << "\n";
        return true;
    }

    bool readFrom(istream& in) {
        string key;
        if (!(in >> key >> gameType) || key != "type") return false;
        if (gameType != "go" && gameType != "gomoku") return false;
        if (!(in >> key >> boardSize) || key != "size" || boardSize < 8 || boardSize > 19) return false;
        if (!(in >> key >> currentPlayer) || key != "current" ||
            (currentPlayer != 1 && currentPlayer != 2)) return false;
        int v;
        if (!(in >> key >> v) || key != "lastPassed") return false;
        lastPassed = (v != 0);
        if (!(in >> key >> v) || key != "gameOver") return false;
        gameOver = (v != 0);
        if (!(in >> key >> winner) || key != "winner" ||
            winner < 0 || winner > 2) return false;
        if (!(in >> key >> blackCaptures >> whiteCaptures) || key != "captures" ||
            blackCaptures < 0 || whiteCaptures < 0) return false;
        if (!(in >> key >> moveCount) || key != "moveCount" || moveCount < 0) return false;
        int total = boardSize * boardSize;
        if (!(in >> key) || key != "grid") return false;
        grid.resize(total);
        for (int i = 0; i < total; i++) {
            if (!(in >> grid[i]) || grid[i] < 0 || grid[i] > 2) return false;
        }
        if (!(in >> key) || key != "prevGrid") return false;
        prevGrid.resize(total);
        for (int i = 0; i < total; i++) {
            if (!(in >> prevGrid[i]) || prevGrid[i] < 0 || prevGrid[i] > 2) return false;
        }
        return true;
    }
};

// ======== 游戏后端抽象类 ========
class Game {
public:
    virtual ~Game() {}
    virtual string getType() const = 0;
    virtual int getSize() const = 0;
    virtual Stone getCurrentPlayer() const = 0;
    virtual string place(int r, int c) = 0;  // 返回空串=成功，否则=错误原因
    virtual string pass() = 0;
    virtual string undo() = 0;
    virtual string resign() = 0;
    virtual bool isOver() const = 0;
    virtual Stone getWinner() const = 0;  // EMPTY=平局或未结束
    virtual pair<int,int> getScore() const = 0;  // 黑分, 白分
    virtual const Board& getBoard() const = 0;
    virtual string save(const string& filename) const = 0;
    virtual string loadFromFile(const string& filename) = 0;
    virtual string getHint() const = 0;
    virtual int getMoveCount() const = 0;
    virtual GameMemento makeMemento() const = 0;
    virtual string loadMemento(const GameMemento& m) = 0;
};

// ======== BFS查找围棋联通块 ========
static const int DR[4] = {-1, 1, 0, 0};
static const int DC[4] = {0, 0, -1, 1};

struct GroupInfo {
    vector<pair<int,int>> stones;
    int liberties;
};

GroupInfo findGroup(const Board& b, int r, int c) {
    GroupInfo info;
    info.liberties = 0;
    Stone color = b.get(r, c);
    if (color == EMPTY) return info;
    int n = b.size();
    vector<vector<bool>> visited(n, vector<bool>(n, false));
    queue<pair<int,int>> q;
    q.push({r, c});
    visited[r][c] = true;
    set<pair<int,int>> libertySet;
    while (!q.empty()) {
        auto [cr, cc] = q.front(); q.pop();
        info.stones.push_back({cr, cc});
        for (int d = 0; d < 4; d++) {
            int nr = cr + DR[d], nc = cc + DC[d];
            if (!b.inBounds(nr, nc)) continue;
            if (visited[nr][nc]) continue;
            Stone ns = b.get(nr, nc);
            if (ns == EMPTY) {
                libertySet.insert({nr, nc});
                visited[nr][nc] = true;
            } else if (ns == color) {
                visited[nr][nc] = true;
                q.push({nr, nc});
            }
        }
    }
    info.liberties = static_cast<int>(libertySet.size());
    return info;
}

// ======== 围棋后端 ========
class GoGame : public Game {
    int n;
    Board board;
    Board prevBoard;  // 上上步棋盘，用于劫争检测
    Stone cur;
    bool lastPassed;
    bool gameOver;
    Stone winner;
    int blackCap, whiteCap;  // 提子数
    int moveCount;
    vector<GameMemento> history;  // 用于undo

    // 计算围棋领地分数（数子法：棋子 + 被围空点）
    pair<int,int> calcAreaScore() const {
        int blackScore = board.count(BLACK) + blackCap;
        int whiteScore = board.count(WHITE) + whiteCap;
        // BFS统计被围领地
        int sz = board.size();
        vector<vector<bool>> visited(sz, vector<bool>(sz, false));
        for (int r = 0; r < sz; r++) {
            for (int c = 0; c < sz; c++) {
                if (board.get(r, c) == EMPTY && !visited[r][c]) {
                    // BFS找空域
                    vector<pair<int,int>> region;
                    bool touchBlack = false, touchWhite = false;
                    queue<pair<int,int>> q;
                    q.push({r, c});
                    visited[r][c] = true;
                    while (!q.empty()) {
                        auto [cr, cc] = q.front(); q.pop();
                        region.push_back({cr, cc});
                        for (int d = 0; d < 4; d++) {
                            int nr = cr + DR[d], nc = cc + DC[d];
                            if (!board.inBounds(nr, nc)) continue;
                            Stone ns = board.get(nr, nc);
                            if (ns == BLACK) touchBlack = true;
                            else if (ns == WHITE) touchWhite = true;
                            else if (!visited[nr][nc]) {
                                visited[nr][nc] = true;
                                q.push({nr, nc});
                            }
                        }
                    }
                    // 只被一种颜色包围才算该颜色领地
                    if (touchBlack && !touchWhite)
                        blackScore += static_cast<int>(region.size());
                    else if (touchWhite && !touchBlack)
                        whiteScore += static_cast<int>(region.size());
                }
            }
        }
        return {blackScore, whiteScore};
    }

public:
    GoGame(int size) : n(size), board(size), prevBoard(size),
        cur(BLACK), lastPassed(false), gameOver(false),
        winner(EMPTY), blackCap(0), whiteCap(0), moveCount(0) {}

    string getType() const override { return "go"; }
    int getSize() const override { return n; }
    Stone getCurrentPlayer() const override { return cur; }
    bool isOver() const override { return gameOver; }
    Stone getWinner() const override { return winner; }
    const Board& getBoard() const override { return board; }
    int getMoveCount() const override { return moveCount; }

    pair<int,int> getScore() const override {
        return calcAreaScore();
    }

    GameMemento makeMemento() const override {
        GameMemento m;
        m.gameType = "go";
        m.boardSize = n;
        m.grid = board.toVec();
        m.prevGrid = prevBoard.toVec();
        m.currentPlayer = static_cast<int>(cur);
        m.lastPassed = lastPassed;
        m.gameOver = gameOver;
        m.winner = static_cast<int>(winner);
        m.blackCaptures = blackCap;
        m.whiteCaptures = whiteCap;
        m.moveCount = moveCount;
        return m;
    }

    string loadMemento(const GameMemento& m) override {
        if (m.gameType != "go") return "存档类型不匹配";
        if (m.boardSize < 8 || m.boardSize > 19) return "棋盘大小无效";
        n = m.boardSize;
        board = Board(n);
        board.fromVec(m.grid);
        prevBoard = Board(n);
        prevBoard.fromVec(m.prevGrid);
        cur = static_cast<Stone>(m.currentPlayer);
        lastPassed = m.lastPassed;
        gameOver = m.gameOver;
        winner = static_cast<Stone>(m.winner);
        blackCap = m.blackCaptures;
        whiteCap = m.whiteCaptures;
        moveCount = m.moveCount;
        history.clear();
        return "";
    }

    string place(int r, int c) override {
        if (gameOver) return "游戏已结束";
        if (!board.inBounds(r, c)) return "坐标越界";
        if (board.get(r, c) != EMPTY) return "该位置已有棋子";
        // 模拟落子
        Board tempBoard = board;
        tempBoard.set(r, c, cur);
        // 提取对方无气棋群
        int captured = 0;
        for (int d = 0; d < 4; d++) {
            int nr = r + DR[d], nc = c + DC[d];
            if (!tempBoard.inBounds(nr, nc)) continue;
            if (tempBoard.get(nr, nc) != stoneOpponent(cur)) continue;
            GroupInfo g = findGroup(tempBoard, nr, nc);
            if (g.liberties == 0) {
                for (auto [gr, gc] : g.stones) {
                    tempBoard.set(gr, gc, EMPTY);
                    captured++;
                }
            }
        }
        // 自杀检测
        GroupInfo myG = findGroup(tempBoard, r, c);
        if (myG.liberties == 0) return "自杀棋，不合法";
        // 劫争检测
        if (tempBoard == prevBoard) return "违反劫争规则，不合法";
        // 保存历史并落子
        history.push_back(makeMemento());
        prevBoard = board;
        board = tempBoard;
        if (cur == BLACK) whiteCap += captured;
        else blackCap += captured;
        lastPassed = false;
        moveCount++;
        cur = stoneOpponent(cur);
        return "";
    }

    string pass() override {
        if (gameOver) return "游戏已结束";
        history.push_back(makeMemento());
        if (lastPassed) {
            // 连续两次pass，游戏结束
            gameOver = true;
            auto [bs, ws] = calcAreaScore();
            if (bs > ws) winner = BLACK;
            else if (ws > bs) winner = WHITE;
            else winner = EMPTY;
            moveCount++;
            cur = stoneOpponent(cur);
            return "";
        }
        lastPassed = true;
        moveCount++;
        cur = stoneOpponent(cur);
        return "";
    }

    string undo() override {
        if (history.empty()) return "没有可撤销的步骤";
        GameMemento m = history.back();
        history.pop_back();
        vector<GameMemento> h = history;  // 保存剩余历史（loadMemento会清空history）
        loadMemento(m);
        history = move(h);               // 恢复剩余历史
        return "";
    }

    string resign() override {
        if (gameOver) return "游戏已结束";
        history.push_back(makeMemento());
        gameOver = true;
        winner = stoneOpponent(cur);
        return "";
    }

    string getHint() const override {
        // 找一个合法落点（非自杀、非劫争）
        for (int r = 0; r < n; r++) {
            for (int c = 0; c < n; c++) {
                if (board.get(r, c) != EMPTY) continue;
                Board tempBoard = board;
                tempBoard.set(r, c, cur);
                int captured = 0;
                for (int d = 0; d < 4; d++) {
                    int nr = r + DR[d], nc = c + DC[d];
                    if (!tempBoard.inBounds(nr, nc)) continue;
                    if (tempBoard.get(nr, nc) != stoneOpponent(cur)) continue;
                    GroupInfo g = findGroup(tempBoard, nr, nc);
                    if (g.liberties == 0) {
                        for (auto [gr, gc] : g.stones) {
                            tempBoard.set(gr, gc, EMPTY);
                            captured++;
                        }
                    }
                }
                GroupInfo myG = findGroup(tempBoard, r, c);
                if (myG.liberties == 0) continue;
                if (tempBoard == prevBoard) continue;
                return "建议落子：(" + to_string(r + 1) + ", " + to_string(c + 1) + ")";
            }
        }
        return "建议：虚手（pass）";
    }

    string save(const string& filename) const override {
        ofstream out(filename);
        if (!out) return "无法创建文件：" + filename;
        GameMemento m = makeMemento();
        m.writeTo(out);
        return "";
    }

    string loadFromFile(const string& filename) override {
        ifstream in(filename);
        if (!in) return "无法打开文件：" + filename;
        GameMemento m;
        if (!m.readFrom(in)) return "文件格式错误：" + filename;
        return loadMemento(m);
    }
};

// ======== 五子棋后端 ========
class GomokuGame : public Game {
    int n;
    Board board;
    Stone cur;
    bool gameOver;
    Stone winner;
    int moveCount;
    vector<GameMemento> history;

    bool checkWin(int r, int c, Stone s) const {
        static const int dR[4] = {0, 1, 1, 1};
        static const int dC[4] = {1, 0, 1, -1};
        for (int dir = 0; dir < 4; dir++) {
            int cnt = 1;
            for (int step = 1; step <= 4; step++) {
                int nr = r + dR[dir] * step, nc = c + dC[dir] * step;
                if (!board.inBounds(nr, nc) || board.get(nr, nc) != s) break;
                cnt++;
            }
            for (int step = 1; step <= 4; step++) {
                int nr = r - dR[dir] * step, nc = c - dC[dir] * step;
                if (!board.inBounds(nr, nc) || board.get(nr, nc) != s) break;
                cnt++;
            }
            if (cnt >= 5) return true;
        }
        return false;
    }

public:
    GomokuGame(int size) : n(size), board(size), cur(BLACK),
        gameOver(false), winner(EMPTY), moveCount(0) {}

    string getType() const override { return "gomoku"; }
    int getSize() const override { return n; }
    Stone getCurrentPlayer() const override { return cur; }
    bool isOver() const override { return gameOver; }
    Stone getWinner() const override { return winner; }
    const Board& getBoard() const override { return board; }
    int getMoveCount() const override { return moveCount; }

    pair<int,int> getScore() const override {
        return {board.count(BLACK), board.count(WHITE)};
    }

    GameMemento makeMemento() const override {
        GameMemento m;
        m.gameType = "gomoku";
        m.boardSize = n;
        m.grid = board.toVec();
        m.prevGrid = board.toVec();  // gomoku不需要prevGrid
        m.currentPlayer = static_cast<int>(cur);
        m.lastPassed = false;
        m.gameOver = gameOver;
        m.winner = static_cast<int>(winner);
        m.blackCaptures = 0;
        m.whiteCaptures = 0;
        m.moveCount = moveCount;
        return m;
    }

    string loadMemento(const GameMemento& m) override {
        if (m.gameType != "gomoku") return "存档类型不匹配";
        if (m.boardSize < 8 || m.boardSize > 19) return "棋盘大小无效";
        n = m.boardSize;
        board = Board(n);
        board.fromVec(m.grid);
        cur = static_cast<Stone>(m.currentPlayer);
        gameOver = m.gameOver;
        winner = static_cast<Stone>(m.winner);
        moveCount = m.moveCount;
        history.clear();
        return "";
    }

    string place(int r, int c) override {
        if (gameOver) return "游戏已结束";
        if (!board.inBounds(r, c)) return "坐标越界";
        if (board.get(r, c) != EMPTY) return "该位置已有棋子";
        history.push_back(makeMemento());
        board.set(r, c, cur);
        moveCount++;
        if (checkWin(r, c, cur)) {
            gameOver = true;
            winner = cur;
        } else if (board.isFull()) {
            gameOver = true;
            winner = EMPTY;  // 平局
        }
        cur = stoneOpponent(cur);
        return "";
    }

    string pass() override {
        return "五子棋不允许虚手";
    }

    string undo() override {
        if (history.empty()) return "没有可撤销的步骤";
        GameMemento m = history.back();
        history.pop_back();
        vector<GameMemento> h = history;  // 保存剩余历史（loadMemento会清空history）
        loadMemento(m);
        history = move(h);               // 恢复剩余历史
        return "";
    }

    string resign() override {
        if (gameOver) return "游戏已结束";
        history.push_back(makeMemento());
        gameOver = true;
        winner = stoneOpponent(cur);
        return "";
    }

    string getHint() const override {
        // 找一个落点：优先可立即获胜的，其次防守对方
        for (int r = 0; r < n; r++) {
            for (int c = 0; c < n; c++) {
                if (board.get(r, c) != EMPTY) continue;
                Board temp = board;
                temp.set(r, c, cur);
                // 临时检查胜利（不能用成员函数，借助lambda）
                static const int dR[4] = {0, 1, 1, 1};
                static const int dC[4] = {1, 0, 1, -1};
                for (int dir = 0; dir < 4; dir++) {
                    int cnt = 1;
                    for (int step = 1; step <= 4; step++) {
                        int nr = r + dR[dir] * step, nc = c + dC[dir] * step;
                        if (!temp.inBounds(nr, nc) || temp.get(nr, nc) != cur) break;
                        cnt++;
                    }
                    for (int step = 1; step <= 4; step++) {
                        int nr = r - dR[dir] * step, nc = c - dC[dir] * step;
                        if (!temp.inBounds(nr, nc) || temp.get(nr, nc) != cur) break;
                        cnt++;
                    }
                    if (cnt >= 5)
                        return "建议落子（胜利）：(" + to_string(r + 1) + ", " + to_string(c + 1) + ")";
                }
            }
        }
        // 找第一个空位
        for (int r = 0; r < n; r++)
            for (int c = 0; c < n; c++)
                if (board.get(r, c) == EMPTY)
                    return "建议落子：(" + to_string(r + 1) + ", " + to_string(c + 1) + ")";
        return "棋盘已满";
    }


    string save(const string& filename) const override {
        ofstream out(filename);
        if (!out) return "无法创建文件：" + filename;
        GameMemento m = makeMemento();
        m.writeTo(out);
        return "";
    }

    string loadFromFile(const string& filename) override {
        ifstream in(filename);
        if (!in) return "无法打开文件：" + filename;
        GameMemento m;
        if (!m.readFrom(in)) return "文件格式错误：" + filename;
        return loadMemento(m);
    }
};

// ======== 工厂模式：游戏工厂 ========
class GameFactory {
public:
    static Game* create(const string& type, int size) {
        if (size < 8 || size > 19) return nullptr;
        if (type == "go") return new GoGame(size);
        if (type == "gomoku") return new GomokuGame(size);
        return nullptr;
    }
};

// ======== 建造者模式：UI组件 ========
class UIComponent {
public:
    virtual ~UIComponent() {}
    virtual void render(const Game* game, bool hintOn) const = 0;
};

// 分隔线组件
class SeparatorComponent : public UIComponent {
    int width;
public:
    SeparatorComponent(int w) : width(w) {}
    void render(const Game*, bool) const override {
        cout << string(width, '-') << "\n";
    }
};

// 棋盘组件
class BoardComponent : public UIComponent {
public:
    void render(const Game* game, bool) const override {
        const Board& b = game->getBoard();
        int n = b.size();
        // 列号
        cout << "   ";
        for (int c = 0; c < n; c++) {
            if (c < 9) cout << " " << (c + 1) << " ";
            else cout << (c + 1) << " ";
        }
        cout << "\n";
        for (int r = 0; r < n; r++) {
            if (r + 1 < 10) cout << " ";
            cout << (r + 1) << " ";
            for (int c = 0; c < n; c++) {
                Stone s = b.get(r, c);
                cout << " " << StoneFactory::symbol(s) << " ";
            }
            cout << "\n";
        }
    }
};

// 状态组件
class StatusComponent : public UIComponent {
public:
    void render(const Game* game, bool) const override {
        string typeStr = (game->getType() == "go") ? "围棋" : "五子棋";
        cout << "【" << typeStr << " " << game->getSize() << "x" << game->getSize() << "】";
        if (game->isOver()) {
            Stone w = game->getWinner();
            if (w == EMPTY) cout << " 游戏结束：平局\n";
            else cout << " 游戏结束：" << stoneName(w) << "获胜\n";
            auto [bs, ws] = game->getScore();
            if (game->getType() == "go")
                cout << "  最终得分 → 黑：" << bs << " 白：" << ws << "\n";
            else
                cout << "  棋子统计 → 黑：" << bs << " 白：" << ws << "\n";
        } else {
            cout << " 第" << game->getMoveCount() + 1 << "手 "
                 << stoneName(game->getCurrentPlayer()) << "行棋\n";
        }
    }
};

// 提示组件
class HintComponent : public UIComponent {
public:
    void render(const Game* game, bool hintOn) const override {
        if (hintOn && !game->isOver()) {
            cout << "  提示：" << game->getHint() << "\n";
        }
    }
};

// UI产品
class UI {
    vector<UIComponent*> components;
public:
    ~UI() { for (auto c : components) delete c; }
    void addComponent(UIComponent* c) { components.push_back(c); }
    void display(const Game* game, bool hintOn) const {
        for (auto c : components) c->render(game, hintOn);
    }
};

// UI建造者
class UIBuilder {
    UI* ui;
    int boardSize;
public:
    UIBuilder() : ui(nullptr), boardSize(9) {}
    ~UIBuilder() { if (ui) delete ui; }

    UIBuilder& init(int size) {
        if (ui) delete ui;
        ui = new UI();
        boardSize = size;
        return *this;
    }

    UIBuilder& withSeparator() {
        int width = 3 + boardSize * 3 + 2;
        ui->addComponent(new SeparatorComponent(width));
        return *this;
    }

    UIBuilder& withBoard() {
        ui->addComponent(new BoardComponent());
        return *this;
    }

    UIBuilder& withStatus() {
        ui->addComponent(new StatusComponent());
        return *this;
    }

    UIBuilder& withHint() {
        ui->addComponent(new HintComponent());
        return *this;
    }

    UI* build() {
        UI* result = ui;
        ui = nullptr;
        return result;
    }
};

// ======== 命令结果 ========
struct CommandResult {
    bool ok;
    string message;
    bool shouldDisplay;
    bool shouldExit;
};

// ======== 客户端 ========
class Client {
    Game* game;
    UI* ui;
    UIBuilder builder;
    bool hintOn;
    bool running;

    void rebuildUI(int size) {
        if (ui) delete ui;
        ui = builder.init(size)
                    .withSeparator()
                    .withBoard()
                    .withStatus()
                    .withHint()
                    .withSeparator()
                    .build();
    }

    void display() {
        if (ui && game) ui->display(game, hintOn);
    }

    CommandResult execute(const string& line) {
        CommandResult res{true, "", true, false};
        istringstream ss(line);
        string cmd;
        ss >> cmd;

        if (cmd == "exit" || cmd == "quit") {
            res.shouldDisplay = false;
            res.shouldExit = true;
            res.message = "再见！";
            return res;
        }

        if (cmd == "help") {
            res.shouldDisplay = false;
            res.message =
                "可用命令：\n"
                "  start [go|gomoku] [size]  — 开始新游戏（默认围棋9x9）\n"
                "  restart                   — 重开当前游戏\n"
                "  place <行> <列>           — 落子\n"
                "  pass                      — 虚手（仅围棋）\n"
                "  undo                      — 悔棋\n"
                "  resign                    — 认输\n"
                "  save <文件名>             — 保存游戏\n"
                "  load <文件名>             — 读取游戏\n"
                "  hint                      — 开关提示\n"
                "  exit/quit                 — 退出\n"
                "  help                      — 显示本帮助\n";
            return res;
        }

        if (cmd == "start") {
            string type = "go";
            int size = 9;
            ss >> type >> size;
            if (type != "go" && type != "gomoku") {
                res.ok = false;
                res.message = "未知游戏类型：" + type + "（请使用 go 或 gomoku）";
                res.shouldDisplay = false;
                return res;
            }
            if (size < 8 || size > 19) {
                res.ok = false;
                res.message = "棋盘大小必须在8到19之间";
                res.shouldDisplay = false;
                return res;
            }
            if (game) delete game;
            game = GameFactory::create(type, size);
            rebuildUI(size);
            res.message = "新游戏已开始：" + string(type == "go" ? "围棋" : "五子棋") +
                          " " + to_string(size) + "x" + to_string(size);
            return res;
        }

        if (cmd == "restart") {
            if (!game) {
                res.ok = false;
                res.message = "还没有开始游戏，请先使用 start 命令";
                res.shouldDisplay = false;
                return res;
            }
            string type = game->getType();
            int size = game->getSize();
            delete game;
            game = GameFactory::create(type, size);
            res.message = "游戏已重新开始";
            return res;
        }

        if (cmd == "place") {
            if (!game) {
                res.ok = false;
                res.message = "还没有开始游戏，请先使用 start 命令";
                res.shouldDisplay = false;
                return res;
            }
            int r, c;
            if (!(ss >> r >> c)) {
                res.ok = false;
                res.message = "用法：place <行> <列>（从1开始）";
                res.shouldDisplay = false;
                return res;
            }
            string err = game->place(r - 1, c - 1);  // 转为0索引
            if (!err.empty()) {
                res.ok = false;
                res.message = "落子失败：" + err;
                res.shouldDisplay = false;
                return res;
            }
            if (game->isOver()) {
                Stone w = game->getWinner();
                if (w == EMPTY) res.message = "游戏结束：平局！";
                else res.message = "游戏结束：" + stoneName(w) + "获胜！";
            }
            return res;
        }

        if (cmd == "pass") {
            if (!game) {
                res.ok = false;
                res.message = "还没有开始游戏";
                res.shouldDisplay = false;
                return res;
            }
            string err = game->pass();
            if (!err.empty()) {
                res.ok = false;
                res.message = "虚手失败：" + err;
                res.shouldDisplay = false;
                return res;
            }
            if (game->isOver()) {
                Stone w = game->getWinner();
                if (w == EMPTY) res.message = "游戏结束：平局！";
                else res.message = "游戏结束：" + stoneName(w) + "获胜！";
            } else {
                res.message = stoneName(stoneOpponent(game->getCurrentPlayer())) + "虚手";
            }
            return res;
        }

        if (cmd == "undo") {
            if (!game) {
                res.ok = false;
                res.message = "还没有开始游戏";
                res.shouldDisplay = false;
                return res;
            }
            string err = game->undo();
            if (!err.empty()) {
                res.ok = false;
                res.message = "悔棋失败：" + err;
                res.shouldDisplay = false;
                return res;
            }
            res.message = "悔棋成功";
            return res;
        }

        if (cmd == "resign") {
            if (!game) {
                res.ok = false;
                res.message = "还没有开始游戏";
                res.shouldDisplay = false;
                return res;
            }
            Stone loser = game->getCurrentPlayer();
            string err = game->resign();
            if (!err.empty()) {
                res.ok = false;
                res.message = "认输失败：" + err;
                res.shouldDisplay = false;
                return res;
            }
            res.message = stoneName(loser) + "认输，" + stoneName(stoneOpponent(loser)) + "获胜！";
            return res;
        }

        if (cmd == "save") {
            if (!game) {
                res.ok = false;
                res.message = "还没有开始游戏";
                res.shouldDisplay = false;
                return res;
            }
            string filename;
            if (!(ss >> filename)) {
                res.ok = false;
                res.message = "用法：save <文件名>";
                res.shouldDisplay = false;
                return res;
            }
            string err = game->save(filename);
            if (!err.empty()) {
                res.ok = false;
                res.message = "保存失败：" + err;
                res.shouldDisplay = false;
                return res;
            }
            res.message = "游戏已保存到：" + filename;
            res.shouldDisplay = false;
            return res;
        }

        if (cmd == "load") {
            string filename;
            if (!(ss >> filename)) {
                res.ok = false;
                res.message = "用法：load <文件名>";
                res.shouldDisplay = false;
                return res;
            }
            // 先读取文件获取类型和大小，再创建对应游戏
            ifstream fin(filename);
            if (!fin) {
                res.ok = false;
                res.message = "无法打开文件：" + filename;
                res.shouldDisplay = false;
                return res;
            }
            GameMemento m;
            if (!m.readFrom(fin)) {
                res.ok = false;
                res.message = "文件格式错误：" + filename;
                res.shouldDisplay = false;
                return res;
            }
            fin.close();
            // 根据存档类型创建游戏
            if (game) delete game;
            game = GameFactory::create(m.gameType, m.boardSize);
            if (!game) {
                res.ok = false;
                res.message = "无法创建游戏：类型=" + m.gameType;
                res.shouldDisplay = false;
                return res;
            }
            string err = game->loadMemento(m);
            if (!err.empty()) {
                delete game; game = nullptr;
                res.ok = false;
                res.message = "读取失败：" + err;
                res.shouldDisplay = false;
                return res;
            }
            rebuildUI(game->getSize());
            res.message = "游戏已从 " + filename + " 读取";
            return res;
        }

        if (cmd == "hint") {
            hintOn = !hintOn;
            res.message = string("提示功能：") + (hintOn ? "已开启" : "已关闭");
            return res;
        }

        // 未知命令
        res.ok = false;
        res.message = "未知命令：" + cmd + "（输入 help 查看帮助）";
        res.shouldDisplay = false;
        return res;
    }

public:
    Client() : game(nullptr), ui(nullptr), hintOn(false), running(true) {}

    ~Client() {
        if (game) delete game;
        if (ui) delete ui;
    }

    void run() {
        cout << "======================================\n";
        cout << "    棋类对战平台 v1.0 (Phase 1)\n";
        cout << "    输入 help 查看命令，start 开始游戏\n";
        cout << "======================================\n";
        string line;
        while (running) {
            cout << "> ";
            cout.flush();
            if (!getline(cin, line)) break;
            // 去除首尾空格
            size_t s = line.find_first_not_of(" \t\r\n");
            size_t e = line.find_last_not_of(" \t\r\n");
            if (s == string::npos) continue;
            line = line.substr(s, e - s + 1);
            if (line.empty()) continue;

            CommandResult res = execute(line);

            if (res.shouldDisplay && game) display();
            if (!res.message.empty()) cout << res.message << "\n";
            if (res.shouldExit) {
                running = false;
                break;
            }
        }
    }
};

int main() {
    Client client;
    client.run();
    return 0;
}
