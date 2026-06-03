#ifndef CAMERASELECTOR_HPP
#define CAMERASELECTOR_HPP

#include "TerminalUI.hpp"

#include <opencv2/opencv.hpp>
#include <vector>

/**
 * 摄像头选择器。
 *
 * OpenCV 没有提供跨平台的摄像头枚举接口，因此选择器通过依次尝试打开
 * 常见设备索引来发现可用摄像头。选择模式会显示当前候选设备的实时画面，
 * 用户可以切换、确认或取消，并在运行期间重新进入该流程。
 */
class CameraSelector {
public:
    explicit CameraSelector(TerminalUI& ui);

    /**
     * 扫描可用设备并进入交互式选择模式。
     * 成功确认后 capture 持有所选摄像头；取消时尽量恢复进入选择模式前的设备。
     */
    bool selectCamera(cv::VideoCapture& capture);

    // 返回最近一次确认选择的摄像头索引；尚未选择时为 -1。
    int getSelectedCameraIndex() const;

private:
    // 探测范围覆盖常见本地摄像头索引，同时避免无限扫描不存在的设备。
    static const int MAX_CAMERA_INDEX = 15;

    TerminalUI& ui;
    int selectedCameraIndex = -1;

    // 返回当前环境中能够被 OpenCV 成功打开的设备索引。
    std::vector<int> discoverAvailableCameras() const;

    // 释放已有设备并打开指定索引。
    bool openCamera(cv::VideoCapture& capture, int cameraIndex) const;
};

#endif
