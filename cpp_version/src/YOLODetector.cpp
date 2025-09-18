#include "YOLODetector.h"
#include <iostream>
#include <fstream>
#include <algorithm>

YOLODetector::YOLODetector(const std::string& model_path, 
                           const std::vector<std::string>& class_names,
                           int input_size,
                           float conf_threshold,
                           float nms_threshold)
    : model_path_(model_path)
    , class_names_(class_names)
    , input_size_(input_size)
    , conf_threshold_(conf_threshold)
    , nms_threshold_(nms_threshold)
    , initialized_(false) {
}

YOLODetector::~YOLODetector() {
}

bool YOLODetector::initialize() {
    try {
        // Check if model file exists
        std::ifstream model_file(model_path_);
        if (!model_file.good()) {
            std::cerr << "Error: Model file not found: " << model_path_ << std::endl;
            return false;
        }

        std::cout << "Loading ONNX model: " << model_path_ << std::endl;
        
        // Load the ONNX model with error handling for OpenCV 4.2.0
        try {
            net_ = cv::dnn::readNetFromONNX(model_path_);
        } catch (const cv::Exception& e) {
            std::cerr << "OpenCV DNN error loading model: " << e.what() << std::endl;
            std::cerr << "This may be due to ONNX version compatibility issues." << std::endl;
            std::cerr << "Try regenerating the model with: python convert_to_onnx.py" << std::endl;
            return false;
        }
        
        if (net_.empty()) {
            std::cerr << "Error: Failed to load ONNX model from " << model_path_ << std::endl;
            std::cerr << "The model file may be corrupted or incompatible with OpenCV " << CV_VERSION << std::endl;
            return false;
        }

        std::cout << "Model loaded successfully" << std::endl;

        // Set backend and target with fallback for older OpenCV versions
        try {
            if (cv::cuda::getCudaEnabledDeviceCount() > 0) {
                std::cout << "Attempting to use CUDA backend..." << std::endl;
                net_.setPreferableBackend(cv::dnn::DNN_BACKEND_CUDA);
                net_.setPreferableTarget(cv::dnn::DNN_TARGET_CUDA);
                std::cout << "CUDA backend set successfully" << std::endl;
            } else {
                std::cout << "Using CPU backend for inference" << std::endl;
                net_.setPreferableBackend(cv::dnn::DNN_BACKEND_OPENCV);
                net_.setPreferableTarget(cv::dnn::DNN_TARGET_CPU);
            }
        } catch (const cv::Exception& e) {
            std::cout << "Backend selection failed, falling back to CPU: " << e.what() << std::endl;
            net_.setPreferableBackend(cv::dnn::DNN_BACKEND_OPENCV);
            net_.setPreferableTarget(cv::dnn::DNN_TARGET_CPU);
        }

        // Get output layer names with error handling
        try {
            output_names_ = net_.getUnconnectedOutLayersNames();
            std::cout << "Found " << output_names_.size() << " output layers" << std::endl;
        } catch (const cv::Exception& e) {
            std::cerr << "Error getting output layer names: " << e.what() << std::endl;
            return false;
        }
        
        initialized_ = true;
        std::cout << "YOLO detector initialized successfully" << std::endl;
        return true;
        
    } catch (const cv::Exception& e) {
        std::cerr << "OpenCV error during YOLO initialization: " << e.what() << std::endl;
        return false;
    } catch (const std::exception& e) {
        std::cerr << "Error during YOLO initialization: " << e.what() << std::endl;
        return false;
    }
}

std::vector<Detection> YOLODetector::detect(const cv::Mat& frame, 
                                           const std::vector<int>& target_classes) {
    std::vector<Detection> detections;
    
    if (!initialized_ || frame.empty()) {
        return detections;
    }

    try {
        // Preprocess the frame
        cv::Mat blob = preprocess(frame);
        
        // Set input to the network
        net_.setInput(blob);
        
        // Run forward pass
        std::vector<cv::Mat> outputs;
        net_.forward(outputs, output_names_);
        
        // Postprocess outputs
        detections = postprocess(outputs, frame.size(), target_classes);
        
    } catch (const cv::Exception& e) {
        std::cerr << "OpenCV error during detection: " << e.what() << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "Error during detection: " << e.what() << std::endl;
    }
    
    return detections;
}

