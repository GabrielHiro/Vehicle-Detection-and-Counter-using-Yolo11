#include "ReportGenerator.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <ctime>

ReportGenerator::ReportGenerator() 
    : timing_active_(false)
    , video_duration_(0.0)
    , total_frames_(0)
    , video_fps_(0.0)
    , frames_processed_(0)
    , avg_processing_fps_(0.0) {
}

ReportGenerator::~ReportGenerator() {
}

void ReportGenerator::startTiming() {
    start_time_ = std::chrono::steady_clock::now();
    timing_active_ = true;
}

void ReportGenerator::stopTiming() {
    if (timing_active_) {
        end_time_ = std::chrono::steady_clock::now();
        timing_active_ = false;
    }
}

void ReportGenerator::setVideoInfo(const std::string& filename, 
                                  double duration_seconds,
                                  int total_frames,
                                  double fps) {
    video_filename_ = filename;
    video_duration_ = duration_seconds;
    total_frames_ = total_frames;
    video_fps_ = fps;
}

void ReportGenerator::setProcessingStats(int frames_processed, double avg_processing_fps) {
    frames_processed_ = frames_processed;
    avg_processing_fps_ = avg_processing_fps;
}

void ReportGenerator::updateVehicleCounts(const std::map<std::string, int>& vehicle_counts) {
    vehicle_counts_ = vehicle_counts;
}

void ReportGenerator::addMetric(const std::string& metric_name, double value) {
    metrics_[metric_name] = value;
}

bool ReportGenerator::generateTextReport(const std::string& filename) {
    std::ofstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Error: Cannot create report file " << filename << std::endl;
        return false;
    }
    
    file << "========================================" << std::endl;
    file << "  RELATÓRIO DE EXECUÇÃO" << std::endl;
    file << "  Vehicle Detection & Counter - C++" << std::endl;
    file << "========================================" << std::endl;
    file << std::endl;
    
    // Execution info
    file << "Data e Hora da Execução: " << getCurrentTimestamp() << std::endl;
    file << "Arquivo de Vídeo Processado: " << video_filename_ << std::endl;
    file << std::endl;
    
    // Video information
    file << "--- INFORMAÇÕES DO VÍDEO ---" << std::endl;
    file << "Duração do Vídeo: " << formatDuration(video_duration_) << std::endl;
    file << "Total de Frames: " << total_frames_ << std::endl;
    file << "FPS do Vídeo: " << std::fixed << std::setprecision(2) << video_fps_ << std::endl;
    file << std::endl;
    
    // Processing statistics
    file << "--- ESTATÍSTICAS DE PROCESSAMENTO ---" << std::endl;
    double processing_time = getProcessingTime();
    file << "Duração Total do Processamento: " << formatDuration(processing_time) << std::endl;
    file << "Frames Processados: " << frames_processed_ << " de " << total_frames_ << std::endl;
    
    if (total_frames_ > 0) {
        double completion_rate = static_cast<double>(frames_processed_) / total_frames_ * 100.0;
        file << "Taxa de Conclusão: " << std::fixed << std::setprecision(1) << completion_rate << "%" << std::endl;
    }
    
    file << "FPS Médio de Processamento: " << std::fixed << std::setprecision(2) << avg_processing_fps_ << std::endl;
    
    if (video_fps_ > 0) {
        double speed_ratio = avg_processing_fps_ / video_fps_;
        file << "Velocidade de Processamento: " << std::fixed << std::setprecision(2) << speed_ratio << "x tempo real" << std::endl;
    }
    file << std::endl;
    
    // Vehicle counts
    file << "--- CONTAGEM DE VEÍCULOS ---" << std::endl;
    int total_vehicles = getTotalVehicleCount();
    file << "Total de Veículos Contados: " << total_vehicles << std::endl;
    file << std::endl;
    
    file << "Contagem Detalhada por Classe:" << std::endl;
    for (const auto& count : vehicle_counts_) {
        file << "  " << count.first << ": " << count.second << std::endl;
    }
    file << std::endl;
    
    // Additional metrics
    if (!metrics_.empty()) {
        file << "--- MÉTRICAS ADICIONAIS ---" << std::endl;
        for (const auto& metric : metrics_) {
            file << metric.first << ": " << std::fixed << std::setprecision(3) << metric.second << std::endl;
        }
        file << std::endl;
    }
    
    // Performance analysis
    file << "--- ANÁLISE DE PERFORMANCE ---" << std::endl;
    if (avg_processing_fps_ > 0 && video_fps_ > 0) {
        if (avg_processing_fps_ >= video_fps_) {
            file << "✓ Processamento em tempo real alcançado" << std::endl;
        } else {
            file << "⚠ Processamento mais lento que tempo real" << std::endl;
            double delay_factor = video_fps_ / avg_processing_fps_;
            file << "  Fator de atraso: " << std::fixed << std::setprecision(2) << delay_factor << "x" << std::endl;
        }
    }
    
    if (processing_time > 0 && total_vehicles > 0) {
        double vehicles_per_second = total_vehicles / processing_time;
        file << "Taxa de Detecção: " << std::fixed << std::setprecision(2) << vehicles_per_second << " veículos/segundo" << std::endl;
    }
    
    file << std::endl;
    file << "========================================" << std::endl;
    file << "Relatório gerado automaticamente" << std::endl;
    file << "========================================" << std::endl;
    
    file.close();
    std::cout << "Relatório de texto salvo em: " << filename << std::endl;
    return true;
}

