#include "TerminalUI.hpp"

#include <iomanip>
#include <iostream>
#include <sstream>

using namespace cv;
using namespace std;

namespace { // @ 林键浩
// OpenCV 窗口名集中定义，避免创建、更新和销毁窗口时字符串不一致。
const char* PREVIEW_WINDOW = "Camera Preview";
const char* CAMERA_SELECTION_WINDOW = "Camera Selection Preview";
const char* DEBUG_WINDOW = "Debug: Threshold Image";
const char* SCANNED_WINDOW = "Scanned Document";

// 倍率始终显示一位小数，使 3.0x、3.5x 等状态在面板中保持统一格式。
string formatScale(float outputScale) {
    ostringstream text;
    text << fixed << setprecision(1) << outputScale << "x";
    return text.str();
}
}

// 以下 show* 方法只负责选择状态文本；统一布局由 render 生成。
void TerminalUI::showCameraOpenFailed() const {
    render("错误：无法打开摄像头，请检查设备连接和摄像头编号。", 3.0f, false);
}

void TerminalUI::showCameraSelection(int cameraIndex, size_t currentPosition,
                                     size_t cameraCount) const {
    clearConsole();
    cout << "============================================================\n";
    cout << "                      摄像头选择模式\n";
    cout << "============================================================\n";
    cout << "  当前设备：摄像头 " << cameraIndex
         << "    候选位置：" << currentPosition << " / " << cameraCount << '\n';
    cout << "------------------------------------------------------------\n";
    cout << "  n       切换到下一个可用摄像头\n";
    cout << "  Enter   确认当前摄像头\n";
    cout << "  s       确认当前摄像头\n";
    cout << "  q / Esc 取消选择并尽量恢复原摄像头\n";
    cout << "------------------------------------------------------------\n";
    cout << "请查看摄像头参考窗口，然后选择需要用于扫描的设备。\n";
    cout << "============================================================\n";
}

void TerminalUI::showCameraSelectionUnavailable() const {
    clearConsole();
    cout << "============================================================\n";
    cout << "                      摄像头选择模式\n";
    cout << "============================================================\n";
    cout << "错误：没有发现可由 OpenCV 打开的摄像头。\n";
    cout << "请检查设备连接和系统权限。\n";
    cout << "============================================================\n";
}

void TerminalUI::showCameraSelectionCancelledAtStartup() const {
    clearConsole();
    cout << "============================================================\n";
    cout << "                      摄像头选择模式\n";
    cout << "============================================================\n";
    cout << "状态：已取消摄像头选择，程序即将退出。\n";
    cout << "============================================================\n";
}

void TerminalUI::showCameraChanged(int cameraIndex, float outputScale, bool debugEnabled) const {
    render("状态：已切换到摄像头 " + to_string(cameraIndex) + "。",
           outputScale, debugEnabled);
}

void TerminalUI::showCameraSelectionCancelled(float outputScale, bool debugEnabled) const {
    render("状态：已取消摄像头切换，继续使用原摄像头。",
           outputScale, debugEnabled);
}

void TerminalUI::showReady(float outputScale, bool debugEnabled) const {
    render("状态：等待文档进入识别区域。", outputScale, debugEnabled);
}

void TerminalUI::showDebugChanged(float outputScale, bool debugEnabled) const {
    render(string("状态：Debug 模式已") + (debugEnabled ? "开启。" : "关闭。"),
           outputScale, debugEnabled);
}

void TerminalUI::showScaleChanged(float outputScale, bool debugEnabled) const {
    render("状态：保存图像倍率已调整为 " + formatScale(outputScale) + "。",
           outputScale, debugEnabled);
}

void TerminalUI::showDocumentMissing(float outputScale, bool debugEnabled) const {
    render("提示：尚未锁定完整文档，请等待绿色提示框出现后再保存。",
           outputScale, debugEnabled);
}

void TerminalUI::showSaveFailed(const string& filename, float outputScale, bool debugEnabled) const {
    render("错误：无法写入文件 " + filename, outputScale, debugEnabled);
}

void TerminalUI::showSaveSuccess(const string& filename, float outputScale,
                                 bool debugEnabled, bool logged) const {
    const string logStatus = logged ? "" : "\n提示：本次操作未能写入日志。";
    render("成功提取：" + filename + logStatus + "\n"
           "请查看提取结果，按下 c 键确认并继续下一次扫描。",
           outputScale, debugEnabled);
}

/**
 * 始终刷新主预览窗口。Debug 模式开启时额外刷新边缘图窗口；
 * Debug 关闭后只销毁一次边缘图窗口，避免每帧重复执行窗口销毁操作。
 */
void TerminalUI::showPreview(const Mat& previewImage, const Mat& debugImage, bool debugEnabled) {
    imshow(PREVIEW_WINDOW, previewImage);

    if (debugEnabled && !debugImage.empty()) {
        imshow(DEBUG_WINDOW, debugImage);
        debugWindowVisible = true;
    } else if (debugWindowVisible) {
        destroyWindow(DEBUG_WINDOW);
        debugWindowVisible = false;
    }
}

void TerminalUI::showCameraSelectionPreview(const Mat& previewImage) {
    imshow(CAMERA_SELECTION_WINDOW, previewImage);
    cameraSelectionWindowVisible = true;
}

void TerminalUI::closeCameraSelectionPreview() {
    if (cameraSelectionWindowVisible) {
        destroyWindow(CAMERA_SELECTION_WINDOW);
        cameraSelectionWindowVisible = false;
    }
}

// waitKey 不仅读取按键，也让 OpenCV 窗口处理重绘和系统事件。
char TerminalUI::pollKey(int delayMilliseconds) const {
    return static_cast<char>(waitKey(delayMilliseconds));
}

/**
 * 保存成功后展示静态结果，要求用户明确按 c 确认。
 * 这样用户可以检查透视校正和裁切效果，再返回实时预览。
 */
void TerminalUI::showScannedDocumentAndWait(const Mat& extractedImage) const {
    imshow(SCANNED_WINDOW, extractedImage);
    while (true) {
        const char key = static_cast<char>(waitKey(0));
        if (key == 'c' || key == 'C') {
            destroyWindow(SCANNED_WINDOW);
            return;
        }
    }
}

void TerminalUI::clearConsole() const {
    // ANSI 3J 清空回滚缓冲区，2J 清空当前屏幕，H 将光标移回左上角。
    // 三者结合后，每次状态变化只保留最新面板，向上翻页也不会看到旧状态。
    cout << "\033[3J\033[2J\033[H" << flush;
}

/**
 * 所有终端状态都通过同一布局绘制。
 * render 每次先清屏，再完整打印快捷键、运行参数和状态文本，确保用户在
 * 任意操作之后都能看到完整上下文，而不是零散追加的一行提示。
 */
void TerminalUI::render(const string& status, float outputScale, bool debugEnabled) const {
    clearConsole();
    cout << "============================================================\n";
    cout << "                     实时文档扫描器\n";
    cout << "============================================================\n";
    cout << "  s       保存当前识别到的文档\n";
    cout << "  d       开启或关闭二值化 Debug 窗口\n";
    cout << "  v       重新选择扫描摄像头\n";
    cout << "  + / -   调整保存图像倍率，每次 0.5x\n";
    cout << "  q       退出程序\n";
    cout << "------------------------------------------------------------\n";
    cout << "  当前倍率：" << formatScale(outputScale)
         << "    Debug：" << (debugEnabled ? "开启" : "关闭") << '\n';
    cout << "------------------------------------------------------------\n";
    cout << status << '\n';
    cout << "============================================================\n";
}
