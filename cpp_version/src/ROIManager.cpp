#include "ROIManager.h"
#include <iostream>
#include <fstream>
#include <algorithm>

// Static member initialization
ROIManager* ROIManager::instance_ = nullptr;
cv::Mat ROIManager::temp_frame_;
bool ROIManager::drawing_ = false;

ROIManager::ROIManager() 
    : roi_complete_(false) {
    instance_ = this;
}

ROIManager::~ROIManager() {
    if (instance_ == this) {
        instance_ = nullptr;
    }
}

bool ROIManager::selectROI(const cv::Mat& frame, const std::string& window_name) {
    if (frame.empty()) {
        std::cerr << "Error: Empty frame for ROI selection" << std::endl;
        return false;
    }
    
    roi_points_.clear();
    roi_complete_ = false;
    drawing_ = false;
    
    // Create a copy of the frame for manipulation
    frame.copyTo(temp_frame_);
    
    // Create window and set mouse callback
    cv::namedWindow(window_name, cv::WINDOW_AUTOSIZE);
    cv::setMouseCallback(window_name, mouseCallback, this);
    
    std::cout << "ROI Selection Instructions:" << std::endl;
    std::cout << "- Left click to add polygon vertices" << std::endl;
    std::cout << "- Right click to complete the polygon" << std::endl;
    std::cout << "- Press 'r' to reset" << std::endl;
    std::cout << "- Press 'Enter' or 'Space' to confirm" << std::endl;
    std::cout << "- Press 'Esc' to cancel" << std::endl;
    
    while (true) {
        cv::imshow(window_name, temp_frame_);
        
        int key = cv::waitKey(30) & 0xFF;
        
        if (key == 27) {  // Esc - cancel
            roi_points_.clear();
            roi_complete_ = false;
            cv::destroyWindow(window_name);
            return false;
        } else if (key == 13 || key == 32) {  // Enter or Space - confirm
            if (roi_points_.size() >= 3) {
                roi_complete_ = true;
                cv::destroyWindow(window_name);
                std::cout << "ROI selected with " << roi_points_.size() << " points" << std::endl;
                return true;
            } else {
                std::cout << "Need at least 3 points to define a polygon" << std::endl;
            }
        } else if (key == 'r' || key == 'R') {  // Reset
            roi_points_.clear();
            roi_complete_ = false;
            frame.copyTo(temp_frame_);
            std::cout << "ROI reset" << std::endl;
        }
    }
    
    return false;
}

bool ROIManager::isPointInROI(const cv::Point& point) const {
    if (!isROIValid()) {
        return true;  // If no ROI, consider all points inside
    }
    
    return cv::pointPolygonTest(roi_points_, point, false) >= 0;
}

bool ROIManager::isBboxInROI(const cv::Rect& bbox) const {
    if (!isROIValid()) {
        return true;  // If no ROI, consider all bboxes inside
    }
    
    // Check if the center point of the bbox is inside ROI
    cv::Point center(bbox.x + bbox.width / 2, bbox.y + bbox.height / 2);
    return isPointInROI(center);
}

void ROIManager::drawROI(cv::Mat& frame, const cv::Scalar& color, int thickness) const {
    if (!isROIValid()) {
        return;
    }
    
    // Draw polygon
    const cv::Point* pts = &roi_points_[0];
    int npts = roi_points_.size();
    cv::polylines(frame, &pts, &npts, 1, true, color, thickness);
    
    // Fill polygon with semi-transparent overlay
    cv::Mat overlay;
    frame.copyTo(overlay);
    cv::fillPoly(overlay, roi_points_, cv::Scalar(color[0], color[1], color[2]));
    cv::addWeighted(frame, 0.7, overlay, 0.3, 0, frame);
    
    // Draw vertices
    for (size_t i = 0; i < roi_points_.size(); ++i) {
        cv::circle(frame, roi_points_[i], 5, color, -1);
        cv::putText(frame, std::to_string(i + 1), 
                   cv::Point(roi_points_[i].x + 10, roi_points_[i].y - 10),
                   cv::FONT_HERSHEY_SIMPLEX, 0.5, color, 1);
    }
}

