#include "UIManager.h"
#include <iostream>
#include <sstream>
#include <iomanip>

UIManager::UIManager(int window_width, int window_height, 
                     int video_width, int video_height)
    : window_width_(window_width)
    , window_height_(window_height)
    , video_width_(video_width)
    , video_height_(video_height)
    , panel_width_(static_cast<int>(window_width * 0.3))
    , window_title_("Vehicle Detection & Counter - C++ Version")
    , status_message_("Initializing...")
    , initialized_(false) {
    
    // Calculate video display dimensions (70% of window width)
    video_display_width_ = window_width - panel_width_;
    
    // Maintain aspect ratio
    double aspect_ratio = static_cast<double>(video_width) / video_height;
    video_display_height_ = static_cast<int>(video_display_width_ / aspect_ratio);
    
    // Ensure video doesn't exceed window height
    if (video_display_height_ > window_height_) {
        video_display_height_ = window_height_;
        video_display_width_ = static_cast<int>(video_display_height_ * aspect_ratio);
    }
    
    // Calculate areas
    video_area_ = cv::Rect(0, (window_height_ - video_display_height_) / 2, 
                          video_display_width_, video_display_height_);
    panel_area_ = cv::Rect(video_display_width_, 0, panel_width_, window_height_);
}

UIManager::~UIManager() {
}

bool UIManager::initialize() {
    try {
        // Create main canvas
        canvas_ = cv::Mat::zeros(window_height_, window_width_, CV_8UC3);
        
        // Set initial background colors
        // Video area - black
        canvas_(video_area_) = cv::Scalar(0, 0, 0);
        
        // Panel area - dark gray
        canvas_(panel_area_) = cv::Scalar(45, 45, 45);
        
        initialized_ = true;
        return true;
        
    } catch (const std::exception& e) {
        std::cerr << "Error initializing UI: " << e.what() << std::endl;
        return false;
    }
}

void UIManager::updateDisplay(const cv::Mat& video_frame,
                             const std::map<std::string, int>& vehicle_counts,
                             double fps,
                             int frame_number,
                             int total_vehicles) {
    if (!initialized_) {
        return;
    }
    
    // Clear canvas
    canvas_ = cv::Scalar(45, 45, 45);
    
    // Resize and place video frame
    if (!video_frame.empty()) {
        cv::Mat resized_frame;
        cv::resize(video_frame, resized_frame, 
                  cv::Size(video_display_width_, video_display_height_));
        
        resized_frame.copyTo(canvas_(video_area_));
    }
    
    // Draw information panel
    drawInfoPanel(vehicle_counts, fps, frame_number, total_vehicles);
    
    // Draw separator line
    cv::line(canvas_, 
            cv::Point(video_display_width_, 0), 
            cv::Point(video_display_width_, window_height_),
            cv::Scalar(100, 100, 100), 2);
}

int UIManager::show() {
    if (!initialized_) {
        return -1;
    }
    
    cv::imshow(window_title_, canvas_);
    return cv::waitKey(1) & 0xFF;
}

void UIManager::setTitle(const std::string& title) {
    window_title_ = title;
}

cv::Rect UIManager::getVideoArea() const {
    return video_area_;
}

void UIManager::addInfoMessage(const std::string& message) {
    info_messages_.push_back(message);
    
    // Limit to last 5 messages
    if (info_messages_.size() > 5) {
        info_messages_.erase(info_messages_.begin());
    }
}

void UIManager::clearInfoMessages() {
    info_messages_.clear();
}

void UIManager::setStatus(const std::string& status) {
    status_message_ = status;
}

