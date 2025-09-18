#pragma once

#include <opencv2/opencv.hpp>
#include <opencv2/dnn.hpp>
#include <vector>
#include <string>

/**
 * @brief Structure to represent a detection result
 */
struct Detection {
    cv::Rect bbox;
    float confidence;
    int class_id;
    std::string class_name;
};

/**
 * @brief YOLO object detector using OpenCV DNN module
 * 
 * This class handles loading YOLO models (ONNX format) and performing
 * object detection on input frames with high performance.
 */
class YOLODetector {
public:
    /**
     * @brief Constructor
     * @param model_path Path to the ONNX model file
     * @param class_names Vector of class names corresponding to model outputs
     * @param input_size Input image size for the model (default: 640x640)
     * @param conf_threshold Confidence threshold for detections (default: 0.35)
     * @param nms_threshold NMS threshold for suppression (default: 0.5)
     */
    YOLODetector(const std::string& model_path, 
                 const std::vector<std::string>& class_names,
                 int input_size = 640,
                 float conf_threshold = 0.35f,
                 float nms_threshold = 0.5f);

    /**
     * @brief Destructor
     */
    ~YOLODetector();

    /**
     * @brief Initialize the detector
     * @return true if initialization successful, false otherwise
     */
    bool initialize();

    /**
     * @brief Detect objects in an input frame
     * @param frame Input image frame
     * @param target_classes Vector of class IDs to filter (empty = all classes)
     * @return Vector of detections
     */
    std::vector<Detection> detect(const cv::Mat& frame, 
                                  const std::vector<int>& target_classes = {});

    /**
     * @brief Set confidence threshold
     * @param threshold New confidence threshold
     */
    void setConfidenceThreshold(float threshold);

    /**
     * @brief Set NMS threshold
     * @param threshold New NMS threshold
     */
    void setNMSThreshold(float threshold);

    /**
     * @brief Check if detector is initialized
     * @return true if initialized, false otherwise
     */
    bool isInitialized() const;

private:
    std::string model_path_;
    std::vector<std::string> class_names_;
    int input_size_;
    float conf_threshold_;
    float nms_threshold_;
    bool initialized_;

    cv::dnn::Net net_;
    std::vector<std::string> output_names_;

    /**
     * @brief Preprocess input frame for YOLO inference
     * @param frame Input frame
     * @return Preprocessed blob
     */
    cv::Mat preprocess(const cv::Mat& frame);

    /**
     * @brief Postprocess YOLO output to extract detections
     * @param outputs Network outputs
     * @param frame_size Original frame size
     * @param target_classes Classes to filter
     * @return Vector of detections
     */
    std::vector<Detection> postprocess(const std::vector<cv::Mat>& outputs,
                                       const cv::Size& frame_size,
                                       const std::vector<int>& target_classes);
};