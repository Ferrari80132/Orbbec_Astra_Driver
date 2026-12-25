// Point cloud demo: back-projects an Orbbec depth frame to XYZ (metres) and
// saves it as ASCII PLY and PCD. Colors are used when a color stream exists.
#include "OrbbecCamera.h"

#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

#include <cerrno>
#include <sys/stat.h>

// Output folder for saved clouds. CMake can override this with an absolute path.
#ifndef CLOUD_DIR
#define CLOUD_DIR "CloudPoint"
#endif

struct Point {
    float x, y, z;
    uint8_t r, g, b;
};

struct Options {
    std::string prefix;
    int frames = 1;
    bool headless = false;
    const char* uri = openni::ANY_DEVICE;
};

static std::string timestampPrefix() {
    char buf[64];
    std::time_t t = std::time(nullptr);
    std::strftime(buf, sizeof(buf), "cloud_%Y%m%d_%H%M%S", std::localtime(&t));
    return buf;
}

// Averages `frames` consecutive depth frames per pixel (zeros ignored).
// Also grabs one color frame when available. Returns false on timeout.
static bool captureDepth(OrbbecCamera& cam, int frames, cv::Mat& depth, cv::Mat& bgr) {
    cv::Mat first;
    cv::Mat sum, cnt;
    for (int i = 0; i < frames; ++i) {
        cv::Mat d;
        if (!cam.grabDepth(d)) return false;
        if (i == 0) {
            sum = cv::Mat::zeros(d.size(), CV_32FC1);
            cnt = cv::Mat::zeros(d.size(), CV_32FC1);
        }
        cv::Mat df, valid;
        d.convertTo(df, CV_32FC1);
        valid = d > 0;
        cv::add(sum, df, sum, valid);
        cv::add(cnt, 1.0, cnt, valid);
        if (i == 0) first = d;
    }
    if (frames == 1) {
        depth = first;
    } else {
        cv::Mat avg = cv::Mat::zeros(sum.size(), CV_32FC1);
        cv::divide(sum, cnt, avg, 1.0, CV_32FC1);
        avg.setTo(0, cnt == 0);
        avg.convertTo(depth, CV_16UC1);
    }
    if (cam.hasColor()) cam.grabColor(bgr, 200);
    return true;
}

static std::vector<Point> buildCloud(const OrbbecCamera& cam, const cv::Mat& depth,
                                     const cv::Mat& bgr, bool& usedColor) {
    cv::Mat color;
    usedColor = !bgr.empty();
    if (usedColor) {
        // Not depth-registered: colors are only approximately aligned.
        if (bgr.size() != depth.size()) cv::resize(bgr, color, depth.size());
        else color = bgr;
    }
    std::vector<Point> pts;
    pts.reserve(static_cast<size_t>(depth.rows) * depth.cols);
    for (int y = 0; y < depth.rows; ++y) {
        const uint16_t* row = depth.ptr<uint16_t>(y);
        for (int x = 0; x < depth.cols; ++x) {
            if (row[x] == 0) continue;  // invalid pixel
            float wx, wy, wz;
            if (openni::CoordinateConverter::convertDepthToWorld(
                    cam.depthStream(), x, y, row[x], &wx, &wy, &wz) != openni::STATUS_OK)
                continue;
            Point p{wx / 1000.f, wy / 1000.f, wz / 1000.f, 255, 255, 255};
            if (usedColor) {
                const cv::Vec3b& c = color.at<cv::Vec3b>(y, x);
                p.b = c[0]; p.g = c[1]; p.r = c[2];
            }
            pts.push_back(p);
        }
    }
    return pts;
}

static bool savePLY(const std::string& path, const std::vector<Point>& pts, bool color) {
    std::ofstream f(path);
    if (!f) return false;
    f << "ply\nformat ascii 1.0\nelement vertex " << pts.size() << "\n"
      << "property float x\nproperty float y\nproperty float z\n";
    if (color) f << "property uchar red\nproperty uchar green\nproperty uchar blue\n";
    f << "end_header\n" << std::fixed << std::setprecision(5);
    for (const auto& p : pts) {
        f << p.x << ' ' << p.y << ' ' << p.z;
        if (color) f << ' ' << int(p.r) << ' ' << int(p.g) << ' ' << int(p.b);
        f << '\n';
    }
    return bool(f);
}

