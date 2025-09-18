#include "VideoProcessor.h"
#include <iostream>
#include <string>

void printUsage(const char* program_name) {
    std::cout << "Usage: " << program_name << " [OPTIONS]" << std::endl;
    std::cout << std::endl;
    std::cout << "Vehicle Detection and Counter - C++ Version" << std::endl;
    std::cout << "High-performance vehicle detection and counting using YOLO and SORT tracking" << std::endl;
    std::cout << std::endl;
    std::cout << "Options:" << std::endl;
    std::cout << "  -m, --model PATH        Path to YOLO ONNX model file (required)" << std::endl;
    std::cout << "  -i, --input PATH        Path to input video file (required)" << std::endl;
    std::cout << "  -o, --output PATH       Path to output video file (optional)" << std::endl;
    std::cout << "  -c, --conf FLOAT        Confidence threshold (default: 0.35)" << std::endl;
    std::cout << "  -n, --nms FLOAT         NMS threshold (default: 0.5)" << std::endl;
    std::cout << "  -l, --line INT          Counting line Y position (default: 430)" << std::endl;
    std::cout << "  -s, --stride INT        Video processing stride (default: 1)" << std::endl;
    std::cout << "  --classes INT[,INT...]  Target class IDs (default: 1,2,3,5,6,7)" << std::endl;
    std::cout << "  -h, --help              Show this help message" << std::endl;
    std::cout << std::endl;
    std::cout << "Examples:" << std::endl;
    std::cout << "  " << program_name << " -m yolo11n.onnx -i video.mp4" << std::endl;
    std::cout << "  " << program_name << " -m model.onnx -i input.mp4 -o output.mp4 -c 0.4" << std::endl;
    std::cout << "  " << program_name << " -m model.onnx -i video.mp4 --classes 1,2,3 -s 2" << std::endl;
    std::cout << std::endl;
    std::cout << "Note: You need to export your YOLO model to ONNX format first." << std::endl;
    std::cout << "Example: yolo export model=yolo11n.pt format=onnx" << std::endl;
}

std::vector<int> parseClasses(const std::string& classes_str) {
    std::vector<int> classes;
    std::stringstream ss(classes_str);
    std::string item;
    
    while (std::getline(ss, item, ',')) {
        try {
            int class_id = std::stoi(item);
            classes.push_back(class_id);
        } catch (const std::exception& e) {
            std::cerr << "Warning: Invalid class ID '" << item << "'" << std::endl;
        }
    }
    
    return classes;
}

