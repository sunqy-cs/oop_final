#include "game_factory.h"
#include "go_game.h"
#include "gomoku_game.h"
#include "othello_game.h"

std::map<std::string, GameFactory::Creator>& GameFactory::registry() {
    static std::map<std::string, Creator> table = {
        {"go", [](int n) { return std::make_unique<GoGame>(n); }},
        {"gomoku", [](int n) { return std::make_unique<GomokuGame>(n); }},
        {"othello", [](int n) { return std::make_unique<OthelloGame>(n); }},
    };
    return table;
}

std::unique_ptr<Game> GameFactory::create(const std::string& type, int size) {
    auto it = registry().find(type);
    if (it == registry().end() || size < kMinSize || size > kMaxSize) return nullptr;
    return it->second(size);
}

void GameFactory::registerType(const std::string& type, Creator creator) { registry()[type] = std::move(creator); }

bool GameFactory::hasType(const std::string& type) { return registry().count(type) > 0; }

std::vector<std::string> GameFactory::types() {
    std::vector<std::string> v;
    for (auto& kv : registry()) v.push_back(kv.first);
    return v;
}
