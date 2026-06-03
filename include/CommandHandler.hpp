#ifndef COMMANDHANDLER_HPP
#define COMMANDHANDLER_HPP

#include "CameraSelector.hpp"
#include "ImageProcessor.hpp"
#include "ScanLogger.hpp"
#include "TerminalUI.hpp"

#include <string>

/**
 * 键盘命令分派器。
 *
 * 该类协调处理器、日志器、摄像头选择器和 UI：解释按键含义、维护当前
 * Debug 状态、分配输出编号，并执行摄像头切换与完整保存流程。
 * 主循环只需要调用 handleNextCommand。
 */
class CommandHandler {
public:
    /**
     * 注入业务依赖并扫描输出目录，初始化下一张文档的编号。
     * 引用成员不拥有这些对象，它们的生命周期由 main 函数管理。
     */
    CommandHandler(ImageProcessor& processor, ScanLogger& logger, TerminalUI& ui,
                   CameraSelector& cameraSelector, cv::VideoCapture& capture,
                   const std::string& scanDirectory);

    // 显示等待文档进入识别区域的常驻面板。
    void showReady() const;

    /**
     * 等待并处理一次按键。
     * 返回 false 表示用户要求退出；返回 true 表示主循环应继续运行。
     */
    bool handleNextCommand(int delayMilliseconds);

    // 向实时预览逻辑暴露当前 Debug 窗口开关状态。
    bool isDebugEnabled() const;

private:
    // 由外部创建并保证在命令处理器生命周期内持续有效的协作对象。
    ImageProcessor& processor;
    ScanLogger& logger;
    TerminalUI& ui;
    CameraSelector& cameraSelector;
    cv::VideoCapture& capture;

    // 图像输出目录和下一次保存使用的编号。
    std::string scanDirectory;
    int nextImageIndex;

    // 命令层保存 Debug 状态，用于驱动 UI 窗口和状态面板。
    bool debugEnabled = false;

    // 执行提取检查、图像写入、日志记录和保存结果确认。
    void saveDocument();
};

#endif
