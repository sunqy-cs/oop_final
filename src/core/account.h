#pragma once
#include <map>
#include <string>
#include "result.h"

// 玩家账号：用户名 + 密码散列 + 战绩（对战场次、胜场）
struct Account {
    std::string username;
    std::string passwordHash;
    int games = 0;
    int wins = 0;
};

// 账号仓库：注册、登录、更新战绩，账号信息保存于本地文本文件。
// 密码只保存散列值（教学用途的简单散列，不是生产级加密）。
class AccountStore {
public:
    explicit AccountStore(std::string path = "accounts.txt") : path_(std::move(path)) { load(); }

    Result registerAccount(const std::string& user, const std::string& pass);
    Result login(const std::string& user, const std::string& pass, Account** out);
    // 对局结束后更新战绩并立即写回文件
    void recordResult(const std::string& user, bool won);
    Account* find(const std::string& user);
    const Account* find(const std::string& user) const;

    void load();
    Result save() const;
    const std::string& path() const { return path_; }

private:
    std::string path_;
    std::map<std::string, Account> accounts_;

    static bool validUsername(const std::string& user);
    static std::string hashPassword(const std::string& pass);
};
