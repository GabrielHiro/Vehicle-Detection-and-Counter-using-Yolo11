#pragma once

#include <opencv2/opencv.hpp>
#include <vector>

/**
 * @brief Kalman Filter implementation for object tracking
 * 
 * This class implements a constant velocity motion model using Kalman filtering
 * for tracking objects in 2D space with position and velocity states.
 */
class KalmanFilter {
public:
    /**
     * @brief Constructor
     * @param bbox Initial bounding box [x, y, width, height]
     */
    KalmanFilter(const cv::Rect& bbox);

    /**
     * @brief Destructor
     */
    ~KalmanFilter();

    /**
     * @brief Predict the next state
     * @return Predicted bounding box
     */
    cv::Rect predict();

    /**
     * @brief Update the filter with a new measurement
     * @param bbox Measured bounding box
     */
    void update(const cv::Rect& bbox);

    /**
     * @brief Get current state as bounding box
     * @return Current bounding box
     */
    cv::Rect getState() const;

    /**
     * @brief Get the number of consecutive frames without update
     * @return Number of frames since last update
     */
    int getTimeSinceUpdate() const;

    /**
     * @brief Get the number of times this filter has been updated
     * @return Hit count
     */
    int getHitCount() const;

    /**
     * @brief Increment time since update (called on predict without update)
     */
    void incrementTimeSinceUpdate();

private:
    cv::KalmanFilter kf_;
    cv::Mat state_;      // [x, y, s, r, dx, dy, ds] where s=area, r=aspect_ratio
    cv::Mat measurement_; // [x, y, s, r]
    
    int time_since_update_;
    int hit_count_;
    int hit_streak_;

    /**
     * @brief Convert bounding box to state vector
     * @param bbox Input bounding box
     * @return State vector [x, y, s, r] where s=area, r=aspect_ratio
     */
    cv::Mat bboxToState(const cv::Rect& bbox);

    /**
     * @brief Convert state vector back to bounding box
     * @param state State vector [x, y, s, r]
     * @return Bounding box
     */
    cv::Rect stateToBbox(const cv::Mat& state) const;
};