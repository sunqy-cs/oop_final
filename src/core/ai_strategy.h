#pragma once
#include <memory>
#include <random>
#include <string>
#include <utility>
#include "game.h"

// 策略模式：AI 只通过 Game 的公共接口（合法着法、clone、计分）工作，
// 不依赖任何具体棋类，也不依赖界面。新增更强的 AI 只需再加一个子类。
class AIStrategy {
public:
    virtual ~AIStrategy() = default;
    virtual std::string name() const = 0;        // 显示名（不含空格，存档用）
    virtual std::string description() const = 0;  // 级别说明
    // 返回当前行棋方的一步合法着法；无合法着法时返回 {-1,-1}
    virtual std::pair<int, int> chooseMove(const Game& g) const = 0;
};

// 一级 AI：在所有合法位置中均匀随机选择
class RandomAI : public AIStrategy {
public:
    explicit RandomAI(unsigned seed = std::random_device{}()) : rng_(seed) {}
    std::string name() const override { return "随机AI"; }
    std::string description() const override { return "一级：合法位置随机落子"; }
    std::pair<int, int> chooseMove(const Game& g) const override;

private:
    mutable std::mt19937 rng_;
};

// 二级 AI：两层搜索。对每个合法着法克隆局面试探，再让对方走一步，
// 按子数差、位置权重和行动力取最坏情况下的最优值。
class HeuristicAI : public AIStrategy {
public:
    std::string name() const override { return "规则AI"; }
    std::string description() const override { return "二级：两层搜索+行动力评分"; }
    std::pair<int, int> chooseMove(const Game& g) const override;

private:
    static double positionWeight(const std::string& type, int n, int r, int c);
    double staticEval(const Game& g) const;           // 从当前行棋方视角估算局面
    double search(const Game& g, int depth) const;    // 负极大值搜索
};

// 按级别创建 AI（1=随机，2=规则）；未知级别返回 nullptr
std::shared_ptr<AIStrategy> makeAI(int level);
