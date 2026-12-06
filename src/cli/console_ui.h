#pragma once
#include <memory>
#include <ostream>
#include <string>
#include <vector>
#include "../core/session.h"
#include "../ui/ui_builder.h"

struct ViewState {
    const GameSession& session;
    std::string message;
    bool showHint;
    const Game* gameOverride = nullptr;  // 回放时显示的棋盘（不受当前对局影响）
    std::string statusText;              // 回放时的状态行

    const Game* game() const { return gameOverride ? gameOverride : session.game(); }
};

class ConsoleComponent {
public:
    virtual ~ConsoleComponent() = default;
    virtual void render(std::ostream& out, const ViewState& v) const = 0;
};

class HeaderComponent : public ConsoleComponent {
public:
    void render(std::ostream& out, const ViewState& v) const override;
};

class BoardComponent : public ConsoleComponent {
public:
    void render(std::ostream& out, const ViewState& v) const override;
};

class StatusComponent : public ConsoleComponent {
public:
    void render(std::ostream& out, const ViewState& v) const override;
};

class MessageComponent : public ConsoleComponent {
public:
    void render(std::ostream& out, const ViewState& v) const override;
};

class HintComponent : public ConsoleComponent {
public:
    void render(std::ostream& out, const ViewState& v) const override;
    static std::vector<std::string> operations(const GameSession& s);  // 当前状态下可用的指令
};

class SeparatorComponent : public ConsoleComponent {
public:
    void render(std::ostream& out, const ViewState& v) const override;
};

// 建造出来的产品：按顺序渲染各个部件
class ConsoleUI {
    std::vector<std::unique_ptr<ConsoleComponent>> parts_;
public:
    void add(std::unique_ptr<ConsoleComponent> c) { parts_.push_back(std::move(c)); }
    void display(std::ostream& out, const ViewState& v) const {
        for (auto& p : parts_) p->render(out, v);
    }
};

class ConsoleUIBuilder : public UIBuilder {
    std::unique_ptr<ConsoleUI> ui_ = std::make_unique<ConsoleUI>();
public:
    void buildHeader() override { ui_->add(std::make_unique<HeaderComponent>()); }
    void buildBoard() override { ui_->add(std::make_unique<BoardComponent>()); }
    void buildStatus() override { ui_->add(std::make_unique<StatusComponent>()); }
    void buildMessage() override { ui_->add(std::make_unique<MessageComponent>()); }
    void buildHint() override { ui_->add(std::make_unique<HintComponent>()); }
    void buildControls() override { ui_->add(std::make_unique<SeparatorComponent>()); }
    std::unique_ptr<ConsoleUI> result() { return std::move(ui_); }
};
