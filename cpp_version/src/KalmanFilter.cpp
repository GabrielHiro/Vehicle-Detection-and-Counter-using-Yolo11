#include "KalmanFilter.h"
#include <iostream>

KalmanFilter::KalmanFilter(const cv::Rect& bbox) 
    : time_since_update_(0)
    , hit_count_(0)
    , hit_streak_(0) {
    
    // Initialize Kalman filter with constant velocity model
    // State: [x, y, s, r, dx, dy, ds] where s=area, r=aspect_ratio
    kf_.init(7, 4, 0);
    
    // Transition matrix (constant velocity model)
    kf_.transitionMatrix = (cv::Mat_<float>(7, 7) <<
        1, 0, 0, 0, 1, 0, 0,
        0, 1, 0, 0, 0, 1, 0,
        0, 0, 1, 0, 0, 0, 1,
        0, 0, 0, 1, 0, 0, 0,
        0, 0, 0, 0, 1, 0, 0,
        0, 0, 0, 0, 0, 1, 0,
        0, 0, 0, 0, 0, 0, 1);
    
    // Measurement matrix
    kf_.measurementMatrix = (cv::Mat_<float>(4, 7) <<
        1, 0, 0, 0, 0, 0, 0,
        0, 1, 0, 0, 0, 0, 0,
        0, 0, 1, 0, 0, 0, 0,
        0, 0, 0, 1, 0, 0, 0);
    
    // Process noise covariance
    kf_.processNoiseCov = cv::Mat::eye(7, 7, CV_32F);
    kf_.processNoiseCov.at<float>(4, 4) *= 0.01;  // velocity x
    kf_.processNoiseCov.at<float>(5, 5) *= 0.01;  // velocity y
    kf_.processNoiseCov.at<float>(6, 6) *= 0.0001; // velocity s
    
    // Measurement noise covariance
    kf_.measurementNoiseCov = cv::Mat::eye(4, 4, CV_32F);
    kf_.measurementNoiseCov.at<float>(2, 2) *= 10;   // scale
    kf_.measurementNoiseCov.at<float>(3, 3) *= 10;   // ratio
    
    // Error covariance
    kf_.errorCovPost = cv::Mat::eye(7, 7, CV_32F);
    kf_.errorCovPost.at<float>(4, 4) *= 1000;  // velocity uncertainty
    kf_.errorCovPost.at<float>(5, 5) *= 1000;
    kf_.errorCovPost.at<float>(6, 6) *= 1000;
    
    // Initialize state with first measurement
    cv::Mat initial_state = bboxToState(bbox);
    kf_.statePre = cv::Mat::zeros(7, 1, CV_32F);
    kf_.statePost = cv::Mat::zeros(7, 1, CV_32F);
    
    initial_state.copyTo(kf_.statePost(cv::Rect(0, 0, 1, 4)));
    initial_state.copyTo(kf_.statePre(cv::Rect(0, 0, 1, 4)));
    
    measurement_ = cv::Mat::zeros(4, 1, CV_32F);
}

KalmanFilter::~KalmanFilter() {
}

cv::Rect KalmanFilter::predict() {
    kf_.predict();
    time_since_update_++;
    
    cv::Mat state = kf_.statePre(cv::Rect(0, 0, 1, 4));
    return stateToBbox(state);
}

void KalmanFilter::update(const cv::Rect& bbox) {
    time_since_update_ = 0;
    hit_count_++;
    hit_streak_++;
    
    cv::Mat measurement = bboxToState(bbox);
    measurement.copyTo(measurement_);
    
    kf_.correct(measurement_);
}

cv::Rect KalmanFilter::getState() const {
    cv::Mat state = kf_.statePost(cv::Rect(0, 0, 1, 4));
    return stateToBbox(state);
}

int KalmanFilter::getTimeSinceUpdate() const {
    return time_since_update_;
}

int KalmanFilter::getHitCount() const {
    return hit_count_;
}

void KalmanFilter::incrementTimeSinceUpdate() {
    time_since_update_++;
}

cv::Mat KalmanFilter::bboxToState(const cv::Rect& bbox) {
    cv::Mat state = cv::Mat::zeros(4, 1, CV_32F);
    
    // Convert [x, y, w, h] to [cx, cy, s, r]
    float cx = bbox.x + bbox.width / 2.0f;
    float cy = bbox.y + bbox.height / 2.0f;
    float s = bbox.width * bbox.height;  // area
    float r = static_cast<float>(bbox.width) / bbox.height;  // aspect ratio
    
    state.at<float>(0, 0) = cx;
    state.at<float>(1, 0) = cy;
    state.at<float>(2, 0) = s;
    state.at<float>(3, 0) = r;
    
    return state;
}

cv::Rect KalmanFilter::stateToBbox(const cv::Mat& state) const {
    float cx = state.at<float>(0, 0);
    float cy = state.at<float>(1, 0);
    float s = state.at<float>(2, 0);
    float r = state.at<float>(3, 0);
    
    // Ensure valid values
    if (s <= 0 || r <= 0) {
        return cv::Rect(0, 0, 1, 1);
    }
    
    float w = std::sqrt(s * r);
    float h = s / w;
    
    int x = static_cast<int>(cx - w / 2);
    int y = static_cast<int>(cy - h / 2);
    
    // Ensure positive dimensions
    int width = std::max(1, static_cast<int>(w));
    int height = std::max(1, static_cast<int>(h));
    
    return cv::Rect(x, y, width, height);
}