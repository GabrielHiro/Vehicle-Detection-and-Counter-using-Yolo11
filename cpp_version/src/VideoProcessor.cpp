#include "VideoProcessor.h"
#include <iostream>
#include <chrono>
#include <algorithm>

VideoProcessor::VideoProcessor(const std::string& model_path,
                              const std::string& video_path,
                              const std::string& output_path)
    : model_path_(model_path)
    , video_path_(video_path)
    , output_path_(output_path)
    , target_classes_({1, 2, 3, 5, 6, 7})  // Default COCO vehicle classes
    , counting_line_y_(430)
    , output_enabled_(!output_path.empty())
    , video_stride_(1)
    , frame_count_(0)
    , processed_frame_count_(0)
    , fps_(0.0)
    , initialized_(false) {
    
    initializeClassNames();
}

VideoProcessor::~VideoProcessor() {
}

bool VideoProcessor::initialize() {
    try {
        // Initialize YOLO detector
        detector_ = std::make_unique<YOLODetector>(model_path_, class_names_);
        if (!detector_->initialize()) {
            std::cerr << "Failed to initialize YOLO detector" << std::endl;
            return false;
        }
        
        // Initialize SORT tracker
        tracker_ = std::make_unique<SORTTracker>();
        
        // Initialize ROI manager
        roi_manager_ = std::make_unique<ROIManager>();
        
        // Initialize report generator
        report_generator_ = std::make_unique<ReportGenerator>();
        
        // Open video file
        cap_.open(video_path_);
        if (!cap_.isOpened()) {
            std::cerr << "Failed to open video file: " << video_path_ << std::endl;
            return false;
        }
        
        // Get video properties
        int video_width = static_cast<int>(cap_.get(cv::CAP_PROP_FRAME_WIDTH));
        int video_height = static_cast<int>(cap_.get(cv::CAP_PROP_FRAME_HEIGHT));
        fps_ = cap_.get(cv::CAP_PROP_FPS);
        frame_count_ = static_cast<int>(cap_.get(cv::CAP_PROP_FRAME_COUNT));
        
        if (fps_ <= 0) fps_ = 30.0;  // Default FPS
        
        // Initialize UI manager
        ui_manager_ = std::make_unique<UIManager>(1280, 720, video_width, video_height);
        if (!ui_manager_->initialize()) {
            std::cerr << "Failed to initialize UI manager" << std::endl;
            return false;
        }
        
        // Setup video writer if output is enabled
        if (output_enabled_) {
            if (!setupVideoWriter(cv::Size(video_width, video_height), fps_)) {
                std::cerr << "Warning: Failed to setup video writer" << std::endl;
                output_enabled_ = false;
            }
        }
        
        // Setup report generator
        double video_duration = frame_count_ / fps_;
        report_generator_->setVideoInfo(video_path_, video_duration, frame_count_, fps_);
        
        initialized_ = true;
        std::cout << "Video processor initialized successfully" << std::endl;
        std::cout << "Video: " << video_width << "x" << video_height << " @ " << fps_ << " FPS, " << frame_count_ << " frames" << std::endl;
        
        return true;
        
    } catch (const std::exception& e) {
        std::cerr << "Error during initialization: " << e.what() << std::endl;
        return false;
    }
}

