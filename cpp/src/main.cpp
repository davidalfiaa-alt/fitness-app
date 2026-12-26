// Real-time squat coach - 3-stage pipeline:
//
//   [capture thread] --frames(cap 1)--> [inference thread] --results(cap 2)--> [main: render]
//
// Queues drop the oldest item when full, so a slow stage never builds up latency.

#include <algorithm>
#include <array>
#include <atomic>
#include <cctype>
#include <chrono>
#include <iostream>
#include <optional>
#include <string>
#include <thread>
#include <utility>

#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/videoio.hpp>

#include "frame_queue.hpp"
#include "pose_estimator.hpp"
#include "squat_counter.hpp"

using Clock = std::chrono::steady_clock;

static double ms(Clock::duration d) { return std::chrono::duration<double, std::milli>(d).count(); }

struct Frame {
    cv::Mat img;
    Clock::time_point captured;
    uint64_t id;
};

struct Result {
    Frame frame;
    std::optional<Pose> pose;
    Feedback fb;
    float kneeAngle;
    double inferMs;
};

// clang-format off
static constexpr std::array<std::pair<int, int>, 12> kSkeleton{{
    {5, 6}, {5, 7}, {7, 9}, {6, 8}, {8, 10}, {5, 11},
    {6, 12}, {11, 12}, {11, 13}, {13, 15}, {12, 14}, {14, 16},
}};
// clang-format on

static void drawText(cv::Mat& img, const std::string& s, cv::Point p, double size, cv::Scalar color) {
    cv::putText(img, s, p, cv::FONT_HERSHEY_SIMPLEX, size, color, 2, cv::LINE_AA);
}

static void render(Result& r, double fps, std::size_t dropped) {
    cv::Mat& img = r.frame.img;
    if (r.pose) {
        const auto& k = r.pose->kps;
        for (auto [a, b] : kSkeleton)
            if (k[a].conf > 0.3f && k[b].conf > 0.3f) cv::line(img, k[a].pt, k[b].pt, {0, 255, 255}, 2, cv::LINE_AA);
        for (const auto& kp : k)
            if (kp.conf > 0.3f) cv::circle(img, kp.pt, 4, {0, 0, 255}, -1, cv::LINE_AA);
    }

    cv::rectangle(img, cv::Point(0, 0), cv::Point(img.cols, 90), cv::Scalar(0, 0, 0), -1);
    drawText(img, "Reps: " + std::to_string(r.fb.reps), {15, 40}, 1.2, {0, 255, 0});
    drawText(img, r.fb.repMsg, {15, 78}, 0.8, {255, 255, 255});
    if (r.kneeAngle > 0) drawText(img, "knee " + std::to_string(int(r.kneeAngle)), {260, 40}, 0.8, {255, 255, 255});

    const double latency = ms(Clock::now() - r.frame.captured);
    drawText(img, cv::format("%.0f FPS  infer %.0fms  e2e %.0fms  dropped %zu", fps, r.inferMs, latency, dropped),
             {img.cols - 560, 78}, 0.6, {200, 200, 200});
    if (!r.fb.live.empty()) drawText(img, r.fb.live, {img.cols / 2 - 100, img.rows - 30}, 1.2, {0, 0, 255});
}

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "usage: fitness_app <yolov8n-pose.onnx> [camera_index | video_path]\n";
        return 1;
    }
    const std::string src = argc > 2 ? argv[2] : "0";
    const bool isCamera = std::all_of(src.begin(), src.end(), [](unsigned char c) { return std::isdigit(c); });

    cv::VideoCapture cap = isCamera ? cv::VideoCapture(std::stoi(src)) : cv::VideoCapture(src);
    if (!cap.isOpened()) {
        std::cerr << "cannot open source: " << src << "\n";
        return 1;
    }
    // A video file reads as fast as the disk allows - pace it like a live camera.
    const double fileFps = isCamera ? 0.0 : cap.get(cv::CAP_PROP_FPS);

    PoseEstimator estimator(argv[1]);

    DropOldestQueue<Frame> frames(1);  // inference always sees the newest frame
    DropOldestQueue<Result> results(2);
    std::atomic<bool> running{true};

    // Thread 1: capture. Never waits for inference.
    std::jthread captureThread([&] {
        auto next = Clock::now();
        for (uint64_t id = 0; running; ++id) {
            Frame f;
            if (!cap.read(f.img)) break;
            f.captured = Clock::now();
            f.id = id;
            frames.push(std::move(f));
            if (fileFps > 0) {
                next += std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>(1.0 / fileFps));
                std::this_thread::sleep_until(next);
            }
        }
        frames.close();
    });

    // Thread 2: pose inference + exercise logic.
    std::jthread inferThread([&] {
        SquatCounter counter;
        Ema kneeF, leanF;
        while (auto f = frames.pop()) {
            const auto t0 = Clock::now();
            auto pose = estimator.detect(f->img);
            const double inferMs = ms(Clock::now() - t0);

            Feedback fb = counter.current();
            float knee = -1;
            if (pose) {
                const auto& k = pose->kps;
                // Use whichever side faces the camera.
                const bool left = k[LHip].conf + k[LKnee].conf >= k[RHip].conf + k[RKnee].conf;
                const auto& sh = k[left ? LShoulder : RShoulder];
                const auto& hip = k[left ? LHip : RHip];
                const auto& kn = k[left ? LKnee : RKnee];
                const auto& ank = k[left ? LAnkle : RAnkle];
                if (kn.conf > 0.5f && hip.conf > 0.5f && ank.conf > 0.5f) {
                    knee = kneeF(angleDeg(hip.pt, kn.pt, ank.pt));
                    fb = counter.update(knee, leanF(leanFromVertical(hip.pt, sh.pt)));
                }
            }
            results.push({std::move(*f), std::move(pose), std::move(fb), knee, inferMs});
        }
        results.close();
    });

    // Main thread: render. HighGUI must run on the main thread on some platforms.
    auto prev = Clock::now();
    double fps = 0;
    while (auto r = results.pop()) {
        const auto now = Clock::now();
        fps = 0.9 * fps + 0.1 * (1000.0 / std::max(ms(now - prev), 1.0));
        prev = now;

        render(*r, fps, frames.dropped());
        cv::imshow("Fitness App - Squat Coach (C++)", r->frame.img);
        if ((cv::waitKey(1) & 0xFF) == 'q') break;
    }

    // Shutdown: stop capture, unblock any waiting pop(); jthreads join on destruction.
    running = false;
    frames.close();
    results.close();
    return 0;
}
