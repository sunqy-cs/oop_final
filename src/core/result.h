#pragma once
#include <string>

// 后端操作结果：ok 为 false 时 message 是失败原因
struct Result {
    bool ok;
    std::string message;
};
