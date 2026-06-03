#include "DocumentScanner.hpp"
#include <limits>

using namespace cv;
using namespace std;

// 构造函数保存扫描配置。当前透视尺寸由实际角点距离自适应计算。
DocumentScanner::DocumentScanner(float width, float height, int cropValue) 
    : w(width), h(height), cropVal(cropValue) {}

/** @ 毛籽杰
 * 将原始彩色帧转换为只包含最佳文档外框的单通道边缘图。
 *
 * 处理流程：
 * 1. 灰度化并使用较宽的高斯核抑制文字细节、桌面纹理和局部反光。
 * 2. 使用较低的 Canny 下阈值保留光线不足时仍然较弱的纸张边缘。
 * 3. 使用闭运算连接短小断裂。
 * 4. 对外部轮廓生成凸包，将轻微毛刺和边缘缺口规整为稳定候选区域。
 * 5. 从面积合理的四边形中选择最靠近画面中心的一项。
 * 6. 重新绘制干净闭环，交给后续 getContours 使用。
 *
 * 最后一步刻意丢弃内部文字和背景边缘，使后续轮廓选择保持简单稳定。
 */
Mat DocumentScanner::preProcessing(const Mat& img) {
    Mat imgGray, imgBlur, imgCanny, imgClosed;
    cvtColor(img, imgGray, COLOR_BGR2GRAY);

    // 9x9 模糊核在当前摄像头分辨率下能够压制文字，同时保留纸张边界。
    GaussianBlur(imgGray, imgBlur, Size(9, 9), 0);
    Canny(imgBlur, imgCanny, 5, 80);

    // 3x3 矩形闭运算连接相邻边缘像素，默认锚点自动位于核中心。
    Mat kernel = getStructuringElement(MORPH_RECT, Size(3, 3));
    morphologyEx(imgCanny, imgClosed, MORPH_CLOSE, kernel);

    // 使用副本查找轮廓，因为 findContours 允许修改传入图像。
    vector<vector<Point>> contours;
    findContours(imgClosed.clone(), contours, RETR_EXTERNAL, CHAIN_APPROX_SIMPLE);

    // 排除占据大半画面的背景组件，并优先选择靠近取景器中心的文档。
    vector<Point> bestQuad;
    double bestDistance = numeric_limits<double>::max();
    const double maxCandidateArea = img.rows * img.cols * 0.5;
    const Point2f imageCenter(img.cols * 0.5f, img.rows * 0.5f);

    for (const vector<Point>& contour : contours) {
        // 凸包能够修复文档边缘上的局部缺口，并消除向内凹陷造成的额外角点。
        vector<Point> hull, quad;
        convexHull(contour, hull);

        // 面积下限过滤文字块等小区域，上限过滤桌面或画面边界形成的大组件。
        const double area = contourArea(hull);
        if (area <= 20000 || area >= maxCandidateArea) {
            continue;
        }

        // 使用周长比例作为近似精度，使参数随文档在画面中的尺寸自适应变化。
        const double perimeter = arcLength(hull, true);
        approxPolyDP(hull, quad, 0.03 * perimeter, true);
        if (quad.size() != 4) {
            continue;
        }

        // 面积矩用于计算候选四边形质心；退化轮廓没有有效质心，应直接跳过。
        const Moments shapeMoments = moments(quad);
        if (shapeMoments.m00 == 0) {
            continue;
        }

        // 摄像头取景时文档通常位于画面中央，因此中心距离可以抑制两侧背景干扰。
        const Point2f candidateCenter(
            static_cast<float>(shapeMoments.m10 / shapeMoments.m00),
            static_cast<float>(shapeMoments.m01 / shapeMoments.m00));
        const double distance = norm(candidateCenter - imageCenter);

        if (distance < bestDistance) {
            bestDistance = distance;
            bestQuad = quad;
        }
    }

    // 只输出最终候选四边形，避免后续轮廓提取再次受到背景和内部文字影响。
    Mat cleanEdges = Mat::zeros(img.size(), CV_8UC1);
    if (!bestQuad.empty()) {
        drawContours(cleanEdges, vector<vector<Point>>{ bestQuad }, -1, Scalar(255), 2);
    }

    return cleanEdges;
}

/**
 * 从预处理边缘图中选择面积最大的闭合四边形。
 *
 * preProcessing 已经输出规整后的候选外框，因此这里保留一个轻量的二次检查：
 * 忽略小轮廓、按周长近似多边形，并只接受四个顶点的最大区域。
 */