int main(int argc, char* argv[]) {
    std::cout << "Vehicle Detection and Counter - C++ Version" << std::endl;
    std::cout << "==========================================" << std::endl;
    
    // Default parameters
    std::string model_path;
    std::string input_path;
    std::string output_path;
    float conf_threshold = 0.35f;
    float nms_threshold = 0.5f;
    int counting_line = 430;
    int video_stride = 1;
    std::vector<int> target_classes = {1, 2, 3, 5, 6, 7};  // Default vehicle classes
    
    // Parse command line arguments
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        
        if (arg == "-h" || arg == "--help") {
            printUsage(argv[0]);
            return 0;
        } else if (arg == "-m" || arg == "--model") {
            if (i + 1 < argc) {
                model_path = argv[++i];
            } else {
                std::cerr << "Error: " << arg << " requires a value" << std::endl;
                return 1;
            }
        } else if (arg == "-i" || arg == "--input") {
            if (i + 1 < argc) {
                input_path = argv[++i];
            } else {
                std::cerr << "Error: " << arg << " requires a value" << std::endl;
                return 1;
            }
        } else if (arg == "-o" || arg == "--output") {
            if (i + 1 < argc) {
                output_path = argv[++i];
            } else {
                std::cerr << "Error: " << arg << " requires a value" << std::endl;
                return 1;
            }
        } else if (arg == "-c" || arg == "--conf") {
            if (i + 1 < argc) {
                try {
                    conf_threshold = std::stof(argv[++i]);
                } catch (const std::exception& e) {
                    std::cerr << "Error: Invalid confidence threshold" << std::endl;
                    return 1;
                }
            } else {
                std::cerr << "Error: " << arg << " requires a value" << std::endl;
                return 1;
            }
        } else if (arg == "-n" || arg == "--nms") {
            if (i + 1 < argc) {
                try {
                    nms_threshold = std::stof(argv[++i]);
                } catch (const std::exception& e) {
                    std::cerr << "Error: Invalid NMS threshold" << std::endl;
                    return 1;
                }
            } else {
                std::cerr << "Error: " << arg << " requires a value" << std::endl;
                return 1;
            }
        } else if (arg == "-l" || arg == "--line") {
            if (i + 1 < argc) {
                try {
                    counting_line = std::stoi(argv[++i]);
                } catch (const std::exception& e) {
                    std::cerr << "Error: Invalid counting line position" << std::endl;
                    return 1;
                }
            } else {
                std::cerr << "Error: " << arg << " requires a value" << std::endl;
                return 1;
            }
        } else if (arg == "-s" || arg == "--stride") {
            if (i + 1 < argc) {
                try {
                    video_stride = std::stoi(argv[++i]);
                } catch (const std::exception& e) {
                    std::cerr << "Error: Invalid video stride" << std::endl;
                    return 1;
                }
            } else {
                std::cerr << "Error: " << arg << " requires a value" << std::endl;
                return 1;
            }
        } else if (arg == "--classes") {
            if (i + 1 < argc) {
                target_classes = parseClasses(argv[++i]);
                if (target_classes.empty()) {
                    std::cerr << "Error: No valid class IDs provided" << std::endl;
                    return 1;
                }
            } else {
                std::cerr << "Error: " << arg << " requires a value" << std::endl;
                return 1;
            }
        } else {
            std::cerr << "Error: Unknown argument '" << arg << "'" << std::endl;
            printUsage(argv[0]);
            return 1;
        }
    }
    
    // Check required arguments
    if (model_path.empty()) {
        std::cerr << "Error: Model path is required (-m/--model)" << std::endl;
        printUsage(argv[0]);
        return 1;
    }
    
    if (input_path.empty()) {
        std::cerr << "Error: Input video path is required (-i/--input)" << std::endl;
        printUsage(argv[0]);
        return 1;
    }
    
    // Print configuration
    std::cout << std::endl;
    std::cout << "Configuration:" << std::endl;
    std::cout << "  Model: " << model_path << std::endl;
    std::cout << "  Input: " << input_path << std::endl;
    if (!output_path.empty()) {
        std::cout << "  Output: " << output_path << std::endl;
    }
    std::cout << "  Confidence threshold: " << conf_threshold << std::endl;
    std::cout << "  NMS threshold: " << nms_threshold << std::endl;
    std::cout << "  Counting line Y: " << counting_line << std::endl;
    std::cout << "  Video stride: " << video_stride << std::endl;
    std::cout << "  Target classes: ";
    for (size_t i = 0; i < target_classes.size(); ++i) {
        if (i > 0) std::cout << ",";
        std::cout << target_classes[i];
    }
    std::cout << std::endl << std::endl;
    
    try {
        // Initialize video processor
        VideoProcessor processor(model_path, input_path, output_path);
        
        // Configure parameters
        processor.setConfidenceThreshold(conf_threshold);
        processor.setNMSThreshold(nms_threshold);
        processor.setTargetClasses(target_classes);
        processor.setCountingLine(counting_line);
        processor.setVideoStride(video_stride);
        processor.setOutputEnabled(!output_path.empty());
        
        // Initialize and run
        if (!processor.initialize()) {
            std::cerr << "Failed to initialize video processor" << std::endl;
            return 1;
        }
        
        if (!processor.run()) {
            std::cerr << "Video processing failed" << std::endl;
            return 1;
        }
        
        std::cout << "Processing completed successfully!" << std::endl;
        return 0;
        
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
}