bool VideoProcessor::run() {
    if (!initialized_) {
        std::cerr << "Video processor not initialized" << std::endl;
        return false;
    }
    
    std::cout << "Starting video processing..." << std::endl;
    
    // ROI selection
    cv::Mat first_frame;
    cap_ >> first_frame;
    if (first_frame.empty()) {
        std::cerr << "Failed to read first frame" << std::endl;
        return false;
    }
    
    cap_.set(cv::CAP_PROP_POS_FRAMES, 0);  // Reset to beginning
    
    std::cout << "Select Region of Interest (ROI)..." << std::endl;
    if (!roi_manager_->selectROI(first_frame)) {
        std::cout << "ROI selection cancelled, processing entire frame" << std::endl;
    }
    
    // Start timing
    report_generator_->startTiming();
    auto start_time = std::chrono::steady_clock::now();
    
    ui_manager_->setStatus("Processing...");
    
    bool paused = false;
    cv::Mat frame;
    
    while (cap_.read(frame)) {
        if (frame.empty()) break;
        
        frame_count_++;
        
        // Process frame based on stride
        if (frame_count_ % video_stride_ == 0) {
            cv::Mat processed_frame = processFrame(frame, frame_count_);
            processed_frame_count_++;
            
            // Calculate current FPS
            double current_fps = calculateFPS(start_time, processed_frame_count_);
            
            // Update UI
            ui_manager_->updateDisplay(processed_frame, vehicle_counts_, current_fps, frame_count_, getTotalVehicleCount());
            
            // Write output frame if enabled
            if (output_enabled_ && writer_.isOpened()) {
                writer_.write(processed_frame);
            }
        } else {
            // For skipped frames, just update UI with original frame
            ui_manager_->updateDisplay(frame, vehicle_counts_, 0.0, frame_count_, getTotalVehicleCount());
            
            if (output_enabled_ && writer_.isOpened()) {
                writer_.write(frame);
            }
        }
        
        // Handle user input
        int key = ui_manager_->show();
        
        if (key == 27) {  // ESC - quit
            std::cout << "Processing interrupted by user" << std::endl;
            break;
        } else if (key == 32) {  // SPACE - pause/resume
            paused = !paused;
            ui_manager_->setStatus(paused ? "Paused (Press SPACE to resume)" : "Processing...");
            
            while (paused) {
                key = ui_manager_->show();
                if (key == 32) {
                    paused = false;
                    ui_manager_->setStatus("Processing...");
                } else if (key == 27) {
                    paused = false;
                    goto exit_loop;
                }
                cv::waitKey(30);
            }
        }
        
        // Progress update
        if (frame_count_ % 100 == 0) {
            double progress = static_cast<double>(frame_count_) / cap_.get(cv::CAP_PROP_FRAME_COUNT) * 100.0;
            std::cout << "Progress: " << std::fixed << std::setprecision(1) << progress << "% (Frame " << frame_count_ << ")" << std::endl;
        }
    }
    
    exit_loop:
    
    // Stop timing and generate reports
    report_generator_->stopTiming();
    
    double final_fps = calculateFPS(start_time, processed_frame_count_);
    report_generator_->setProcessingStats(processed_frame_count_, final_fps);
    report_generator_->updateVehicleCounts(vehicle_counts_);
    
    ui_manager_->setStatus("Generating reports...");
    ui_manager_->show();
    
    // Generate reports
    report_generator_->generateTextReport();
    report_generator_->generateJSONReport();
    report_generator_->printSummary();
    
    // Cleanup
    cap_.release();
    if (writer_.isOpened()) {
        writer_.release();
    }
    
    ui_manager_->setStatus("Complete! Press any key to exit.");
    ui_manager_->show();
    cv::waitKey(0);
    
    std::cout << "Video processing completed successfully" << std::endl;
    return true;
}

void VideoProcessor::setConfidenceThreshold(float threshold) {
    if (detector_) {
        detector_->setConfidenceThreshold(threshold);
    }
}

void VideoProcessor::setNMSThreshold(float threshold) {
    if (detector_) {
        detector_->setNMSThreshold(threshold);
    }
}

void VideoProcessor::setTargetClasses(const std::vector<int>& classes) {
    target_classes_ = classes;
}

void VideoProcessor::setCountingLine(int y) {
    counting_line_y_ = y;
}

void VideoProcessor::setOutputEnabled(bool enable) {
    output_enabled_ = enable;
}

void VideoProcessor::setVideoStride(int stride) {
    video_stride_ = std::max(1, stride);
}

std::map<std::string, int> VideoProcessor::getVehicleCounts() const {
    return vehicle_counts_;
}

int VideoProcessor::getTotalVehicleCount() const {
    int total = 0;
    for (const auto& count : vehicle_counts_) {
        total += count.second;
    }
    return total;
}

void VideoProcessor::initializeClassNames() {
    // COCO dataset class names
    class_names_ = {
        "person", "bicycle", "car", "motorcycle", "airplane", "bus", "train", "truck",
        "boat", "traffic light", "fire hydrant", "stop sign", "parking meter", "bench",
        "bird", "cat", "dog", "horse", "sheep", "cow", "elephant", "bear", "zebra",
        "giraffe", "backpack", "umbrella", "handbag", "tie", "suitcase", "frisbee",
        "skis", "snowboard", "sports ball", "kite", "baseball bat", "baseball glove",
        "skateboard", "surfboard", "tennis racket", "bottle", "wine glass", "cup",
        "fork", "knife", "spoon", "bowl", "banana", "apple", "sandwich", "orange",
        "broccoli", "carrot", "hot dog", "pizza", "donut", "cake", "chair", "couch",
        "potted plant", "bed", "dining table", "toilet", "tv", "laptop", "mouse",
        "remote", "keyboard", "cell phone", "microwave", "oven", "toaster", "sink",
        "refrigerator", "book", "clock", "vase", "scissors", "teddy bear", "hair drier",
        "toothbrush"
    };
}

