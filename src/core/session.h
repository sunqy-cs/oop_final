#pragma once
#include <memory>
#include <string>
#include <vector>
#include "account.h"
#include "ai_strategy.h"
#include "game.h"
#include "recording.h"
#include "result.h"

// 对弈双方的身份：游客、已登录账号、AI。平台用同一套接口对待三者。
enum class PlayerKind { Guest, Account, AI };

struct PlayerInfo {
    PlayerKind kind = PlayerKind::Guest;
    std::string name;  // 账号用户名；游客为空；AI 用 ai->name()
    std::shared_ptr<AIStrategy> ai;

    std::string label() const;
};

// 平台后端入口：客户端只和它打交道，用同一套接口对待所有棋类。
// 负责对局生命周期、悔棋次数限制、存档读档、录像帧、玩家身份与战绩。
class GameSession {
public:
    static constexpr int kUndoLimit = 3;  // 每方每局可悔棋次数

    // 黑/白方规格："human" 已登录则用当前账号、否则游客；"ai1"/"ai2" 为一级/二级 AI；
    // 空串表示沿用当前已设置的玩家（图形界面先 setPlayer 再 start 用）
    Result start(const std::string& type, int size, const std::string& blackSpec = "",
                 const std::string& whiteSpec = "");
    Result restart();
    Result place(int row, int col);  // 0 起始坐标
    Result pass();
    Result undo();
    Result resign();
    Result save(const std::string& file) const;
    Result load(const std::string& file);

    const Game* game() const { return game_.get(); }
    bool inProgress() const { return game_ && !game_->isOver(); }
    int undoLeft(Stone s) const { return undoLeft_[s]; }
    std::string outcome() const;  // 结束时的胜负描述

    void setPlayer(Stone s, PlayerInfo info) { players_[s] = std::move(info); }
    const PlayerInfo& player(Stone s) const { return players_[s]; }
    void setLoggedUser(std::string user) { loggedUser_ = std::move(user); }
    const std::string& loggedUser() const { return loggedUser_; }
    // 显示用：身份 + 战绩，如 "张三（胜 2/5）"、"游客"、"规则AI"
    std::string playerLabel(Stone s) const;
    bool isAI(Stone s) const { return s != EMPTY && players_[s].kind == PlayerKind::AI && players_[s].ai; }
    void setAccountStore(AccountStore* store) { accounts_ = store; }

    const std::vector<GameMemento>& frames() const { return frames_; }

private:
    std::unique_ptr<Game> game_;
    int undoLeft_[3] = {0, kUndoLimit, kUndoLimit};
    PlayerInfo players_[3];
    AccountStore* accounts_ = nullptr;
    std::vector<GameMemento> frames_;
    bool statsRecorded_ = false;
    std::string loggedUser_;

    Result needGame() const { return {false, "还没有开始游戏，请先使用 start 开始"}; }
    Result afterMove(const std::string& what);  // 补上弃权提示、终局描述，记录录像帧与战绩
    void recordStats();
    // 类型和大小都相同时复用已有对象，避免重复创建
    bool prepare(const std::string& type, int size);
    Recording makeRecording() const;
    PlayerInfo resolvePlayer(const std::string& spec) const;
};
