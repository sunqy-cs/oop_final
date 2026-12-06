#include "console_client.h"
#include "../core/command.h"

ConsoleClient::ConsoleClient(std::istream& in, std::ostream& out, std::string accountFile)
    : in_(in), out_(out), accounts_(std::move(accountFile)) {
    ConsoleUIBuilder builder;
    UIDirector::construct(builder);
    ui_ = builder.result();
    session_.setAccountStore(&accounts_);
}

void ConsoleClient::show(const std::string& message) {
    ViewState v{session_, message, showHint_, nullptr, ""};
    ui_->display(out_, v);
}

void ConsoleClient::showReplay(const std::string& message) {
    ViewState v{session_, message, false, replay_ ? replay_->game() : nullptr,
                replay_ ? replay_->title() : ""};
    ui_->display(out_, v);
}

void ConsoleClient::printHelp() {
    out_ << "全部指令：\n"
            "  start <go|gomoku|othello> <大小> [黑方] [白方]\n"
            "      开始新游戏（围棋 go / 五子棋 gomoku / 黑白棋 othello，大小 8~19）\n"
            "      对弈方可选 human（玩家）、ai1（一级 AI）、ai2（二级 AI），例如 start othello 8 ai2\n"
            "  restart                   重新开始本局\n"
            "  place <行> <列>           落子，行列从 1 开始\n"
            "  pass                      虚着（围棋、黑白棋无子可下时）\n"
            "  undo                      悔棋一步（每方每局最多 "
         << GameSession::kUndoLimit
         << " 次）\n"
            "  resign                    投子认负\n"
            "  save <文件>               保存局面与录像\n"
            "  load <文件>               读取存档\n"
            "  replay <文件>             进入录像回放（next / prev / goto <帧> / end）\n"
            "  register <用户> <密码>    注册账号\n"
            "  login <用户> <密码>       登录账号（登录后作为黑方参赛并使用其战绩）\n"
            "  logout                    退出登录      whoami  查看当前账号\n"
            "  hint                      隐藏/显示操作提示\n"
            "  show                      重新显示棋盘\n"
            "  help                      显示本帮助\n"
            "  exit                      退出\n";
}

bool ConsoleClient::handleAccount(const std::string& cmd, std::istringstream& ss) {
    if (cmd == "register") {
        std::string user, pass;
        if (!(ss >> user >> pass)) out_ << "[错误] 用法：register <用户名> <密码>\n";
        else out_ << accounts_.registerAccount(user, pass).message << "\n";
        return true;
    }
    if (cmd == "login") {
        std::string user, pass;
        if (!(ss >> user >> pass)) {
            out_ << "[错误] 用法：login <用户名> <密码>\n";
            return true;
        }
        Account* a = nullptr;
        Result r = accounts_.login(user, pass, &a);
        out_ << r.message << "\n";
        if (r.ok) {
            session_.setLoggedUser(user);
            out_ << "当前登录：" << user << "（胜 " << a->wins << " / " << a->games << " 场）\n";
        }
        return true;
    }
    if (cmd == "logout") {
        session_.setLoggedUser("");
        out_ << "已退出登录，之后以游客身份参赛\n";
        return true;
    }
    if (cmd == "whoami") {
        if (session_.loggedUser().empty()) out_ << "当前未登录（游客）\n";
        else {
            const Account* a = accounts_.find(session_.loggedUser());
            out_ << "当前登录：" << session_.loggedUser();
            if (a) out_ << "（胜 " << a->wins << " / " << a->games << " 场）";
            out_ << "\n";
        }
        return true;
    }
    return false;
}

bool ConsoleClient::handleReplay(const std::string& cmd, std::istringstream& ss) {
    if (cmd == "replay") {
        std::string file;
        if (!(ss >> file)) {
            out_ << "[错误] 用法：replay <录像文件>\n";
            return true;
        }
        auto rp = std::make_unique<ReplaySession>();
        Result r = rp->open(file);
        if (!r.ok) {
            out_ << "[错误] " << r.message << "\n";
            return true;
        }
        replay_ = std::move(rp);
        showReplay(r.message + "，可用 next / prev / goto <帧> 观看，end 退出回放");
        return true;
    }
    if (!replay_) return false;

    Result r{false, "回放模式中可用：next / prev / goto <帧> / end"};
    if (cmd == "next") r = replay_->next();
    else if (cmd == "prev") r = replay_->prev();
    else if (cmd == "goto") {
        int n = 0;
        if (ss >> n) r = replay_->seek(n);  // 帧号从 0 开始
    } else if (cmd == "end") {
        replay_.reset();
        out_ << "已退出回放\n";
        return true;
    }
    showReplay(r.message);
    return true;
}

void ConsoleClient::playAITurns() {
    int guard = 0;
    while (session_.inProgress() && session_.isAI(session_.game()->current()) && guard++ < 2000) {
        Stone s = session_.game()->current();
        auto mv = session_.player(s).ai->chooseMove(*session_.game());
        Result r = mv.first < 0 ? session_.pass() : session_.place(mv.first, mv.second);
        show(r.message);
        if (!r.ok) {
            out_ << "[错误] " << r.message << "\n";
            break;
        }
    }
}

bool ConsoleClient::handle(const std::string& raw) {
    std::istringstream ss(raw);
    std::string cmd;
    if (!(ss >> cmd)) return true;
    if (cmd == "exit" || cmd == "quit") {
        out_ << "再见！\n";
        return false;
    }
    if (cmd == "help") {
        printHelp();
        return true;
    }
    if (cmd == "hint") {
        showHint_ = !showHint_;
        show(showHint_ ? "已显示操作提示" : "已隐藏操作提示");
        return true;
    }
    if (cmd == "show") {
        if (replay_) showReplay("重新显示当前回放帧");
        else show("");
        return true;
    }
    if (handleReplay(cmd, ss)) return true;
    if (replay_) {
        out_ << "[提示] 正在回放中，先输入 end 退出回放\n";
        return true;
    }
    if (handleAccount(cmd, ss)) return true;

    std::string error;
    auto command = CommandParser::parse(raw, error);
    if (!command) {
        out_ << "[错误] " << error << "\n";
        return true;
    }
    Result r = command->execute(session_);
    if (r.ok && command->changesBoard()) {
        show(r.message);
        playAITurns();
    } else {
        out_ << (r.ok ? "[反馈] " : "[错误] ") << r.message << "\n";
    }
    return true;
}

void ConsoleClient::welcome() {
    show("欢迎！输入 start go 9 开始一局围棋，start gomoku 15 五子棋，start othello 8 黑白棋"
         "（可加黑/白方参数，如 start othello 8 human ai2）");
}

void ConsoleClient::run() {
    welcome();
    std::string line;
    while (true) {
        out_ << "> " << std::flush;
        if (!std::getline(in_, line)) break;
        if (!handle(line)) break;
    }
}
