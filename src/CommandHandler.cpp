#include "CommandHandler.hpp"
#include <opencv2/opencv.hpp>

using namespace cv;
using namespace std;

/** @ 巫嘉发
 * 命令处理器只保存协作对象的引用，不接管它们的所有权。
 * 初始化 nextImageIndex 时检查现有文件，确保程序重启后继续递增编号。
 */
CommandHandler::CommandHandler(ImageProcessor& processor, ScanLogger& logger, TerminalUI& ui,
                               CameraSelector& cameraSelector, VideoCapture& capture,
                               const string& scanDirectory)
    : processor(processor),
      logger(logger),
      ui(ui),
      cameraSelector(cameraSelector),
      capture(capture),
      scanDirectory(scanDirectory),
      nextImageIndex(logger.getNextImageIndex(scanDirectory)) {}

void CommandHandler::showReady() const {
    ui.showReady(processor.getOutputScale(), debugEnabled);
}

/**
 * OpenCV 的 waitKey 同时承担窗口事件泵和按键读取职责，因此即使用户没有输入，
 * 主循环也需要周期性调用本方法。未识别按键会被忽略，不改变任何业务状态。
 */
bool CommandHandler::handleNextCommand(int delayMilliseconds) {
    const char key = ui.pollKey(delayMilliseconds);

    // q 和 Esc 均表示退出。调用方收到 false 后负责结束主循环。
    if (key == 'q' || key == 27) {
        return false;
    }

    // d 切换边缘图窗口；v 进入摄像头选择；等号和下划线兼容部分键盘布局下的 +/- 输入。
    if (key == 'd' || key == 'D') {
        debugEnabled = processor.toggleDebugMode();
        ui.showDebugChanged(processor.getOutputScale(), debugEnabled);
    } else if (key == '+' || key == '=') {
        processor.adjustOutputScale(0.5f);
        ui.showScaleChanged(processor.getOutputScale(), debugEnabled);
    } else if (key == '-' || key == '_') {
        processor.adjustOutputScale(-0.5f);
        ui.showScaleChanged(processor.getOutputScale(), debugEnabled);
    } else if (key == 'v' || key == 'V') {
        if (cameraSelector.selectCamera(capture)) {
            ui.showCameraChanged(cameraSelector.getSelectedCameraIndex(),
                                 processor.getOutputScale(), debugEnabled);
        } else if (capture.isOpened()) {
            ui.showCameraSelectionCancelled(processor.getOutputScale(), debugEnabled);
        } else {
            ui.showCameraOpenFailed();
        }
    } else if (key == 's' || key == 'S') {
        saveDocument();
    }

    return true;
}

bool CommandHandler::isDebugEnabled() const {
    return debugEnabled;
}

/**
 * 保存命令按照“提取检查 -> 图像写入 -> 编号递增 -> 日志记录 -> 用户确认”
 * 的顺序执行。只有图像成功写入磁盘后才递增编号，避免写入失败造成编号跳跃。
 */
void CommandHandler::saveDocument() {
    // getExtracted 为空表示扫描器尚未稳定锁定完整文档。
    Mat extracted = processor.getExtracted();
    if (extracted.empty()) {
        ui.showDocumentMissing(processor.getOutputScale(), debugEnabled);
        return;
    }

    // 文件名严格遵循 doc_N.jpg 格式，与 ScanLogger 的编号扫描规则保持一致。
    const string filename = scanDirectory + "/doc_" + to_string(nextImageIndex) + ".jpg";
    if (!imwrite(filename, extracted)) {
        ui.showSaveFailed(filename, processor.getOutputScale(), debugEnabled);
        return;
    }

    // 日志失败不会撤销已经成功写入的图像；UI 会将其作为非致命提示展示。
    nextImageIndex++;
    const bool logged = logger.logAction("Saved file: " + filename);

    ui.showSaveSuccess(filename, processor.getOutputScale(), debugEnabled, logged);
    ui.showScannedDocumentAndWait(extracted);
    showReady();
}
