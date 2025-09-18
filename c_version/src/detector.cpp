#include "../include/detector.h"
#include <opencv2/opencv.hpp>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Variáveis globais para o detector
static cv::Mat model;
static DetectorConfig current_config;

int detector_init(DetectorConfig* config) {
    if (!config || !config->model_path[0]) {
        fprintf(stderr, "Erro: Configuração inválida\n");
        return 0;
    }

    // Copiar configuração
    memcpy(&current_config, config, sizeof(DetectorConfig));
    
    // Na versão C++ simplificada
    fprintf(stderr, "Aviso: Usando detector simplificado baseado em contornos\n");
    
    return 1;
}

Detection* detector_process_frame(unsigned char* frame_data, int width, int height, int channels, int* num_detections) {
    if (!frame_data || !num_detections) {
        fprintf(stderr, "Erro: Parâmetros inválidos\n");
        *num_detections = 0;
        return NULL;
    }
    
    // Criar imagem OpenCV a partir dos dados do frame
    cv::Mat frame(height, width, CV_8UC3, frame_data);
    
    // Versão simplificada - detectar objetos usando detecção de contornos
    cv::Mat gray, thresh;
    cv::cvtColor(frame, gray, cv::COLOR_BGR2GRAY);
    
    // Aplicar threshold
    cv::threshold(gray, thresh, current_config.conf_threshold * 255, 255, cv::THRESH_BINARY);
    
    // Encontrar contornos
    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(thresh, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
    
    // Contar detecções
    int count = contours.size();
    
    // Alocar memória para as detecções
    Detection* detections = (Detection*)malloc(count * sizeof(Detection));
    if (!detections) {
        *num_detections = 0;
        return NULL;
    }
    
    // Preencher detecções
    for (int i = 0; i < count; i++) {
        cv::Rect rect = cv::boundingRect(contours[i]);
        
        detections[i].x = rect.x;
        detections[i].y = rect.y;
        detections[i].width = rect.width;
        detections[i].height = rect.height;
        detections[i].confidence = 0.8; // Valor fixo para simplificar
        detections[i].class_id = 2;     // Assumindo que é um carro
    }
    
    *num_detections = count;
    return detections;
}

void detector_cleanup() {
    // Liberar recursos
    model.release();
}