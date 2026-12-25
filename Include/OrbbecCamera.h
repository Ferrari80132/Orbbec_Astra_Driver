#pragma once
#include <OpenNI.h>
#include <opencv2/core.hpp>

// Thin wrapper around the OpenNI2 C++ API for Orbbec depth cameras.
class OrbbecCamera {
public:
    OrbbecCamera() = default;
    ~OrbbecCamera() { close(); }
    OrbbecCamera(const OrbbecCamera&) = delete;
    OrbbecCamera& operator=(const OrbbecCamera&) = delete;

    // Opens the device and starts the depth stream (VGA, 30 fps, 1 mm units).
    // Tries a color stream too; falls back to depth only.
    bool open(const char* uri = openni::ANY_DEVICE);
    void close();

    bool isOpen() const { return opened_; }
    bool hasColor() const { return hasColor_; }
    // Depth stream, needed for openni::CoordinateConverter.
    const openni::VideoStream& depthStream() const { return depth_; }

    // depth16: CV_16UC1 in millimetres.
    bool grabDepth(cv::Mat& depth16, int timeoutMs = 2000);
    // bgr: CV_8UC3. Returns false if no color stream or no frame ready.
    bool grabColor(cv::Mat& bgr, int timeoutMs = 0);

private:
    openni::Device dev_;
    openni::VideoStream depth_, color_;
    bool inited_ = false, opened_ = false, hasColor_ = false;
    bool depthStarted_ = false, colorStarted_ = false;
};
