#ifndef SCANLOGGER_HPP
#define SCANLOGGER_HPP

#include <string>

/**
 * 保存历史记录与输出文件编号管理器。
 *
 * 日志器不负责显示错误，也不直接保存图像。它只操作文本日志并检查
 * 已存在的 doc_N.jpg 文件，使 UI 层能够决定如何向用户报告结果。
 */
class ScanLogger {
private:
    // 文本日志文件路径。每次记录均以追加方式写入。
    std::string logFilePath;

public:
    // 保存日志文件路径，但不在构造阶段创建或打开文件。
    ScanLogger(const std::string& path);
    
    // 追加一条带时间戳的操作记录；写入成功时返回 true。
    bool logAction(const std::string& message);

    /**
     * 扫描目标目录中的 doc_N.jpg 文件并返回最大编号加一。
     * 与简单统计文件数量相比，这种方式能够处理编号缺口，避免覆盖旧文件。
     * 目录无法打开时返回 0，由调用方继续执行首次保存流程。
     */
    int getNextImageIndex(const std::string& directory) const;
};

#endif
