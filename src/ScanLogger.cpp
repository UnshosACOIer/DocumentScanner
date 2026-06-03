#include "ScanLogger.hpp"
#include <algorithm>
#include <fstream>
#include <chrono>
#include <ctime>
#include <dirent.h>
#include <regex>

// 构造阶段只保存路径，避免创建日志器时产生不必要的文件系统副作用。
ScanLogger::ScanLogger(const std::string& path) : logFilePath(path) {}

/** @ 高钦鹏
 * 以追加模式写入日志，保留此前所有扫描历史。
 * std::ctime 生成的文本自带换行，因此 Action 会自然出现在下一行。
 */
bool ScanLogger::logAction(const std::string& message) {
    std::ofstream outFile(logFilePath, std::ios::app);
    
    if (outFile.is_open()) {
        auto now = std::chrono::system_clock::now();
        std::time_t now_time = std::chrono::system_clock::to_time_t(now);
        
        outFile << "Time: " << std::ctime(&now_time) 
                << "Action: " << message << "\n" 
                << "---------------------------\n";
        outFile.close();
        return true;
    } else {
        return false;
    }
}

/**
 * 在指定目录中寻找形如 doc_数字.jpg 的文件，并返回最大数字加一。
 *
 * 目录内的其他文件会被忽略。即使已有编号存在缺口，也继续使用最大编号之后
 * 的值，而不是复用缺口，从而最大限度降低覆盖旧扫描件的风险。
 */
int ScanLogger::getNextImageIndex(const std::string& directory) const {
    // 无法打开目录时按空目录处理，让首次保存从 doc_0.jpg 开始尝试。
    DIR* dir = opendir(directory.c_str());
    if (dir == nullptr) {
        return 0;
    }

    // 正则表达式限制完整文件名，避免将 doc_1.jpg.bak 等文件误认为扫描件。
    const std::regex filenamePattern("^doc_([0-9]+)\\.jpg$");
    int nextIndex = 0;

    // 每次命中都保留更大的“现有编号 + 1”，最终得到不会覆盖旧文件的编号。
    while (dirent* entry = readdir(dir)) {
        std::cmatch match;
        if (std::regex_match(entry->d_name, match, filenamePattern)) {
            nextIndex = std::max(nextIndex, std::stoi(match[1].str()) + 1);
        }
    }

    closedir(dir);
    return nextIndex;
}