static bool savePCD(const std::string& path, const std::vector<Point>& pts, bool color) {
    std::ofstream f(path);
    if (!f) return false;
    f << "# .PCD v0.7 - Point Cloud Data file format\nVERSION 0.7\n";
    if (color) f << "FIELDS x y z rgb\nSIZE 4 4 4 4\nTYPE F F F F\nCOUNT 1 1 1 1\n";
    else f << "FIELDS x y z\nSIZE 4 4 4\nTYPE F F F\nCOUNT 1 1 1\n";
    f << "WIDTH " << pts.size() << "\nHEIGHT 1\nVIEWPOINT 0 0 0 1 0 0 0\nPOINTS " << pts.size()
      << "\nDATA ascii\n" << std::fixed << std::setprecision(5);
    for (const auto& p : pts) {
        f << p.x << ' ' << p.y << ' ' << p.z;
        if (color) {
            uint32_t packed = (uint32_t(p.r) << 16) | (uint32_t(p.g) << 8) | p.b;
            float rgb;
            std::memcpy(&rgb, &packed, sizeof(rgb));
            f << ' ' << std::setprecision(9) << rgb << std::setprecision(5);
        }
        f << '\n';
    }
    return bool(f);
}

// Places a bare file prefix inside CLOUD_DIR (created if missing).
// A prefix that already contains '/' is used as given.
static bool resolvePrefix(const std::string& in, std::string& out) {
    if (in.find('/') != std::string::npos) { out = in; return true; }
    if (mkdir(CLOUD_DIR, 0755) != 0 && errno != EEXIST) {
        std::cerr << "Cannot create folder " << CLOUD_DIR << ": " << std::strerror(errno) << std::endl;
        return false;
    }
    out = std::string(CLOUD_DIR) + "/" + in;
    return true;
}

static bool saveCloud(const std::string& rawPrefix, const std::vector<Point>& pts, bool color) {
    if (pts.empty()) {
        std::cerr << "No valid points; nothing saved." << std::endl;
        return false;
    }
    std::string prefix;
    if (!resolvePrefix(rawPrefix, prefix)) return false;
    bool ok = savePLY(prefix + ".ply", pts, color) && savePCD(prefix + ".pcd", pts, color);
    if (ok) std::cout << "Saved " << pts.size() << " points to " << prefix << ".ply / .pcd" << std::endl;
    else std::cerr << "Failed to write " << prefix << ".ply/.pcd" << std::endl;
    return ok;
}

static void usage(const char* prog) {
    std::cout << "Usage: " << prog << " [-o prefix] [--frames N] [--headless] [--uri URI]\n"
              << "  -o        output path prefix (default cloud_<timestamp>; bare names go into the CloudPoint folder)\n"
              << "  --frames  average N depth frames to reduce noise (default 1)\n"
              << "  --headless  save one cloud without opening a window, then exit\n"
              << "Window mode: SPACE saves the current cloud, ESC/q quits.\n";
}

int main(int argc, char** argv) {
    Options opt;
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "-o" && i + 1 < argc) opt.prefix = argv[++i];
        else if (a == "--frames" && i + 1 < argc) opt.frames = std::max(1, std::atoi(argv[++i]));
        else if (a == "--headless") opt.headless = true;
        else if (a == "--uri" && i + 1 < argc) opt.uri = argv[++i];
        else { usage(argv[0]); return a == "-h" || a == "--help" ? 0 : 1; }
    }

    OrbbecCamera cam;
    if (!cam.open(opt.uri)) return 2;

    // Let exposure settle.
    cv::Mat tmp;
    for (int i = 0; i < 30; ++i) cam.grabDepth(tmp);

    if (opt.headless) {
        cv::Mat depth, bgr;
        if (!captureDepth(cam, opt.frames, depth, bgr)) {
            std::cerr << "Failed to capture depth frame." << std::endl;
            return 3;
        }
        bool color = false;
        auto pts = buildCloud(cam, depth, bgr, color);
        std::cout << "Center depth: " << depth.at<uint16_t>(depth.rows / 2, depth.cols / 2) << " mm" << std::endl;
        return saveCloud(opt.prefix.empty() ? timestampPrefix() : opt.prefix, pts, color) ? 0 : 4;
    }

    const char* kWin = "Point Cloud (SPACE=save, ESC/q=quit)";
    cv::namedWindow(kWin);
    while (true) {
        cv::Mat depth;
        if (!cam.grabDepth(depth)) continue;
        cv::Mat gray, vis;
        depth.convertTo(gray, CV_8U, 255.0 / 4000.0);
        cv::applyColorMap(gray, vis, cv::COLORMAP_JET);
        vis.setTo(cv::Scalar(0, 0, 0), depth == 0);
        cv::imshow(kWin, vis);
        int key = cv::waitKey(1) & 0xFF;
        if (key == 27 || key == 'q') break;
        if (key == ' ') {
            cv::Mat d, bgr;
            if (!captureDepth(cam, opt.frames, d, bgr)) {
                std::cerr << "Capture failed." << std::endl;
                continue;
            }
            bool color = false;
            auto pts = buildCloud(cam, d, bgr, color);
            saveCloud(opt.prefix.empty() ? timestampPrefix() : opt.prefix, pts, color);
        }
    }
    return 0;
}
