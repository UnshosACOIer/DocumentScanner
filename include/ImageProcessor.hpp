#ifndef IMAGEPROCESSOR_HPP
#define IMAGEPROCESSOR_HPP

#include <opencv2/opencv.hpp>

/**
 * 图像处理器的抽象接口。
 *
 * 主循环和命令处理器只依赖这个接口，不需要了解具体的文档检测算法。
 * 这样可以在未来替换处理器实现，而不必改动 UI 或按键分派逻辑。
 */
class ImageProcessor {
public:
    // 允许通过基类引用或指针安全销毁派生类对象。
    virtual ~ImageProcessor() {}
    
    /**
     * 处理一帧摄像头图像并返回实时预览帧。
     * 返回图像可以包含识别框等提示信息；输入为空时由实现自行处理。
     */
    virtual cv::Mat process(const cv::Mat& input) = 0;
    
    /**
     * 获取最近一次可保存的文档图像。
     * 返回值已经完成透视校正、裁切和导出倍率缩放；尚未锁定文档时为空。
     */
    virtual cv::Mat getExtracted() = 0;

    // 返回最近一帧预处理后的边缘图，供 Debug 窗口显示。
    virtual cv::Mat getDebugImage() const = 0;

    // 切换预处理 Debug 模式，并返回切换后的状态。
    virtual bool toggleDebugMode() = 0;

    // 调整保存图像的导出倍率，并返回限制到合法范围后的倍率。
    virtual float adjustOutputScale(float delta) = 0;

    // 查询当前保存图像倍率，不改变处理器状态。
    virtual float getOutputScale() const = 0;
};

#endif
