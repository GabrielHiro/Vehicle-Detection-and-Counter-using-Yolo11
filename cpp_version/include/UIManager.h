#pragma once

#include <opencv2/opencv.hpp>
#include <string>
#include <map>

/**
 * @brief User Interface Manager for enhanced display layout
 * 
 * This class manages the enhanced UI with split layout:
 * - Main video display (70% of screen)
 * - Information panel (30% of screen) with statistics and controls
 */
class UIManager {
public:
    /**
     * @brief Constructor
     * @param window_width Total window width
     * @param window_height Total window height
     * @param video_width Original video width
     * @param video_height Original video height
     */
    UIManager(int window_width = 1280, int window_height = 720, 
              int video_width = 640, int video_height = 480);

    /**
     * @brief Destructor
     */
    ~UIManager();

    /**
     * @brief Initialize the UI layout
     * @return true if initialization successful, false otherwise
     */
    bool initialize();

    /**
     * @brief Update the display with new frame and statistics
     * @param video_frame Input video frame
     * @param vehicle_counts Map of vehicle class names to counts
     * @param fps Current processing FPS
     * @param frame_number Current frame number
     * @param total_vehicles Total vehicles counted
     */
    void updateDisplay(const cv::Mat& video_frame,
                      const std::map<std::string, int>& vehicle_counts,
                      double fps,
                      int frame_number,
                      int total_vehicles);

    /**
     * @brief Show the complete UI
     * @return Key pressed by user (or -1 if no key)
     */
    int show();

    /**
     * @brief Set window title
     * @param title New window title
     */
    void setTitle(const std::string& title);

    /**
     * @brief Get video display area rectangle (for ROI overlay)
     * @return Rectangle representing video area in the full window
     */
    cv::Rect getVideoArea() const;

    /**
     * @brief Add custom message to information panel
     * @param message Message to display
     */
    void addInfoMessage(const std::string& message);

    /**
     * @brief Clear custom messages
     */
    void clearInfoMessages();

    /**
     * @brief Set processing status
     * @param status Status message (e.g., "Processing...", "Paused", "Complete")
     */
    void setStatus(const std::string& status);

private:
    int window_width_, window_height_;
    int video_width_, video_height_;
    int video_display_width_, video_display_height_;
    int panel_width_;
    
    cv::Mat canvas_;
    cv::Rect video_area_;
    cv::Rect panel_area_;
    
    std::string window_title_;
    std::string status_message_;
    std::vector<std::string> info_messages_;
    
    bool initialized_;

    /**
     * @brief Draw the information panel
     * @param vehicle_counts Vehicle count statistics
     * @param fps Current FPS
     * @param frame_number Current frame number
     * @param total_vehicles Total vehicles counted
     */
    void drawInfoPanel(const std::map<std::string, int>& vehicle_counts,
                      double fps,
                      int frame_number,
                      int total_vehicles);

    /**
     * @brief Draw project title and logo area
     */
    void drawHeader();

    /**
     * @brief Draw status information
     */
    void drawStatus();

    /**
     * @brief Calculate font scale based on text size requirements
     * @param text Text to measure
     * @param max_width Maximum width available
     * @param font_face OpenCV font face
     * @param base_scale Base font scale
     * @return Calculated font scale
     */
    double calculateFontScale(const std::string& text, int max_width, 
                             int font_face, double base_scale);

    /**
     * @brief Draw text with automatic line wrapping
     * @param image Image to draw on
     * @param text Text to draw
     * @param position Starting position
     * @param font_face OpenCV font face
     * @param font_scale Font scale
     * @param color Text color
     * @param thickness Text thickness
     * @return Next Y position after text
     */
    int drawWrappedText(cv::Mat& image, const std::string& text, 
                       cv::Point position, int font_face, double font_scale,
                       const cv::Scalar& color, int thickness);
};