std::vector<cv::Point> ROIManager::getROIPoints() const {
    return roi_points_;
}

void ROIManager::setROIPoints(const std::vector<cv::Point>& points) {
    roi_points_ = points;
    roi_complete_ = points.size() >= 3;
}

bool ROIManager::isROIValid() const {
    return roi_complete_ && roi_points_.size() >= 3;
}

void ROIManager::clearROI() {
    roi_points_.clear();
    roi_complete_ = false;
}

bool ROIManager::saveROI(const std::string& filename) const {
    if (!isROIValid()) {
        return false;
    }
    
    std::ofstream file(filename);
    if (!file.is_open()) {
        return false;
    }
    
    file << roi_points_.size() << std::endl;
    for (const auto& point : roi_points_) {
        file << point.x << " " << point.y << std::endl;
    }
    
    file.close();
    return true;
}

bool ROIManager::loadROI(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        return false;
    }
    
    int num_points;
    file >> num_points;
    
    if (num_points < 3) {
        file.close();
        return false;
    }
    
    roi_points_.clear();
    roi_points_.reserve(num_points);
    
    for (int i = 0; i < num_points; ++i) {
        int x, y;
        file >> x >> y;
        roi_points_.emplace_back(x, y);
    }
    
    file.close();
    roi_complete_ = true;
    return true;
}

void ROIManager::mouseCallback(int event, int x, int y, int /* flags */, void* userdata) {
    ROIManager* roi_manager = static_cast<ROIManager*>(userdata);
    
    if (roi_manager == nullptr) {
        return;
    }
    
    if (event == cv::EVENT_LBUTTONDOWN) {
        // Add new point
        roi_manager->roi_points_.emplace_back(x, y);
        roi_manager->redrawFrame();
        
        std::cout << "Added point " << roi_manager->roi_points_.size() 
                  << ": (" << x << ", " << y << ")" << std::endl;
        
    } else if (event == cv::EVENT_RBUTTONDOWN) {
        // Complete polygon
        if (roi_manager->roi_points_.size() >= 3) {
            roi_manager->roi_complete_ = true;
            roi_manager->redrawFrame();
            std::cout << "Polygon completed with " << roi_manager->roi_points_.size() 
                      << " points" << std::endl;
        } else {
            std::cout << "Need at least 3 points to complete polygon" << std::endl;
        }
    }
}

void ROIManager::redrawFrame() {
    if (temp_frame_.empty()) {
        return;
    }
    
    cv::Mat display_frame;
    temp_frame_.copyTo(display_frame);
    
    // Draw current polygon
    if (roi_points_.size() > 1) {
        for (size_t i = 1; i < roi_points_.size(); ++i) {
            cv::line(display_frame, roi_points_[i-1], roi_points_[i], 
                    cv::Scalar(0, 255, 0), 2);
        }
        
        // If polygon is complete, close it
        if (roi_complete_ && roi_points_.size() > 2) {
            cv::line(display_frame, roi_points_.back(), roi_points_.front(), 
                    cv::Scalar(0, 255, 0), 2);
        }
    }
    
    // Draw vertices
    for (size_t i = 0; i < roi_points_.size(); ++i) {
        cv::circle(display_frame, roi_points_[i], 5, cv::Scalar(0, 0, 255), -1);
        cv::putText(display_frame, std::to_string(i + 1), 
                   cv::Point(roi_points_[i].x + 10, roi_points_[i].y - 10),
                   cv::FONT_HERSHEY_SIMPLEX, 0.5, cv::Scalar(255, 255, 255), 1);
    }
    
    display_frame.copyTo(temp_frame_);
}