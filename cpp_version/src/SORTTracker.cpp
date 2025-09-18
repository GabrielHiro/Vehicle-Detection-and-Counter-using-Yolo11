#include "SORTTracker.h"
#include <algorithm>
#include <iostream>

// Track implementation
Track::Track(int track_id, const cv::Rect& bbox, int cls_id, const std::string& cls_name)
    : id(track_id)
    , kf(std::make_unique<KalmanFilter>(bbox))
    , time_since_update(0)
    , hit_streak(1)
    , class_id(cls_id)
    , class_name(cls_name)
    , is_confirmed(false) {
}

cv::Rect Track::predict() {
    cv::Rect prediction = kf->predict();
    time_since_update = kf->getTimeSinceUpdate();
    return prediction;
}

void Track::update(const Detection& detection) {
    kf->update(detection.bbox);
    time_since_update = 0;
    hit_streak++;
    class_id = detection.class_id;
    class_name = detection.class_name;
    
    // Confirm track after sufficient hits
    if (hit_streak >= 3) {
        is_confirmed = true;
    }
}

cv::Rect Track::getState() const {
    return kf->getState();
}

bool Track::isActive() const {
    return time_since_update < 30;  // Active if updated within last 30 frames
}

// SORTTracker implementation
SORTTracker::SORTTracker(int max_age, int min_hits, double iou_threshold)
    : next_id_(1)
    , max_age_(max_age)
    , min_hits_(min_hits)
    , iou_threshold_(iou_threshold) {
}

SORTTracker::~SORTTracker() {
}

std::vector<Track*> SORTTracker::update(const std::vector<Detection>& detections) {
    // Predict new locations of existing tracks
    std::vector<cv::Rect> predictions;
    for (auto& track : tracks_) {
        predictions.push_back(track->predict());
    }
    
    // Associate detections to tracks
    std::vector<std::pair<int, int>> matched_indices;
    std::vector<int> unmatched_detections;
    std::vector<int> unmatched_tracks;
    
    associateDetectionsToTracks(detections, predictions, 
                               matched_indices, unmatched_detections, unmatched_tracks);
    
    // Update matched tracks
    for (const auto& match : matched_indices) {
        int det_idx = match.first;
        int trk_idx = match.second;
        tracks_[trk_idx]->update(detections[det_idx]);
    }
    
    // Create new tracks for unmatched detections
    createNewTracks(detections, unmatched_detections);
    
    // Remove old tracks
    removeOldTracks();
    
    // Return active and confirmed tracks
    std::vector<Track*> active_tracks;
    for (auto& track : tracks_) {
        if (track->is_confirmed && track->isActive()) {
            active_tracks.push_back(track.get());
        }
    }
    
    return active_tracks;
}

std::vector<Track*> SORTTracker::getActiveTracks() {
    std::vector<Track*> active_tracks;
    for (auto& track : tracks_) {
        if (track->is_confirmed && track->isActive()) {
            active_tracks.push_back(track.get());
        }
    }
    return active_tracks;
}

int SORTTracker::getTotalTrackCount() const {
    return next_id_ - 1;
}

void SORTTracker::reset() {
    tracks_.clear();
    next_id_ = 1;
}

double SORTTracker::calculateIoU(const cv::Rect& bbox1, const cv::Rect& bbox2) {
    cv::Rect intersection = bbox1 & bbox2;
    if (intersection.area() == 0) {
        return 0.0;
    }
    
    double intersection_area = intersection.area();
    double union_area = bbox1.area() + bbox2.area() - intersection_area;
    
    return intersection_area / union_area;
}

void SORTTracker::associateDetectionsToTracks(const std::vector<Detection>& detections,
                                              const std::vector<cv::Rect>& predictions,
                                              std::vector<std::pair<int, int>>& matched_indices,
                                              std::vector<int>& unmatched_detections,
                                              std::vector<int>& unmatched_tracks) {
    matched_indices.clear();
    unmatched_detections.clear();
    unmatched_tracks.clear();
    
    if (detections.empty() || predictions.empty()) {
        // No associations possible
        for (int i = 0; i < static_cast<int>(detections.size()); ++i) {
            unmatched_detections.push_back(i);
        }
        for (int i = 0; i < static_cast<int>(predictions.size()); ++i) {
            unmatched_tracks.push_back(i);
        }
        return;
    }
    
    // Build cost matrix (1 - IoU) for Hungarian algorithm
    int n_det = detections.size();
    int n_trk = predictions.size();
    
    std::vector<std::vector<double>> cost_matrix(n_det, std::vector<double>(n_trk));
    
    for (int i = 0; i < n_det; ++i) {
        for (int j = 0; j < n_trk; ++j) {
            double iou = calculateIoU(detections[i].bbox, predictions[j]);
            cost_matrix[i][j] = 1.0 - iou;  // Cost = 1 - IoU
        }
    }
    
    // Solve assignment problem
    std::vector<int> assignments;
    HungarianAlgorithm::solve(cost_matrix, assignments);
    
    // Process assignments
    std::vector<bool> det_matched(n_det, false);
    std::vector<bool> trk_matched(n_trk, false);
    
    for (int i = 0; i < n_det; ++i) {
        int j = assignments[i];
        if (j >= 0 && j < n_trk) {
            double iou = 1.0 - cost_matrix[i][j];
            if (iou >= iou_threshold_) {
                matched_indices.push_back({i, j});
                det_matched[i] = true;
                trk_matched[j] = true;
            }
        }
    }
    
    // Collect unmatched detections and tracks
    for (int i = 0; i < n_det; ++i) {
        if (!det_matched[i]) {
            unmatched_detections.push_back(i);
        }
    }
    
    for (int j = 0; j < n_trk; ++j) {
        if (!trk_matched[j]) {
            unmatched_tracks.push_back(j);
        }
    }
}

void SORTTracker::createNewTracks(const std::vector<Detection>& detections,
                                 const std::vector<int>& unmatched_detections) {
    for (int det_idx : unmatched_detections) {
        const Detection& detection = detections[det_idx];
        
        auto new_track = std::make_unique<Track>(next_id_++, detection.bbox, 
                                               detection.class_id, detection.class_name);
        tracks_.push_back(std::move(new_track));
    }
}

void SORTTracker::removeOldTracks() {
    tracks_.erase(
        std::remove_if(tracks_.begin(), tracks_.end(),
                      [this](const std::unique_ptr<Track>& track) {
                          return track->time_since_update > max_age_;
                      }),
        tracks_.end()
    );
}