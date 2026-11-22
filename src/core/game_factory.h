#pragma once
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>
#include "game.h"

// 工厂模式：按类型名创建棋类。新增棋类只需 registerType，客户端和会话代码不用改
class GameFactory {
public:
    using Creator = std::function<std::unique_ptr<Game>(int)>;
    static constexpr int kMinSize = 8;
    static constexpr int kMaxSize = 19;

    static std::unique_ptr<Game> create(const std::string& type, int size);
    static void registerType(const std::string& type, Creator creator);
    static bool hasType(const std::string& type);
    static std::vector<std::string> types();

private:
    static std::map<std::string, Creator>& registry();
};
