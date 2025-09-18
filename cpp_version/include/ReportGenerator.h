#pragma once

#include <string>
#include <map>
#include <chrono>

/**
 * @brief Report generator for execution statistics
 * 
 * This class generates comprehensive reports about the vehicle detection
 * and counting session, including statistics and performance metrics.
 */
class ReportGenerator {
public:
    /**
     * @brief Constructor
     */
    ReportGenerator();

    /**
     * @brief Destructor
     */
    ~ReportGenerator();

    /**
     * @brief Start timing the execution
     */
    void startTiming();

    /**
     * @brief Stop timing the execution
     */
    void stopTiming();

    /**
     * @brief Set input video file information
     * @param filename Video filename
     * @param duration_seconds Video duration in seconds
     * @param total_frames Total number of frames
     * @param fps Video FPS
     */
    void setVideoInfo(const std::string& filename, 
                     double duration_seconds,
                     int total_frames,
                     double fps);

    /**
     * @brief Set processing statistics
     * @param frames_processed Number of frames actually processed
     * @param avg_processing_fps Average processing FPS
     */
    void setProcessingStats(int frames_processed, double avg_processing_fps);

    /**
     * @brief Update vehicle counts
     * @param vehicle_counts Map of vehicle class names to counts
     */
    void updateVehicleCounts(const std::map<std::string, int>& vehicle_counts);

    /**
     * @brief Add performance metric
     * @param metric_name Name of the metric
     * @param value Metric value
     */
    void addMetric(const std::string& metric_name, double value);

    /**
     * @brief Generate and save text report
     * @param filename Output filename (default: "relatorio_execucao.txt")
     * @return true if save successful, false otherwise
     */
    bool generateTextReport(const std::string& filename = "relatorio_execucao.txt");

    /**
     * @brief Generate and save JSON report
     * @param filename Output filename (default: "summary.json")
     * @return true if save successful, false otherwise
     */
    bool generateJSONReport(const std::string& filename = "summary.json");

    /**
     * @brief Print summary to console
     */
    void printSummary();

    /**
     * @brief Get total processing time in seconds
     * @return Processing time in seconds
     */
    double getProcessingTime() const;

    /**
     * @brief Get total vehicle count
     * @return Total number of vehicles counted
     */
    int getTotalVehicleCount() const;

private:
    std::chrono::steady_clock::time_point start_time_;
    std::chrono::steady_clock::time_point end_time_;
    bool timing_active_;
    
    // Video information
    std::string video_filename_;
    double video_duration_;
    int total_frames_;
    double video_fps_;
    
    // Processing statistics
    int frames_processed_;
    double avg_processing_fps_;
    
    // Vehicle counts
    std::map<std::string, int> vehicle_counts_;
    
    // Additional metrics
    std::map<std::string, double> metrics_;

    /**
     * @brief Get current timestamp as string
     * @return Formatted timestamp string
     */
    std::string getCurrentTimestamp();

    /**
     * @brief Format duration in seconds to human-readable string
     * @param seconds Duration in seconds
     * @return Formatted duration string (e.g., "1h 23m 45s")
     */
    std::string formatDuration(double seconds);

    /**
     * @brief Escape JSON string
     * @param str Input string
     * @return JSON-escaped string
     */
    std::string escapeJSON(const std::string& str);
};