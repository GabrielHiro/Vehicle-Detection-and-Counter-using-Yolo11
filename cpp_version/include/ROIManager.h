#pragma once

#include <opencv2/opencv.hpp>
#include <vector>

/**
 * @brief Region of Interest (ROI) manager for interactive polygon selection
 * 
 * This class handles interactive polygon selection using mouse callbacks
 * and provides functionality to check if points are inside the selected ROI.
 */
class ROIManager {
public:
    /**
     * @brief Constructor
     */
    ROIManager();

    /**
     * @brief Destructor
     */
    ~ROIManager();

    /**
     * @brief Interactive ROI selection on the given frame
     * @param frame Input frame for ROI selection
     * @param window_name Name of the window for display
     * @return true if ROI was successfully selected, false otherwise
     */
    bool selectROI(const cv::Mat& frame, const std::string& window_name = "ROI Selection");

    /**
     * @brief Check if a point is inside the ROI
     * @param point Point to test
     * @return true if point is inside ROI, false otherwise
     */
    bool isPointInROI(const cv::Point& point) const;

    /**
     * @brief Check if the center of a bounding box is inside the ROI
     * @param bbox Bounding box to test
     * @return true if bbox center is inside ROI, false otherwise
     */
    bool isBboxInROI(const cv::Rect& bbox) const;

    /**
     * @brief Draw the ROI polygon on a frame
     * @param frame Frame to draw on
     * @param color Color of the ROI polygon (default: green)
     * @param thickness Line thickness (default: 2)
     */
    void drawROI(cv::Mat& frame, const cv::Scalar& color = cv::Scalar(0, 255, 0), int thickness = 2) const;

    /**
     * @brief Get the ROI polygon points
     * @return Vector of polygon vertices
     */
    std::vector<cv::Point> getROIPoints() const;

    /**
     * @brief Set ROI points manually
     * @param points Vector of polygon vertices
     */
    void setROIPoints(const std::vector<cv::Point>& points);

    /**
     * @brief Check if ROI is valid (has at least 3 points)
     * @return true if ROI is valid, false otherwise
     */
    bool isROIValid() const;

    /**
     * @brief Clear the current ROI
     */
    void clearROI();

    /**
     * @brief Save ROI to file
     * @param filename Output filename
     * @return true if save successful, false otherwise
     */
    bool saveROI(const std::string& filename) const;

    /**
     * @brief Load ROI from file
     * @param filename Input filename
     * @return true if load successful, false otherwise
     */
    bool loadROI(const std::string& filename);

private:
    std::vector<cv::Point> roi_points_;
    bool roi_complete_;
    
    // Static members for mouse callback
    static ROIManager* instance_;
    static cv::Mat temp_frame_;
    static bool drawing_;
    
    /**
     * @brief Static mouse callback function
     * @param event Mouse event type
     * @param x Mouse x coordinate
     * @param y Mouse y coordinate
     * @param flags Mouse event flags
     * @param userdata User data pointer
     */
    static void mouseCallback(int event, int x, int y, int flags, void* userdata);

    /**
     * @brief Redraw the selection frame with current points
     */
    void redrawFrame();
};