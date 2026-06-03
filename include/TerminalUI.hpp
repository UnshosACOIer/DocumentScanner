#ifndef TERMINALUI_HPP
#define TERMINALUI_HPP

#include <opencv2/opencv.hpp>
#include <cstddef>
#include <string>

/**
 * 终端面板与 OpenCV 窗口的统一显示层。
 *
 * 其他模块不直接调用 cout、imshow、waitKey 或 destroyWindow。
 * 所有用户可见信息集中在这里，便于保持终端布局一致，并避免业务代码
 * 与具体显示方式耦合。
 */
class TerminalUI {
public:
    // 显示无法打开摄像头的启动失败面板。
    void showCameraOpenFailed() const;

    // 显示摄像头选择模式及当前候选设备信息。
    void showCameraSelection(int cameraIndex, std::size_t currentPosition,
                             std::size_t cameraCount) const;

    // 提示当前环境中没有发现可打开的摄像头。
    void showCameraSelectionUnavailable() const;

    // 提示用户在程序启动阶段取消了摄像头选择。
    void showCameraSelectionCancelledAtStartup() const;

    // 显示运行期摄像头切换结果。
    void showCameraChanged(int cameraIndex, float outputScale, bool debugEnabled) const;
    void showCameraSelectionCancelled(float outputScale, bool debugEnabled) const;

    // 显示等待扫描的常驻操作面板。
    void showReady(float outputScale, bool debugEnabled) const;

    // 在用户切换 Debug 模式后刷新状态面板。
    void showDebugChanged(float outputScale, bool debugEnabled) const;

    // 在用户调整导出倍率后刷新状态面板。
    void showScaleChanged(float outputScale, bool debugEnabled) const;

    // 提示当前尚无可以保存的完整文档。
    void showDocumentMissing(float outputScale, bool debugEnabled) const;

    // 提示图像文件写入失败。
    void showSaveFailed(const std::string& filename, float outputScale, bool debugEnabled) const;

    // 显示保存结果，并在日志写入失败时附加非致命提示。
    void showSaveSuccess(const std::string& filename, float outputScale,
                         bool debugEnabled, bool logged) const;

    // 刷新实时预览；Debug 开启时同步管理预处理图窗口。
    void showPreview(const cv::Mat& previewImage, const cv::Mat& debugImage, bool debugEnabled);

    // 显示或关闭选择模式下未经处理的摄像头参考画面。
    void showCameraSelectionPreview(const cv::Mat& previewImage);
    void closeCameraSelectionPreview();

    // 等待指定毫秒数并返回 OpenCV 窗口捕获到的按键。
    char pollKey(int delayMilliseconds) const;

    // 展示保存后的静态文档，并阻塞等待用户按 c 键确认。
    void showScannedDocumentAndWait(const cv::Mat& extractedImage) const;

private:
    // 记录 Debug 窗口是否已创建，确保关闭操作只执行一次。
    bool debugWindowVisible = false;

    // 记录摄像头选择预览窗口是否已创建。
    bool cameraSelectionWindowVisible = false;

    // 清空可见终端内容和回滚缓冲区，并将光标复位到左上角。
    void clearConsole() const;

    // 用统一布局绘制操作说明、运行参数和本次状态信息。
    void render(const std::string& status, float outputScale, bool debugEnabled) const;
};

#endif
