#pragma once
#include <iosfwd>
#include <string>
#include <vector>
#include "memento.h"

// 录像：一局棋从开局到当前的全部局面快照，附带双方显示名。
// 文件前半部分是最后一帧的 GameMemento（与旧版存档格式完全一致，
// 旧存档可以直接读取），后半部分追加双方名字和整段回放帧序列。
struct Recording {
    std::vector<GameMemento> frames;  // frames[0] 为开局，frames.back() 为当前局面
    std::string blackName = "游客";
    std::string whiteName = "游客";

    bool writeTo(std::ostream& out) const;
    bool readFrom(std::istream& in);

    bool empty() const { return frames.empty(); }
    int frameCount() const { return static_cast<int>(frames.size()); }
};
