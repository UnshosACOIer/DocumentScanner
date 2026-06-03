#include "CameraSelector.hpp"

#include <algorithm>
#include <opencv2/core/utils/logger.hpp>

using namespace cv;
using namespace std;

CameraSelector::CameraSelector(TerminalUI& ui) : ui(ui) {}

/** @ 毛籽杰
 * 选择模式在单独的预览窗口中展示未经文档处理的原始摄像头画面。
 *
 * 进入模式前先释放主循环当前持有的设备，确保独占型摄像头也能被重新探测。
 * 如果用户取消选择，方法会尝试恢复此前确认的设备，使运行期切换可以安全退出。
 */
bool CameraSelector::selectCamera(VideoCapture& capture) {
    const int previousCameraIndex = selectedCameraIndex;
    capture.release();

    const vector<int> availableCameras = discoverAvailableCameras();
    if (availableCameras.empty()) {
        ui.closeCameraSelectionPreview();
        ui.showCameraSelectionUnavailable();
        if (previousCameraIndex >= 0) {
            openCamera(capture, previousCameraIndex);
        }
        return false;
    }

    auto previousCamera = find(availableCameras.begin(), availableCameras.end(), previousCameraIndex);
    size_t currentPosition = previousCamera == availableCameras.end()
        ? 0
        : static_cast<size_t>(distance(availableCameras.begin(), previousCamera));

    openCamera(capture, availableCameras[currentPosition]);
    ui.showCameraSelection(availableCameras[currentPosition], currentPosition + 1,
                           availableCameras.size());

    while (true) {
        const int cameraIndex = availableCameras[currentPosition];

        Mat frame;
        capture.read(frame);
        if (!frame.empty()) {
            ui.showCameraSelectionPreview(frame);
        }

        const char key = ui.pollKey(30);
        if (key == 'n' || key == 'N') {
            currentPosition = (currentPosition + 1) % availableCameras.size();
            openCamera(capture, availableCameras[currentPosition]);
            ui.showCameraSelection(availableCameras[currentPosition], currentPosition + 1,
                                   availableCameras.size());
        } else if (key == '\r' || key == '\n' || key == 's' || key == 'S') {
            selectedCameraIndex = cameraIndex;
            ui.closeCameraSelectionPreview();
            return true;
        } else if (key == 'q' || key == 27) {
            capture.release();
            ui.closeCameraSelectionPreview();
            if (previousCameraIndex >= 0) {
                openCamera(capture, previousCameraIndex);
            } else {
                ui.showCameraSelectionCancelledAtStartup();
            }
            return false;
        }
    }
}

int CameraSelector::getSelectedCameraIndex() const {
    return selectedCameraIndex;
}

vector<int> CameraSelector::discoverAvailableCameras() const {
    vector<int> availableCameras;

    // 探测不存在的索引是正常行为。临时静默 OpenCV 底层警告，避免污染 UI 面板。
    const auto previousLogLevel = utils::logging::getLogLevel();
    utils::logging::setLogLevel(utils::logging::LOG_LEVEL_SILENT);

    for (int cameraIndex = 0; cameraIndex <= MAX_CAMERA_INDEX; cameraIndex++) {
        VideoCapture probe(cameraIndex);
        if (probe.isOpened()) {
            availableCameras.push_back(cameraIndex);
        }
    }

    utils::logging::setLogLevel(previousLogLevel);
    return availableCameras;
}

bool CameraSelector::openCamera(VideoCapture& capture, int cameraIndex) const {
    capture.release();
    return capture.open(cameraIndex);
}
