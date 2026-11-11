#include "pose_estimator.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

#include <opencv2/dnn.hpp>
#include <opencv2/imgproc.hpp>

PoseEstimator::PoseEstimator(const std::filesystem::path& modelPath, int inputSize, int threads)
    : env_(ORT_LOGGING_LEVEL_WARNING, "fitness_app"), size_(inputSize) {
    Ort::SessionOptions opts;
    opts.SetIntraOpNumThreads(threads);
    opts.SetGraphOptimizationLevel(GraphOptimizationLevel::ORT_ENABLE_ALL);
    // path::c_str() is wchar_t* on Windows and char* on Linux, matching ORTCHAR_T on each.
    session_ = Ort::Session(env_, modelPath.c_str(), opts);

    Ort::AllocatorWithDefaultOptions alloc;
    inName_ = session_.GetInputNameAllocated(0, alloc).get();
    outName_ = session_.GetOutputNameAllocated(0, alloc).get();
}

std::optional<Pose> PoseEstimator::detect(const cv::Mat& bgr, float minScore) {
    // 1. Letterbox: resize keeping aspect ratio, pad to size_ x size_ with gray.
    const float scale = std::min(float(size_) / bgr.cols, float(size_) / bgr.rows);
    const int nw = int(std::round(bgr.cols * scale));
    const int nh = int(std::round(bgr.rows * scale));
    const int padX = (size_ - nw) / 2;
    const int padY = (size_ - nh) / 2;

    cv::Mat resized;
    cv::Mat boxed(size_, size_, CV_8UC3, cv::Scalar(114, 114, 114));
    cv::resize(bgr, resized, {nw, nh});
    resized.copyTo(boxed(cv::Rect(padX, padY, nw, nh)));

    // 2. HWC BGR uint8 -> NCHW RGB float in [0,1].
    // TODO(perf): blobFromImage allocates every frame - write into a preallocated buffer instead.
    cv::Mat blob = cv::dnn::blobFromImage(boxed, 1.0 / 255.0, {}, {}, /*swapRB=*/true);

    const std::array<int64_t, 4> shape{1, 3, size_, size_};
    auto mem = Ort::MemoryInfo::CreateCpu(OrtArenaAllocator, OrtMemTypeDefault);
    Ort::Value input = Ort::Value::CreateTensor<float>(mem, blob.ptr<float>(), blob.total(),
                                                       shape.data(), shape.size());

    const char* inNames[] = {inName_.c_str()};
    const char* outNames[] = {outName_.c_str()};
    auto outputs = session_.Run(Ort::RunOptions{nullptr}, inNames, &input, 1, outNames, 1);

    // 3. Decode output [1, 56, N]. Each of the N columns is one candidate:
    //    rows 0-3 = cx,cy,w,h   row 4 = score   rows 5.. = 17 x (x, y, conf)
    const float* data = outputs[0].GetTensorData<float>();
    const auto oshape = outputs[0].GetTensorTypeAndShapeInfo().GetShape();
    if (oshape.size() != 3 || oshape[1] != 5 + 17 * 3)
        throw std::runtime_error("unexpected model output shape - is this a YOLOv8-pose export?");
    const int64_t n = oshape[2];
    auto at = [&](int64_t row, int64_t i) { return data[row * n + i]; };

    int64_t best = -1;
    float bestScore = minScore;
    for (int64_t i = 0; i < n; ++i) {
        if (at(4, i) > bestScore) {
            bestScore = at(4, i);
            best = i;
        }
    }
    if (best < 0) return std::nullopt;

    // Undo the letterbox to get back to original image coordinates.
    auto unmap = [&](float x, float y) { return cv::Point2f((x - padX) / scale, (y - padY) / scale); };

    Pose p;
    p.score = bestScore;
    const cv::Point2f c = unmap(at(0, best), at(1, best));
    const float w = at(2, best) / scale;
    const float h = at(3, best) / scale;
    p.box = {c.x - w / 2, c.y - h / 2, w, h};
    for (int k = 0; k < 17; ++k)
        p.kps[k] = {unmap(at(5 + 3 * k, best), at(6 + 3 * k, best)), at(7 + 3 * k, best)};
    return p;
}
