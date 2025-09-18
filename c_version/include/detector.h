#ifndef DETECTOR_H
#define DETECTOR_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Estrutura para armazenar uma detecção
typedef struct {
    float x, y, width, height;
    float confidence;
    int class_id;
} Detection;

// Estrutura para armazenar configurações do detector
typedef struct {
    char model_path[256];
    float conf_threshold;
    float nms_threshold;
    int* target_classes;
    int num_classes;
} DetectorConfig;

// Inicializa o detector com as configurações fornecidas
int detector_init(DetectorConfig* config);

// Processa um frame e retorna as detecções
Detection* detector_process_frame(unsigned char* frame_data, int width, int height, int channels, int* num_detections);

// Libera recursos do detector
void detector_cleanup();

#endif // DETECTOR_H