#include "account.h"
#include <cstdio>
#include <fstream>
#include <sstream>

bool AccountStore::validUsername(const std::string& user) {
    if (user.empty() || user.size() > 24) return false;
    // 用户名会写进存档和账户文件，用空白分隔字段，因此不允许空白
    for (char ch : user)
        if (ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r') return false;
    return true;
}

std::string AccountStore::hashPassword(const std::string& pass) {
    // FNV-1a 64 位散列 + 固定盐，避免明文落盘；仅用于课程作业，不用于真实安全场景
    unsigned long long h = 1469598103934665603ULL;
    const std::string salted = "oop-chess:" + pass;
    for (unsigned char ch : salted) {
        h ^= ch;
        h *= 1099511628211ULL;
    }
    char buf[32];
    std::snprintf(buf, sizeof buf, "%016llx", h);
    return buf;
}

void AccountStore::load() {
    accounts_.clear();
    std::ifstream in(path_);
    if (!in) return;
    std::string key;
    while (in >> key) {
        if (key != "account") break;
        Account a;
        if (!(in >> a.username >> a.passwordHash >> a.games >> a.wins)) break;
        accounts_[a.username] = a;
    }
}

Result AccountStore::save() const {
    std::ofstream out(path_);
    if (!out) return {false, "无法写入账户文件 " + path_};
    for (auto& [name, a] : accounts_)
        out << "account " << a.username << " " << a.passwordHash << " " << a.games << " " << a.wins << "\n";
    if (!out) return {false, "写入账户文件 " + path_ + " 时出错"};
    return {true, "账户信息已保存到 " + path_};
}

Result AccountStore::registerAccount(const std::string& user, const std::string& pass) {
    if (!validUsername(user)) return {false, "用户名不合法：1~24 个字符且不能包含空白"};
    if (pass.empty()) return {false, "密码不能为空"};
    if (accounts_.count(user)) return {false, "用户名 " + user + " 已被注册"};
    Account a;
    a.username = user;
    a.passwordHash = hashPassword(pass);
    accounts_[user] = a;
    Result r = save();
    if (!r.ok) {
        accounts_.erase(user);
        return r;
    }
    return {true, "注册成功：" + user + "，现在可以登录"};
}

Result AccountStore::login(const std::string& user, const std::string& pass, Account** out) {
    auto it = accounts_.find(user);
    if (it == accounts_.end()) return {false, "登录失败：账号 " + user + " 不存在"};
    if (it->second.passwordHash != hashPassword(pass)) return {false, "登录失败：密码不正确"};
    if (out) *out = &it->second;
    return {true, "登录成功：欢迎 " + user + "（战绩 胜 " + std::to_string(it->second.wins) + " / " +
                      std::to_string(it->second.games) + " 场）"};
}

void AccountStore::recordResult(const std::string& user, bool won) {
    auto it = accounts_.find(user);
    if (it == accounts_.end()) return;
    it->second.games++;
    if (won) it->second.wins++;
    save();
}

Account* AccountStore::find(const std::string& user) {
    auto it = accounts_.find(user);
    return it == accounts_.end() ? nullptr : &it->second;
}

const Account* AccountStore::find(const std::string& user) const {
    auto it = accounts_.find(user);
    return it == accounts_.end() ? nullptr : &it->second;
}
