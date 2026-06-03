#include <opencv2/opencv.hpp>
#include "CameraSelector.hpp"
#include "CommandHandler.hpp"
#include "DocumentScanner.hpp"
#include "ScanLogger.hpp"
#include "TerminalUI.hpp"

using namespace cv;
using namespace std;

namespace {
// 输出目录相对于程序通常使用的 build 运行目录定义。
// CommandHandler 会在启动时扫描该目录，避免覆盖已有文档。
const string SCAN_DIRECTORY = "../Scans";
}

/** @ 许致中
 * 程序入口只负责组装模块并驱动实时循环。
 *
 * 图像算法、键盘命令、日志管理和显示逻辑分别委托给独立对象，
 * 使这里保持为容易阅读的应用层骨架。
 */
int main() {
    // UI 类最先创建，因此摄像头启动失败时也能使用统一面板报告错误。
    TerminalUI ui;

    // 摄像头选择器轮询可用设备，并让用户根据实时参考画面确认扫描摄像头。
    VideoCapture cap;
    CameraSelector cameraSelector(ui);
    if (!cameraSelector.selectCamera(cap)) {
        return -1;
    }

    // 这些对象均在 main 的栈上创建，生命周期覆盖整个实时扫描阶段。
    DocumentScanner processor(420, 596);
    ScanLogger logger("scan_history.txt");
    CommandHandler commandHandler(processor, logger, ui, cameraSelector, cap, SCAN_DIRECTORY);

    Mat frame, previewImage;

    // 首次绘制完整操作面板，并显示默认倍率与 Debug 状态。
    commandHandler.showReady();

    while (true) {
        // 摄像头偶尔可能返回空帧。空帧不送入图像算法，但仍然处理按键，
        // 使用户可以在设备异常时按 v 重新选择摄像头，或按 q 正常退出。
        cap.read(frame);

        if (!frame.empty()) {
            // 扫描器更新检测状态并返回实时预览；UI 根据命令层状态决定是否显示边缘图。
            previewImage = processor.process(frame);
            ui.showPreview(previewImage, processor.getDebugImage(), commandHandler.isDebugEnabled());
        }

        // 命令处理器返回 false 时，用户已按下 q 或 Esc，请求结束实时循环。
        if (!commandHandler.handleNextCommand(30)) {
            break;
        }
    }

    return 0;
}
