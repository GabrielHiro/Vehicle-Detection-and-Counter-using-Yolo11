#pragma once

#include "YOLODetector.h"
#include "SORTTracker.h"
#include "ROIManager.h"
#include "UIManager.h"
#include "ReportGenerator.h"
#include <opencv2/opencv.hpp>
#include <string>
#include <vector>
#include <map>
#include <set>

/**
 * @brief Main video processor class that orchestrates the entire pipeline
 * 
 * This class integrates all components: YOLO detection, SORT tracking,
 * ROI management, UI display, and report generation.
 */
class VideoProcessor {
public:
    /**
     * @brief Constructor
     * @param model_path Path to YOLO ONNX model
     * @param video_path Path to input video file
     * @param output_path Path for output video (optional)
     */
    VideoProcessor(const std::string& model_path,
                   const std::string& video_path,
                   const std::string& output_path = "");

    /**
     * @brief Destructor
     */
    ~VideoProcessor();

    /**
     * @brief Initialize all components
     * @return true if initialization successful, false otherwise
     */
    bool initialize();

    /**
     * @brief Run the complete processing pipeline
     * @return true if processing completed successfully, false otherwise
     */
    bool run();

    /**
     * @brief Set confidence threshold for detection
     * @param threshold Confidence threshold (0.0 - 1.0)
     */
    void setConfidenceThreshold(float threshold);

    /**
     * @brief Set NMS threshold for detection
     * @param threshold NMS threshold (0.0 - 1.0)
     */
    void setNMSThreshold(float threshold);

    /**
     * @brief Set target classes for vehicle detection
     * @param classes Vector of COCO class IDs to detect
     */
    void setTargetClasses(const std::vector<int>& classes);

    /**
     * @brief Set counting line position
     * @param y Y-coordinate of the counting line
     */
    void setCountingLine(int y);

    /**
     * @brief Enable/disable video output recording
     * @param enable true to enable output recording, false to disable
     */
    void setOutputEnabled(bool enable);

    /**
     * @brief Set video processing stride (skip frames)
     * @param stride Process every Nth frame (1 = process all frames)
     */
    void setVideoStride(int stride);

    /**
     * @brief Get current vehicle counts
     * @return Map of vehicle class names to counts
     */
    std::map<std::string, int> getVehicleCounts() const;

    /**
     * @brief Get total vehicle count
     * @return Total number of vehicles counted
     */
    int getTotalVehicleCount() const;

private:
    // Core components
    std::unique_ptr<YOLODetector> detector_;
    std::unique_ptr<SORTTracker> tracker_;
    std::unique_ptr<ROIManager> roi_manager_;
    std::unique_ptr<UIManager> ui_manager_;
    std::unique_ptr<ReportGenerator> report_generator_;

    // Configuration
    std::string model_path_;
    std::string video_path_;
    std::string output_path_;
    std::vector<int> target_classes_;
    int counting_line_y_;
    bool output_enabled_;
    int video_stride_;

    // Video I/O
    cv::VideoCapture cap_;
    cv::VideoWriter writer_;
    
    // Processing state
    std::map<std::string, int> vehicle_counts_;
    std::set<int> crossed_track_ids_;
    int frame_count_;
    int processed_frame_count_;
    double fps_;
    bool initialized_;

    // Class names (COCO dataset)
    std::vector<std::string> class_names_;

    /**
     * @brief Initialize class names for COCO dataset
     */
    void initializeClassNames();

    /**
     * @brief Process a single frame
     * @param frame Input frame
     * @param frame_number Current frame number
     * @return Processed frame with annotations
     */
    cv::Mat processFrame(const cv::Mat& frame, int frame_number);

    /**
     * @brief Draw detections and tracks on frame
     * @param frame Frame to draw on
     * @param tracks Active tracks from SORT tracker
     */
    void drawDetections(cv::Mat& frame, const std::vector<Track*>& tracks);

    /**
     * @brief Draw counting line on frame
     * @param frame Frame to draw on
     */
    void drawCountingLine(cv::Mat& frame);

    /**
     * @brief Update vehicle counts based on track positions
     * @param tracks Active tracks
     */
    void updateCounts(const std::vector<Track*>& tracks);

    /**
     * @brief Setup video writer for output
     * @param frame_size Size of output frames
     * @param fps Output video FPS
     * @return true if setup successful, false otherwise
     */
    bool setupVideoWriter(const cv::Size& frame_size, double fps);

    /**
     * @brief Calculate processing FPS
     * @param start_time Processing start time
     * @param frame_count Number of frames processed
     * @return Calculated FPS
     */
    double calculateFPS(std::chrono::steady_clock::time_point start_time, int frame_count);
};