void UIManager::drawInfoPanel(const std::map<std::string, int>& vehicle_counts,
                             double fps,
                             int frame_number,
                             int total_vehicles) {
    cv::Mat panel = canvas_(panel_area_);
    
    int y_offset = 30;
    int x_margin = 15;
    const cv::Scalar text_color(255, 255, 255);
    const cv::Scalar accent_color(0, 255, 0);
    const cv::Scalar header_color(100, 255, 255);
    
    // Header
    drawHeader();
    y_offset = 80;
    
    // Status
    cv::putText(panel, "Status: " + status_message_,
               cv::Point(x_margin, y_offset),
               cv::FONT_HERSHEY_SIMPLEX, 0.6, accent_color, 1);
    y_offset += 40;
    
    // Performance metrics
    cv::putText(panel, "Performance",
               cv::Point(x_margin, y_offset),
               cv::FONT_HERSHEY_SIMPLEX, 0.7, header_color, 2);
    y_offset += 25;
    
    std::stringstream ss;
    ss << "FPS: " << std::fixed << std::setprecision(1) << fps;
    cv::putText(panel, ss.str(),
               cv::Point(x_margin + 10, y_offset),
               cv::FONT_HERSHEY_SIMPLEX, 0.5, text_color, 1);
    y_offset += 20;
    
    ss.str("");
    ss << "Frame: " << frame_number;
    cv::putText(panel, ss.str(),
               cv::Point(x_margin + 10, y_offset),
               cv::FONT_HERSHEY_SIMPLEX, 0.5, text_color, 1);
    y_offset += 35;
    
    // Vehicle counts
    cv::putText(panel, "Vehicle Count",
               cv::Point(x_margin, y_offset),
               cv::FONT_HERSHEY_SIMPLEX, 0.7, header_color, 2);
    y_offset += 25;
    
    ss.str("");
    ss << "Total: " << total_vehicles;
    cv::putText(panel, ss.str(),
               cv::Point(x_margin + 10, y_offset),
               cv::FONT_HERSHEY_SIMPLEX, 0.6, accent_color, 2);
    y_offset += 30;
    
    // Individual class counts
    for (const auto& count : vehicle_counts) {
        if (count.second > 0) {
            ss.str("");
            ss << count.first << ": " << count.second;
            cv::putText(panel, ss.str(),
                       cv::Point(x_margin + 10, y_offset),
                       cv::FONT_HERSHEY_SIMPLEX, 0.5, text_color, 1);
            y_offset += 22;
        }
    }
    
    y_offset += 20;
    
    // Custom messages
    if (!info_messages_.empty()) {
        cv::putText(panel, "Messages",
                   cv::Point(x_margin, y_offset),
                   cv::FONT_HERSHEY_SIMPLEX, 0.7, header_color, 2);
        y_offset += 25;
        
        for (const auto& msg : info_messages_) {
            y_offset = drawWrappedText(panel, msg, 
                                     cv::Point(x_margin + 10, y_offset),
                                     cv::FONT_HERSHEY_SIMPLEX, 0.4, 
                                     text_color, 1);
            y_offset += 15;
        }
    }
    
    // Controls (at bottom)
    int bottom_y = panel_area_.height - 60;
    cv::putText(panel, "Controls",
               cv::Point(x_margin, bottom_y),
               cv::FONT_HERSHEY_SIMPLEX, 0.6, header_color, 2);
    bottom_y += 20;
    
    cv::putText(panel, "ESC: Quit",
               cv::Point(x_margin + 10, bottom_y),
               cv::FONT_HERSHEY_SIMPLEX, 0.4, text_color, 1);
    bottom_y += 15;
    
    cv::putText(panel, "SPACE: Pause",
               cv::Point(x_margin + 10, bottom_y),
               cv::FONT_HERSHEY_SIMPLEX, 0.4, text_color, 1);
}

void UIManager::drawHeader() {
    cv::Mat panel = canvas_(panel_area_);
    
    // Title
    cv::putText(panel, "Vehicle Detection",
               cv::Point(15, 25),
               cv::FONT_HERSHEY_SIMPLEX, 0.6, cv::Scalar(100, 255, 255), 2);
    
    cv::putText(panel, "& Counter",
               cv::Point(15, 45),
               cv::FONT_HERSHEY_SIMPLEX, 0.6, cv::Scalar(100, 255, 255), 2);
    
    cv::putText(panel, "C++ Edition",
               cv::Point(15, 65),
               cv::FONT_HERSHEY_SIMPLEX, 0.4, cv::Scalar(200, 200, 200), 1);
    
    // Separator line
    cv::line(panel, cv::Point(10, 75), cv::Point(panel_width_ - 10, 75),
            cv::Scalar(100, 100, 100), 1);
}

void UIManager::drawStatus() {
    // Implementation for additional status display if needed
}

double UIManager::calculateFontScale(const std::string& text, int max_width, 
                                    int font_face, double base_scale) {
    cv::Size text_size = cv::getTextSize(text, font_face, base_scale, 1, nullptr);
    
    if (text_size.width <= max_width) {
        return base_scale;
    }
    
    return base_scale * static_cast<double>(max_width) / text_size.width;
}

int UIManager::drawWrappedText(cv::Mat& image, const std::string& text, 
                              cv::Point position, int font_face, double font_scale,
                              const cv::Scalar& color, int thickness) {
    // Simple word wrapping implementation
    std::stringstream ss(text);
    std::string word;
    std::string line;
    int line_height = 15;
    int y = position.y;
    int max_width = panel_width_ - 30;
    
    while (ss >> word) {
        std::string test_line = line.empty() ? word : line + " " + word;
        cv::Size text_size = cv::getTextSize(test_line, font_face, font_scale, thickness, nullptr);
        
        if (text_size.width > max_width && !line.empty()) {
            // Draw current line
            cv::putText(image, line, cv::Point(position.x, y),
                       font_face, font_scale, color, thickness);
            y += line_height;
            line = word;
        } else {
            line = test_line;
        }
    }
    
    // Draw remaining text
    if (!line.empty()) {
        cv::putText(image, line, cv::Point(position.x, y),
                   font_face, font_scale, color, thickness);
        y += line_height;
    }
    
    return y;
}