cv::Mat VideoProcessor::processFrame(const cv::Mat& frame, int /* frame_number */) {
    cv::Mat result = frame.clone();
    
    // Detect objects
    std::vector<Detection> detections = detector_->detect(frame, target_classes_);
    
    // Filter detections by ROI
    std::vector<Detection> filtered_detections;
    for (const auto& detection : detections) {
        if (roi_manager_->isBboxInROI(detection.bbox)) {
            filtered_detections.push_back(detection);
        }
    }
    
    // Update tracker
    std::vector<Track*> tracks = tracker_->update(filtered_detections);
    
    // Draw visualizations
    drawDetections(result, tracks);
    drawCountingLine(result);
    
    // Draw ROI
    roi_manager_->drawROI(result);
    
    // Update counts
    updateCounts(tracks);
    
    return result;
}

void VideoProcessor::drawDetections(cv::Mat& frame, const std::vector<Track*>& tracks) {
    for (const auto& track : tracks) {
        cv::Rect bbox = track->getState();
        
        // Draw bounding box
        cv::rectangle(frame, bbox, cv::Scalar(0, 255, 0), 2);
        
        // Draw center point
        cv::Point center(bbox.x + bbox.width / 2, bbox.y + bbox.height / 2);
        cv::circle(frame, center, 4, cv::Scalar(0, 0, 255), -1);
        
        // Draw label
        std::string label = "ID: " + std::to_string(track->id) + " " + track->class_name;
        cv::Size label_size = cv::getTextSize(label, cv::FONT_HERSHEY_SIMPLEX, 0.5, 1, nullptr);
        
        cv::rectangle(frame, 
                     cv::Point(bbox.x, bbox.y - label_size.height - 5),
                     cv::Point(bbox.x + label_size.width, bbox.y),
                     cv::Scalar(0, 255, 0), -1);
        
        cv::putText(frame, label, cv::Point(bbox.x, bbox.y - 5),
                   cv::FONT_HERSHEY_SIMPLEX, 0.5, cv::Scalar(0, 0, 0), 1);
    }
}

void VideoProcessor::drawCountingLine(cv::Mat& frame) {
    cv::line(frame, cv::Point(0, counting_line_y_), cv::Point(frame.cols, counting_line_y_),
            cv::Scalar(0, 0, 255), 3);
    
    cv::putText(frame, "Counting Line", cv::Point(10, counting_line_y_ - 10),
               cv::FONT_HERSHEY_SIMPLEX, 0.7, cv::Scalar(255, 255, 255), 2);
}

void VideoProcessor::updateCounts(const std::vector<Track*>& tracks) {
    for (const auto& track : tracks) {
        cv::Rect bbox = track->getState();
        cv::Point center(bbox.x + bbox.width / 2, bbox.y + bbox.height / 2);
        
        // Check if track crossed the counting line
        if (center.y > counting_line_y_ && crossed_track_ids_.find(track->id) == crossed_track_ids_.end()) {
            crossed_track_ids_.insert(track->id);
            vehicle_counts_[track->class_name]++;
            
            std::cout << "Vehicle crossed: " << track->class_name << " (ID: " << track->id << ")" << std::endl;
        }
    }
}

bool VideoProcessor::setupVideoWriter(const cv::Size& frame_size, double fps) {
    if (output_path_.empty()) {
        return false;
    }
    
    int fourcc = cv::VideoWriter::fourcc('m', 'p', '4', 'v');
    writer_.open(output_path_, fourcc, fps, frame_size);
    
    if (!writer_.isOpened()) {
        std::cerr << "Failed to open video writer: " << output_path_ << std::endl;
        return false;
    }
    
    std::cout << "Video output will be saved to: " << output_path_ << std::endl;
    return true;
}

double VideoProcessor::calculateFPS(std::chrono::steady_clock::time_point start_time, int frame_count) {
    auto now = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(now - start_time);
    double elapsed_seconds = duration.count() / 1000.0;
    
    if (elapsed_seconds > 0) {
        return frame_count / elapsed_seconds;
    }
    return 0.0;
}