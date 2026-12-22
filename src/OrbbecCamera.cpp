#include "OrbbecCamera.h"
#include <opencv2/imgproc.hpp>
#include <iostream>

using namespace openni;

bool OrbbecCamera::open(const char* uri) {
    if (opened_) return true;
    Status rc = OpenNI::initialize();
    if (rc != STATUS_OK) {
        std::cerr << "OpenNI initialize failed: " << OpenNI::getExtendedError() << std::endl;
        return false;
    }
    inited_ = true;

    rc = dev_.open(uri);
    if (rc != STATUS_OK) {
        std::cerr << "Device open failed: " << OpenNI::getExtendedError() << std::endl;
        close();
        return false;
    }

    rc = depth_.create(dev_, SENSOR_DEPTH);
    if (rc != STATUS_OK) {
        std::cerr << "Depth stream create failed: " << OpenNI::getExtendedError() << std::endl;
        close();
        return false;
    }
    VideoMode mode = depth_.getVideoMode();
    mode.setResolution(640, 480);
    mode.setFps(30);
    mode.setPixelFormat(PIXEL_FORMAT_DEPTH_1_MM);
    if (depth_.setVideoMode(mode) != STATUS_OK)
        std::cerr << "Warning: could not set depth mode: " << OpenNI::getExtendedError() << std::endl;
    if (depth_.start() != STATUS_OK) {
        std::cerr << "Depth stream start failed: " << OpenNI::getExtendedError() << std::endl;
        close();
        return false;
    }
    depthStarted_ = true;

    if (dev_.hasSensor(SENSOR_COLOR) && color_.create(dev_, SENSOR_COLOR) == STATUS_OK) {
        if (color_.start() == STATUS_OK) {
            colorStarted_ = true;
            hasColor_ = true;
        } else {
            color_.destroy();
        }
    }
    if (!hasColor_)
        std::cerr << "No OpenNI color stream; using depth only." << std::endl;

    opened_ = true;
    return true;
}

void OrbbecCamera::close() {
    if (colorStarted_) { color_.stop(); colorStarted_ = false; }
    if (hasColor_) { color_.destroy(); hasColor_ = false; }
    if (depthStarted_) { depth_.stop(); depthStarted_ = false; }
    if (depth_.isValid()) depth_.destroy();
    if (dev_.isValid()) dev_.close();
    if (inited_) { OpenNI::shutdown(); inited_ = false; }
    opened_ = false;
}

bool OrbbecCamera::grabDepth(cv::Mat& depth16, int timeoutMs) {
    if (!opened_) return false;
    VideoStream* streams[] = {&depth_};
    int ready = -1;
    if (OpenNI::waitForAnyStream(streams, 1, &ready, timeoutMs) != STATUS_OK) return false;
    VideoFrameRef frame;
    if (depth_.readFrame(&frame) != STATUS_OK || !frame.isValid()) return false;
    cv::Mat view(frame.getHeight(), frame.getWidth(), CV_16UC1,
                 const_cast<void*>(frame.getData()), frame.getStrideInBytes());
    view.copyTo(depth16);
    return true;
}

bool OrbbecCamera::grabColor(cv::Mat& bgr, int timeoutMs) {
    if (!opened_ || !hasColor_) return false;
    VideoStream* streams[] = {&color_};
    int ready = -1;
    if (OpenNI::waitForAnyStream(streams, 1, &ready, timeoutMs) != STATUS_OK) return false;
    VideoFrameRef frame;
    if (color_.readFrame(&frame) != STATUS_OK || !frame.isValid()) return false;
    if (frame.getVideoMode().getPixelFormat() != PIXEL_FORMAT_RGB888) return false;
    cv::Mat view(frame.getHeight(), frame.getWidth(), CV_8UC3,
                 const_cast<void*>(frame.getData()), frame.getStrideInBytes());
    cv::cvtColor(view, bgr, cv::COLOR_RGB2BGR);
    return true;
}