bool ReportGenerator::generateJSONReport(const std::string& filename) {
    std::ofstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Error: Cannot create JSON report file " << filename << std::endl;
        return false;
    }
    
    file << "{" << std::endl;
    file << "  \"execution_info\": {" << std::endl;
    file << "    \"timestamp\": \"" << escapeJSON(getCurrentTimestamp()) << "\"," << std::endl;
    file << "    \"video_file\": \"" << escapeJSON(video_filename_) << "\"," << std::endl;
    file << "    \"processing_time_seconds\": " << std::fixed << std::setprecision(3) << getProcessingTime() << std::endl;
    file << "  }," << std::endl;
    
    file << "  \"video_info\": {" << std::endl;
    file << "    \"duration_seconds\": " << std::fixed << std::setprecision(3) << video_duration_ << "," << std::endl;
    file << "    \"total_frames\": " << total_frames_ << "," << std::endl;
    file << "    \"fps\": " << std::fixed << std::setprecision(2) << video_fps_ << std::endl;
    file << "  }," << std::endl;
    
    file << "  \"processing_stats\": {" << std::endl;
    file << "    \"frames_processed\": " << frames_processed_ << "," << std::endl;
    file << "    \"completion_rate\": " << std::fixed << std::setprecision(1);
    if (total_frames_ > 0) {
        file << (static_cast<double>(frames_processed_) / total_frames_ * 100.0);
    } else {
        file << "0.0";
    }
    file << "," << std::endl;
    file << "    \"avg_processing_fps\": " << std::fixed << std::setprecision(2) << avg_processing_fps_ << "," << std::endl;
    file << "    \"speed_ratio\": " << std::fixed << std::setprecision(2);
    if (video_fps_ > 0) {
        file << (avg_processing_fps_ / video_fps_);
    } else {
        file << "0.0";
    }
    file << std::endl;
    file << "  }," << std::endl;
    
    file << "  \"vehicle_counts\": {" << std::endl;
    file << "    \"total\": " << getTotalVehicleCount() << "," << std::endl;
    file << "    \"by_class\": {" << std::endl;
    
    bool first = true;
    for (const auto& count : vehicle_counts_) {
        if (!first) file << "," << std::endl;
        file << "      \"" << escapeJSON(count.first) << "\": " << count.second;
        first = false;
    }
    file << std::endl;
    file << "    }" << std::endl;
    file << "  }";
    
    if (!metrics_.empty()) {
        file << "," << std::endl;
        file << "  \"additional_metrics\": {" << std::endl;
        first = true;
        for (const auto& metric : metrics_) {
            if (!first) file << "," << std::endl;
            file << "    \"" << escapeJSON(metric.first) << "\": " << std::fixed << std::setprecision(3) << metric.second;
            first = false;
        }
        file << std::endl;
        file << "  }" << std::endl;
    } else {
        file << std::endl;
    }
    
    file << "}" << std::endl;
    
    file.close();
    std::cout << "Relatório JSON salvo em: " << filename << std::endl;
    return true;
}

void ReportGenerator::printSummary() {
    std::cout << std::endl;
    std::cout << "========== RESUMO DA EXECUÇÃO ==========" << std::endl;
    std::cout << "Vídeo: " << video_filename_ << std::endl;
    std::cout << "Tempo de processamento: " << formatDuration(getProcessingTime()) << std::endl;
    std::cout << "Frames processados: " << frames_processed_ << "/" << total_frames_ << std::endl;
    std::cout << "FPS médio: " << std::fixed << std::setprecision(2) << avg_processing_fps_ << std::endl;
    std::cout << "Total de veículos: " << getTotalVehicleCount() << std::endl;
    
    for (const auto& count : vehicle_counts_) {
        if (count.second > 0) {
            std::cout << "  " << count.first << ": " << count.second << std::endl;
        }
    }
    std::cout << "=========================================" << std::endl;
}

double ReportGenerator::getProcessingTime() const {
    if (timing_active_) {
        auto now = std::chrono::steady_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(now - start_time_);
        return duration.count() / 1000.0;
    } else {
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time_ - start_time_);
        return duration.count() / 1000.0;
    }
}

int ReportGenerator::getTotalVehicleCount() const {
    int total = 0;
    for (const auto& count : vehicle_counts_) {
        total += count.second;
    }
    return total;
}

std::string ReportGenerator::getCurrentTimestamp() {
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    auto tm = *std::localtime(&time_t);
    
    std::stringstream ss;
    ss << std::put_time(&tm, "%Y-%m-%d %H:%M:%S");
    return ss.str();
}

std::string ReportGenerator::formatDuration(double seconds) {
    int hours = static_cast<int>(seconds) / 3600;
    int minutes = (static_cast<int>(seconds) % 3600) / 60;
    int secs = static_cast<int>(seconds) % 60;
    int millisecs = static_cast<int>((seconds - static_cast<int>(seconds)) * 1000);
    
    std::stringstream ss;
    if (hours > 0) {
        ss << hours << "h ";
    }
    if (minutes > 0 || hours > 0) {
        ss << minutes << "m ";
    }
    ss << secs;
    if (millisecs > 0) {
        ss << "." << std::setfill('0') << std::setw(3) << millisecs;
    }
    ss << "s";
    
    return ss.str();
}

std::string ReportGenerator::escapeJSON(const std::string& str) {
    std::string escaped;
    for (char c : str) {
        switch (c) {
            case '"': escaped += "\\\""; break;
            case '\\': escaped += "\\\\"; break;
            case '\b': escaped += "\\b"; break;
            case '\f': escaped += "\\f"; break;
            case '\n': escaped += "\\n"; break;
            case '\r': escaped += "\\r"; break;
            case '\t': escaped += "\\t"; break;
            default:
                if (c < ' ') {
                    std::stringstream ss;
                    ss << "\\u" << std::hex << std::setw(4) << std::setfill('0') << static_cast<int>(c);
                    escaped += ss.str();
                } else {
                    escaped += c;
                }
                break;
        }
    }
    return escaped;
}