vector<Point> DocumentScanner::getContours(const Mat& image, Mat& drawImg) {
    // RETR_EXTERNAL 只保留最外层轮廓，避免纸张内部内容进入候选集合。
    vector<vector<Point>> contours;
    vector<Vec4i> hierarchy;
    findContours(image, contours, hierarchy, RETR_EXTERNAL, CHAIN_APPROX_SIMPLE);

    vector<vector<Point>> conPoly(contours.size());
    vector<Point> biggest;
    int maxArea = 0;

    for (size_t i = 0; i < contours.size(); i++) {
        // 小区域通常来自残留噪声，不值得执行后续多边形近似。
        int area = contourArea(contours[i]);
        if (area > 2000) {
            float peri = arcLength(contours[i], true);
            approxPolyDP(contours[i], conPoly[i], 0.02 * peri, true);

            if (area > maxArea && conPoly[i].size() == 4) {
                biggest = { conPoly[i][0], conPoly[i][1], conPoly[i][2], conPoly[i][3] };
                maxArea = area;
            }
        }
    }
    return biggest;
}

/**
 * 将四个无序角点排列为左上、右上、左下、右下。
 *
 * 对于普通透视四边形：
 * - x + y 最小的是左上角，最大的是右下角。
 * - x - y 最大的是右上角，最小的是左下角。
 * 固定顺序是 getPerspectiveTransform 正确建立点对应关系的前提。
 */
vector<Point> DocumentScanner::reorder(const vector<Point>& points) {
    vector<Point> newPoints;
    vector<int> sumPoints, subPoints;

    for (int i = 0; i < 4; i++) {
        sumPoints.push_back(points[i].x + points[i].y);
        subPoints.push_back(points[i].x - points[i].y);
    }

    newPoints.push_back(points[min_element(sumPoints.begin(), sumPoints.end()) - sumPoints.begin()]); // 左上
    newPoints.push_back(points[max_element(subPoints.begin(), subPoints.end()) - subPoints.begin()]); // 右上
    newPoints.push_back(points[min_element(subPoints.begin(), subPoints.end()) - subPoints.begin()]); // 左下
    newPoints.push_back(points[max_element(sumPoints.begin(), sumPoints.end()) - sumPoints.begin()]); // 右下

    return newPoints;
}

/**
 * 将文档四边形透视校正为正视矩形。
 *
 * 输出尺寸由实际检测到的两组对边决定：宽度取上下边较长者，高度取左右边
 * 较长者。这样能够尽量保留输入帧中的有效像素，不依赖固定纸张尺寸。
 */
Mat DocumentScanner::getWarp(const Mat& img, vector<Point> points) {
    // 比较上下边长度，使用较长者作为透视结果宽度。
    float widthTop = cv::norm(points[1] - points[0]);    // 右上角到左上角
    float widthBottom = cv::norm(points[3] - points[2]); // 右下角到左下角
    float maxWidth = std::max(widthTop, widthBottom);

    // 比较左右边长度，使用较长者作为透视结果高度。
    float heightLeft = cv::norm(points[2] - points[0]);  // 左下角到左上角
    float heightRight = cv::norm(points[3] - points[1]); // 右下角到右上角
    float maxHeight = std::max(heightLeft, heightRight);

    // 源点和目标点使用相同角点顺序，建立四边形到矩形的对应关系。
    Point2f src[4] = { points[0], points[1], points[2], points[3] };
    Point2f dst[4] = { {0.0f, 0.0f}, {maxWidth, 0.0f}, {0.0f, maxHeight}, {maxWidth, maxHeight} };

    Mat matrix = getPerspectiveTransform(src, dst);
    Mat imgWarp;
    // 输出缓冲区尺寸与目标矩形保持一致，避免额外空白区域。
    warpPerspective(img, imgWarp, matrix, Point(maxWidth, maxHeight));
    return imgWarp;
}

/**
 * 处理一帧实时图像并更新扫描器状态。
 *
 * 状态机将单帧检测结果转换为稳定锁定状态：
 * - 检测成功时累加计数，达到上限后锁定文档。
 * - 检测失败时快速扣减计数，降到零后解除锁定。
 * - 已锁定时使用 EMA 平滑角点，降低预览框抖动。
 * - 短暂检测失败但尚未解锁时继续使用缓存角点，防止画面闪烁。
 */
