#include "recording.h"
#include <istream>
#include <ostream>

bool Recording::writeTo(std::ostream& out) const {
    if (frames.empty()) return false;
    frames.back().writeTo(out);  // 旧格式：只认这一段也能读档
    out << "blackName " << blackName << "\n"
        << "whiteName " << whiteName << "\n"
        << "frames " << frames.size() << "\n";
    for (auto& f : frames) f.writeTo(out);
    return static_cast<bool>(out);
}

bool Recording::readFrom(std::istream& in) {
    frames.clear();
    blackName = whiteName = "游客";

    GameMemento last;
    if (!last.readFrom(in)) return false;
    frames.push_back(last);

    // 可选段：旧存档到这里已经结束，读不到就按“只有一帧的游客对局”处理
    std::string key;
    if (!(in >> key) || key != "blackName") return true;
    if (!(in >> blackName)) return false;
    if (!(in >> key >> whiteName) || key != "whiteName") return false;
    long long n = 0;
    if (!(in >> key >> n) || key != "frames" || n <= 0 || n > 100000) return false;

    std::vector<GameMemento> all;
    all.reserve(static_cast<size_t>(n));
    for (long long i = 0; i < n; i++) {
        GameMemento m;
        if (!m.readFrom(in)) return false;
        all.push_back(m);
    }
    if (all.empty() || all.front().gameType != last.gameType) return false;
    frames = std::move(all);
    return true;
}
