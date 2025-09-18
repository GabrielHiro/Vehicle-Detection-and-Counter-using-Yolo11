#pragma once

#include "YOLODetector.h"
#include "KalmanFilter.h"
#include "HungarianAlgorithm.h"
#include <opencv2/opencv.hpp>
#include <vector>
#include <memory>

/**
 * @brief Structure representing a tracked object
 */
struct Track {
    int id;                              // Unique track ID
    std::unique_ptr<KalmanFilter> kf;    // Kalman filter for this track
    int time_since_update;               // Frames since last update
    int hit_streak;                      // Consecutive successful updates
    int class_id;                        // Object class ID
    std::string class_name;              // Object class name
    bool is_confirmed;                   // Whether track is confirmed
    
    Track(int track_id, const cv::Rect& bbox, int cls_id, const std::string& cls_name);
    
    cv::Rect predict();
    void update(const Detection& detection);
    cv::Rect getState() const;
    bool isActive() const;
};

/**
 * @brief SORT (Simple Online and Realtime Tracking) implementation
 * 
 * This class implements the SORT tracking algorithm which combines Kalman filtering
 * with Hungarian algorithm for data association to track multiple objects.
 */
class SORTTracker {
public:
    /**
     * @brief Constructor
     * @param max_age Maximum number of frames to keep a track without updates
     * @param min_hits Minimum number of hits before a track is confirmed
     * @param iou_threshold IoU threshold for data association
     */
    SORTTracker(int max_age = 30, int min_hits = 3, double iou_threshold = 0.3);

    /**
     * @brief Destructor
     */
    ~SORTTracker();

    /**
     * @brief Update tracker with new detections
     * @param detections Vector of new detections
     * @return Vector of active tracks with their current positions
     */
    std::vector<Track*> update(const std::vector<Detection>& detections);

    /**
     * @brief Get all active tracks
     * @return Vector of pointers to active tracks
     */
    std::vector<Track*> getActiveTracks();

    /**
     * @brief Get total number of tracks created
     * @return Total track count
     */
    int getTotalTrackCount() const;

    /**
     * @brief Reset tracker (clear all tracks)
     */
    void reset();

private:
    std::vector<std::unique_ptr<Track>> tracks_;
    int next_id_;
    int max_age_;
    int min_hits_;
    double iou_threshold_;

    /**
     * @brief Calculate IoU (Intersection over Union) between two bounding boxes
     * @param bbox1 First bounding box
     * @param bbox2 Second bounding box
     * @return IoU value between 0 and 1
     */
    double calculateIoU(const cv::Rect& bbox1, const cv::Rect& bbox2);

    /**
     * @brief Associate detections to tracks using Hungarian algorithm
     * @param detections Vector of detections
     * @param tracks Vector of track predictions
     * @param matched_indices Output matched pairs (detection_idx, track_idx)
     * @param unmatched_detections Output unmatched detection indices
     * @param unmatched_tracks Output unmatched track indices
     */
    void associateDetectionsToTracks(const std::vector<Detection>& detections,
                                     const std::vector<cv::Rect>& predictions,
                                     std::vector<std::pair<int, int>>& matched_indices,
                                     std::vector<int>& unmatched_detections,
                                     std::vector<int>& unmatched_tracks);

    /**
     * @brief Create new tracks for unmatched detections
     * @param detections Vector of all detections
     * @param unmatched_detections Indices of unmatched detections
     */
    void createNewTracks(const std::vector<Detection>& detections,
                         const std::vector<int>& unmatched_detections);

    /**
     * @brief Remove old and inactive tracks
     */
    void removeOldTracks();
};