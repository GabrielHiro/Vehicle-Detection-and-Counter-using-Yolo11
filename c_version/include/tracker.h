#ifndef TRACKER_H
#define TRACKER_H

#include "detector.h"

// Estrutura para representar um objeto rastreado
typedef struct {
    int id;
    float x, y, width, height;
    float* kalman_state;
    int age;
    int total_visible_count;
    int consecutive_invisible_count;
} TrackedObject;

// Estrutura para configuração do rastreador
typedef struct {
    float iou_threshold;
    int max_age;
    int min_hits;
} TrackerConfig;

// Inicializa o rastreador com as configurações fornecidas
int tracker_init(TrackerConfig* config);

// Atualiza o rastreador com novas detecções
TrackedObject* tracker_update(Detection* detections, int num_detections, int* num_tracked);

// Libera recursos do rastreador
void tracker_cleanup();

#endif // TRACKER_H