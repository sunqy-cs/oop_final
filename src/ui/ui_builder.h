#pragma once

// 建造者模式：界面“先设计后建造”。
// UIDirector 规定界面由哪些部件、按什么顺序组成（设计）；
// 具体建造者决定每个部件用什么形式实现（建造）：命令行版输出文字，图形版生成 Qt 控件。
class UIBuilder {
public:
    virtual ~UIBuilder() = default;
    virtual void buildHeader() = 0;    // 标题
    virtual void buildBoard() = 0;     // 棋盘
    virtual void buildStatus() = 0;    // 对局信息：棋类、轮次、提子、悔棋次数
    virtual void buildMessage() = 0;   // 上一条指令的反馈
    virtual void buildHint() = 0;      // 可隐藏的操作提示
    virtual void buildControls() = 0;  // 操作入口：命令提示符 / 按钮区
};

class UIDirector {
public:
    static void construct(UIBuilder& b) {
        b.buildHeader();
        b.buildBoard();
        b.buildStatus();
        b.buildMessage();
        b.buildHint();
        b.buildControls();
    }
};
