#include "OrbbecCamera.h"
#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>

static const int kMaxRange = 4000;  // mm mapped to full colormap range
static const int kBarW = 80;
static cv::Point g_mouse(-1, -1);

static void onMouse(int event, int x, int y, int, void*) {
    if (event == cv::EVENT_MOUSEMOVE) g_mouse = cv::Point(x, y);
}

static void text(cv::Mat& img, const std::string& s, cv::Point p, double scale = 0.5,
                 cv::Scalar color = cv::Scalar(255, 255, 255)) {
    cv::putText(img, s, p, cv::FONT_HERSHEY_SIMPLEX, scale, cv::Scalar(0, 0, 0), 3, cv::LINE_AA);
    cv::putText(img, s, p, cv::FONT_HERSHEY_SIMPLEX, scale, color, 1, cv::LINE_AA);
}

static cv::Mat makeColorBar(int h) {
    cv::Mat grad(h, 1, CV_8UC1);
    for (int y = 0; y < h; ++y) grad.at<uchar>(y, 0) = (uchar)(255 - 255 * y / (h - 1));
    cv::Mat col, bar;
    cv::applyColorMap(grad, col, cv::COLORMAP_JET);
    cv::resize(col, bar, cv::Size(kBarW, h), 0, 0, cv::INTER_NEAREST);
    for (int mm = 0; mm <= kMaxRange; mm += 1000) {
        int y = h - 1 - mm * (h - 1) / kMaxRange;
        y = std::min(std::max(y, 12), h - 4);
        char buf[16];
        std::snprintf(buf, sizeof buf, "%.0fm", mm / 1000.0);
        text(bar, buf, cv::Point(4, y), 0.45);
    }
    return bar;
}

int main(int argc, char** argv) {
    bool headless = false;
    const char* uri = openni::ANY_DEVICE;
    for (int i = 1; i < argc; ++i) {
        if (!std::strcmp(argv[i], "--headless")) headless = true;
        else uri = argv[i];
    }
    if (!std::getenv("DISPLAY") && !std::getenv("WAYLAND_DISPLAY")) headless = true;

    OrbbecCamera cam;
    if (!cam.open(uri)) return 1;

    if (!headless) {
        cv::namedWindow("Raw", cv::WINDOW_AUTOSIZE);
        cv::namedWindow("Heatmap", cv::WINDOW_AUTOSIZE);
        cv::setMouseCallback("Heatmap", onMouse);
    }

    cv::Mat depth, color, raw, heat, d8;
    cv::Mat bar;
    auto t0 = std::chrono::steady_clock::now();
    int frames = 0;
    double fps = 0;

    while (true) {
        if (!cam.grabDepth(depth)) {
            std::cerr << "No depth frame (timeout)" << std::endl;
            break;
        }
        bool haveColor = cam.hasColor() && cam.grabColor(color);

        cv::Mat valid = depth > 0;
        double mn = 0, mx = 0;
        cv::Scalar mean(0);
        if (cv::countNonZero(valid) > 0) {
            cv::minMaxLoc(depth, &mn, &mx, nullptr, nullptr, valid);
            mean = cv::mean(depth, valid);
        }
        int cx = depth.cols / 2, cy = depth.rows / 2;
        int centerMm = depth.at<ushort>(cy, cx);

        if (++frames == 15) {
            auto t1 = std::chrono::steady_clock::now();
            fps = frames / std::chrono::duration<double>(t1 - t0).count();
            t0 = t1;
            frames = 0;
            if (headless)
                std::printf("%dx%d fps=%.1f center=%dmm min=%.0f max=%.0f mean=%.0f\n",
                            depth.cols, depth.rows, fps, centerMm, mn, mx, mean[0]);
        }
        if (headless) {
            static int n = 0;
            if (++n > 90) break;
            continue;
        }

        // Raw image: color if available, otherwise normalised grayscale depth
        if (haveColor) {
            raw = color.clone();
        } else {
            depth.convertTo(d8, CV_8U, 255.0 / kMaxRange);
            cv::cvtColor(d8, raw, cv::COLOR_GRAY2BGR);
        }
        char buf[96];
        std::snprintf(buf, sizeof buf, "FPS: %.1f", fps);
        text(raw, buf, cv::Point(10, 20), 0.6, cv::Scalar(0, 255, 0));

        // Heatmap
        depth.convertTo(d8, CV_8U, 255.0 / kMaxRange);
        cv::applyColorMap(d8, heat, cv::COLORMAP_JET);
        heat.setTo(cv::Scalar(0, 0, 0), ~valid);

        cv::drawMarker(heat, cv::Point(cx, cy), cv::Scalar(255, 255, 255), cv::MARKER_CROSS, 20, 1);
        if (centerMm > 0) std::snprintf(buf, sizeof buf, "Center: %.3f m", centerMm / 1000.0);
        else std::snprintf(buf, sizeof buf, "Center: invalid");
        text(heat, buf, cv::Point(cx + 12, cy - 8));

        std::snprintf(buf, sizeof buf, "Min %.2f  Max %.2f  Avg %.2f m", mn / 1000.0, mx / 1000.0,
                      mean[0] / 1000.0);
        text(heat, buf, cv::Point(10, 20), 0.5, cv::Scalar(0, 255, 255));

        if (g_mouse.x >= 0 && g_mouse.x < depth.cols && g_mouse.y >= 0 && g_mouse.y < depth.rows) {
            int d = depth.at<ushort>(g_mouse.y, g_mouse.x);
            if (d > 0) std::snprintf(buf, sizeof buf, "(%d,%d) %.3f m", g_mouse.x, g_mouse.y, d / 1000.0);
            else std::snprintf(buf, sizeof buf, "(%d,%d) invalid", g_mouse.x, g_mouse.y);
            cv::circle(heat, g_mouse, 3, cv::Scalar(255, 255, 255), 1, cv::LINE_AA);
            text(heat, buf, cv::Point(10, heat.rows - 10), 0.6, cv::Scalar(255, 255, 255));
        }

        if (bar.empty() || bar.rows != heat.rows) bar = makeColorBar(heat.rows);
        cv::Mat canvas;
        cv::hconcat(heat, bar, canvas);

        cv::imshow("Raw", raw);
        cv::imshow("Heatmap", canvas);
        int key = cv::waitKey(1);
        if (key == 27 || key == 'q') break;
    }
    return 0;
}
