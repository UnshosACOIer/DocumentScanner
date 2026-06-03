#ifndef DOCUMENTSCANNER_HPP
#define DOCUMENTSCANNER_HPP

#include "ImageProcessor.hpp"
#include <opencv2/opencv.hpp>
#include <vector>

/**
 * 实时文档扫描器。
 *
 * 每一帧依次经过边缘预处理、四边形提取、跨帧防抖、角点平滑和透视校正。
 * 类内部缓存最近一次有效结果，使短暂识别失败不会立刻造成预览框闪烁。
 */
class DocumentScanner : public ImageProcessor {
private:
    // 预留的目标尺寸配置。当前透视输出使用检测到的文档边长自适应计算尺寸。
    float w, h;

    // 透视校正后从四周裁掉的像素数，用于去除纸张边缘残留。
    int cropVal;

    // 最近一次通过状态锁确认的裁切结果，以及最近一帧的预处理边缘图。
    cv::Mat lastExtracted;
    cv::Mat lastDebugImage;

    // Debug 模式由命令层切换；保存倍率仅影响最终导出，不影响轮廓检测。
    bool debugMode = false;
    float outputScale = 3.0f;
 
    // 跨帧防抖状态：连续识别会增加计数，识别失败会降低计数。
    int detectionCounter = 0;

    // 计数达到 10 帧后锁定目标，降到 0 后解除锁定。
    const int MAX_DETECT_FRAMES = 10;
    bool isLocked = false;

    // 按左上、右上、左下、右下顺序缓存最后一次有效角点。
    std::vector<cv::Point> lastValidPoints;

    // 从原始帧生成只包含最佳文档四边形的单通道边缘图。
    cv::Mat preProcessing(const cv::Mat& img);

    // 从边缘图中选出面积最大的四边形轮廓。
    std::vector<cv::Point> getContours(const cv::Mat& image, cv::Mat& drawImg);

    // 将四个无序角点整理为透视变换要求的固定顺序。
    std::vector<cv::Point> reorder(const std::vector<cv::Point>& points);

    // 根据四个有序角点执行自适应尺寸的透视校正。
    cv::Mat getWarp(const cv::Mat& img, std::vector<cv::Point> points);

public:
    // 配置目标尺寸占位值和透视结果裁边像素数。
    DocumentScanner(float width = 420.0f, float height = 596.0f, int cropValue = 10);
    ~DocumentScanner() override {}

    // 处理实时帧，更新内部缓存，并返回带绿色文档框的预览图。
    cv::Mat process(const cv::Mat& input) override;

    // 返回按当前倍率缩放后的可保存文档图像。
    cv::Mat getExtracted() override;

    // 返回最近一帧预处理边缘图。
    cv::Mat getDebugImage() const override;

    // 切换并返回 Debug 模式状态。
    bool toggleDebugMode() override;

    // 按增量调整导出倍率，结果限制在 0.5x 到 10.0x。
    float adjustOutputScale(float delta) override;

    // 查询当前导出倍率。
    float getOutputScale() const override;
};

#endif