Mat DocumentScanner::process(const Mat& input) {
    if (input.empty()) return input;

    // 预处理图同时用于轮廓提取和可选 Debug 窗口。
    Mat imgOriginal = input.clone(); 
    Mat imgThre = preProcessing(imgOriginal);
    lastDebugImage = imgThre;

    vector<Point> initialPoints = getContours(imgThre, imgOriginal);
    
    // 检测到完整四边形时增加置信计数，并刷新缓存角点。
    if (initialPoints.size() == 4) {
        detectionCounter++;
        if (detectionCounter > MAX_DETECT_FRAMES) {
            detectionCounter = MAX_DETECT_FRAMES;
        }

        vector<Point> currentPoints = reorder(initialPoints);

        // 尚未锁定时直接跟随检测结果，以便快速捕获新目标。
        if (lastValidPoints.empty() || !isLocked) {
            lastValidPoints = currentPoints;
        } else {
            // 锁定后使用一阶低通滤波：新缓存 = 旧缓存 * 0.8 + 当前检测 * 0.2。
            // 较小 alpha 能减少边缘像素波动造成的角点跳动，但会增加少量跟随延迟。
            float alpha = 0.2f; // EMA 中当前帧坐标的权重
            for (int i = 0; i < 4; i++) {
                lastValidPoints[i].x = lastValidPoints[i].x * (1.0f - alpha) + currentPoints[i].x * alpha;
                lastValidPoints[i].y = lastValidPoints[i].y * (1.0f - alpha) + currentPoints[i].y * alpha;
            }
        }
    } else {
        // 检测失败时每帧扣 2，快速清除偶发杂波积累的低置信状态。
        detectionCounter -= 2;
        if (detectionCounter < 0) {
            detectionCounter = 0;
        }
    }

    // 计数到达上限才锁定；计数完全归零才解锁，为短暂丢帧保留缓冲空间。
    if (detectionCounter == MAX_DETECT_FRAMES) {
        isLocked = true;
    } else if (detectionCounter == 0) {
        isLocked = false;
    }

    // 只有锁定后才绘制提示框并刷新可保存结果，避免保存尚未稳定的瞬时轮廓。
    if (isLocked && lastValidPoints.size() == 4) {
        
        // 始终使用缓存角点绘框。短暂检测失败时缓存仍然有效，因此提示框不会闪烁。
        line(imgOriginal, lastValidPoints[0], lastValidPoints[1], Scalar(0, 255, 0), 4);
        line(imgOriginal, lastValidPoints[0], lastValidPoints[2], Scalar(0, 255, 0), 4);
        line(imgOriginal, lastValidPoints[3], lastValidPoints[2], Scalar(0, 255, 0), 4);
        line(imgOriginal, lastValidPoints[1], lastValidPoints[3], Scalar(0, 255, 0), 4);

        // 透视校正也使用缓存角点，使预览框与最终导出区域保持一致。
        Mat imgWarp = getWarp(input, lastValidPoints);
        
        // 裁切前验证尺寸，防止 cropVal 大于图像边长时构造非法 ROI。
        if (imgWarp.cols > 2 * cropVal && imgWarp.rows > 2 * cropVal) {
            Rect roi(cropVal, cropVal, imgWarp.cols - (2 * cropVal), imgWarp.rows - (2 * cropVal));
            lastExtracted = imgWarp(roi);
        } else {
            lastExtracted = Mat();
        }
    } else {
        lastExtracted = Mat(); 
    }
    return imgOriginal; 
}

/**
 * 获取保存用图像。
 *
 * 透视校正和裁切在 process 中完成；这里仅应用用户选择的导出倍率。
 * INTER_CUBIC 适用于放大文档图像，能够获得比最近邻插值更平滑的结果。
 */
Mat DocumentScanner::getExtracted() {
    if (lastExtracted.empty() || outputScale == 1.0f) {
        return lastExtracted;
    }

    Mat scaled;
    resize(lastExtracted, scaled, Size(), outputScale, outputScale, INTER_CUBIC);
    return scaled;
}

// 返回最近一帧预处理结果。Mat 使用引用计数复制，不会深拷贝整张图像。
Mat DocumentScanner::getDebugImage() const {
    return lastDebugImage;
}

// 切换算法侧 Debug 标志，并将切换后的值返回给命令层。
bool DocumentScanner::toggleDebugMode() {
    debugMode = !debugMode;
    return debugMode;
}

// 将输出倍率限制在 0.5x 到 10.0x，避免无效尺寸或意外占用过多内存。
float DocumentScanner::adjustOutputScale(float delta) {
    outputScale = std::max(0.5f, std::min(10.0f, outputScale + delta));
    return outputScale;
}

// 提供只读查询，使 UI 可以展示当前导出倍率。
float DocumentScanner::getOutputScale() const {
    return outputScale;
}