void YOLODetector::setConfidenceThreshold(float threshold) {
    conf_threshold_ = std::max(0.0f, std::min(1.0f, threshold));
}

void YOLODetector::setNMSThreshold(float threshold) {
    nms_threshold_ = std::max(0.0f, std::min(1.0f, threshold));
}

bool YOLODetector::isInitialized() const {
    return initialized_;
}

cv::Mat YOLODetector::preprocess(const cv::Mat& frame) {
    cv::Mat blob;
    
    // Convert BGR to RGB and normalize to [0,1]
    cv::dnn::blobFromImage(frame, blob, 1.0/255.0, 
                          cv::Size(input_size_, input_size_), 
                          cv::Scalar(0, 0, 0), true, false, CV_32F);
    
    return blob;
}

std::vector<Detection> YOLODetector::postprocess(const std::vector<cv::Mat>& outputs,
                                                const cv::Size& frame_size,
                                                const std::vector<int>& target_classes) {
    std::vector<Detection> detections;
    
    if (outputs.empty()) {
        return detections;
    }

    // Extract information from the outputs
    std::vector<cv::Rect> boxes;
    std::vector<float> confidences;
    std::vector<int> class_ids;
    
    float x_scale = static_cast<float>(frame_size.width) / input_size_;
    float y_scale = static_cast<float>(frame_size.height) / input_size_;

    // Parse YOLO output (assuming YOLOv8/v11 format)
    const cv::Mat& output = outputs[0];
    
    // Output shape: [1, num_classes + 4, num_detections]
    int num_classes = output.size[1] - 4;
    int num_detections = output.size[2];
    
    for (int i = 0; i < num_detections; ++i) {
        // Extract box coordinates (center_x, center_y, width, height)
        float cx = output.at<float>(0, 0, i) * x_scale;
        float cy = output.at<float>(0, 1, i) * y_scale;
        float w = output.at<float>(0, 2, i) * x_scale;
        float h = output.at<float>(0, 3, i) * y_scale;
        
        // Find class with maximum confidence
        float max_confidence = 0.0f;
        int max_class_id = -1;
        
        for (int c = 0; c < num_classes; ++c) {
            float confidence = output.at<float>(0, 4 + c, i);
            if (confidence > max_confidence) {
                max_confidence = confidence;
                max_class_id = c;
            }
        }
        
        // Filter by confidence threshold
        if (max_confidence < conf_threshold_) {
            continue;
        }
        
        // Filter by target classes if specified
        if (!target_classes.empty()) {
            bool is_target_class = std::find(target_classes.begin(), 
                                            target_classes.end(), 
                                            max_class_id) != target_classes.end();
            if (!is_target_class) {
                continue;
            }
        }
        
        // Convert to top-left coordinates
        int x = static_cast<int>(cx - w / 2);
        int y = static_cast<int>(cy - h / 2);
        
        // Ensure coordinates are within frame bounds
        x = std::max(0, std::min(x, frame_size.width - 1));
        y = std::max(0, std::min(y, frame_size.height - 1));
        w = std::min(w, static_cast<float>(frame_size.width - x));
        h = std::min(h, static_cast<float>(frame_size.height - y));
        
        boxes.push_back(cv::Rect(x, y, static_cast<int>(w), static_cast<int>(h)));
        confidences.push_back(max_confidence);
        class_ids.push_back(max_class_id);
    }
    
    // Apply Non-Maximum Suppression
    std::vector<int> indices;
    cv::dnn::NMSBoxes(boxes, confidences, conf_threshold_, nms_threshold_, indices);
    
    // Create final detections
    for (int idx : indices) {
        Detection detection;
        detection.bbox = boxes[idx];
        detection.confidence = confidences[idx];
        detection.class_id = class_ids[idx];
        
        if (class_ids[idx] >= 0 && class_ids[idx] < static_cast<int>(class_names_.size())) {
            detection.class_name = class_names_[class_ids[idx]];
        } else {
            detection.class_name = "unknown";
        }
        
        detections.push_back(detection);
    }
    
    return detections;
}