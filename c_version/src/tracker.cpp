#include "../include/tracker.h"
#include <opencv2/core/core_c.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

// Variáveis globais para o rastreador
static TrackerConfig current_config;
static TrackedObject* tracked_objects = NULL;
static int max_tracked_objects = 100;
static int next_id = 1;
static int num_tracked_objects = 0;

// Função para calcular IoU (Intersection over Union)
float calculate_iou(float x1, float y1, float w1, float h1, float x2, float y2, float w2, float h2) {
    float x_left = std::max(x1 - w1/2, x2 - w2/2);
    float y_top = std::max(y1 - h1/2, y2 - h2/2);
    float x_right = std::min(x1 + w1/2, x2 + w2/2);
    float y_bottom = std::min(y1 + h1/2, y2 + h2/2);
    
    if (x_right < x_left || y_bottom < y_top)
        return 0.0f;
        
    float intersection_area = (x_right - x_left) * (y_bottom - y_top);
    float area1 = w1 * h1;
    float area2 = w2 * h2;
    float union_area = area1 + area2 - intersection_area;
    
    return intersection_area / union_area;
}

// Inicializa o rastreador
int tracker_init(TrackerConfig* config) {
    if (!config) {
        fprintf(stderr, "Erro: Configuração inválida\n");
        return 0;
    }
    
    // Copiar configuração
    memcpy(&current_config, config, sizeof(TrackerConfig));
    
    // Alocar memória para objetos rastreados
    tracked_objects = (TrackedObject*)malloc(max_tracked_objects * sizeof(TrackedObject));
    if (!tracked_objects) {
        fprintf(stderr, "Erro: Falha na alocação de memória\n");
        return 0;
    }
    
    // Inicializar contadores
    num_tracked_objects = 0;
    next_id = 1;
    
    return 1;
}

// Implementação simplificada do algoritmo SORT (Simple Online and Realtime Tracking)
TrackedObject* tracker_update(Detection* detections, int num_detections, int* num_tracked) {
    if (!tracked_objects || !detections || !num_tracked) {
        fprintf(stderr, "Erro: Rastreador não inicializado ou parâmetros inválidos\n");
        *num_tracked = 0;
        return NULL;
    }
    
    // Matriz de associação (IoU entre detecções e objetos rastreados)
    float** iou_matrix = (float**)malloc(num_detections * sizeof(float*));
    for (int i = 0; i < num_detections; i++) {
        iou_matrix[i] = (float*)malloc(num_tracked_objects * sizeof(float));
        
        for (int j = 0; j < num_tracked_objects; j++) {
            iou_matrix[i][j] = calculate_iou(
                detections[i].x, detections[i].y, detections[i].width, detections[i].height,
                tracked_objects[j].x, tracked_objects[j].y, tracked_objects[j].width, tracked_objects[j].height
            );
        }
    }
    
    // Associação gulosa (greedy matching)
    int* matched_detections = (int*)malloc(num_detections * sizeof(int));
    int* matched_tracks = (int*)malloc(num_tracked_objects * sizeof(int));
    
    for (int i = 0; i < num_detections; i++) {
        matched_detections[i] = -1;
    }
    
    for (int i = 0; i < num_tracked_objects; i++) {
        matched_tracks[i] = -1;
    }
    
    // Associar detecções a objetos rastreados
    for (int i = 0; i < num_detections; i++) {
        float max_iou = current_config.iou_threshold;
        int max_j = -1;
        
        for (int j = 0; j < num_tracked_objects; j++) {
            if (matched_tracks[j] != -1) continue;
            
            if (iou_matrix[i][j] > max_iou) {
                max_iou = iou_matrix[i][j];
                max_j = j;
            }
        }
        
        if (max_j != -1) {
            matched_detections[i] = max_j;
            matched_tracks[max_j] = i;
        }
    }
    
    // Atualizar objetos rastreados
    for (int i = 0; i < num_tracked_objects; i++) {
        if (matched_tracks[i] != -1) {
            // Atualizar objeto rastreado com nova detecção
            int det_idx = matched_tracks[i];
            tracked_objects[i].x = detections[det_idx].x;
            tracked_objects[i].y = detections[det_idx].y;
            tracked_objects[i].width = detections[det_idx].width;
            tracked_objects[i].height = detections[det_idx].height;
            tracked_objects[i].age++;
            tracked_objects[i].total_visible_count++;
            tracked_objects[i].consecutive_invisible_count = 0;
        } else {
            // Incrementar contador de invisibilidade
            tracked_objects[i].consecutive_invisible_count++;
        }
    }
    
    // Remover objetos rastreados que estão invisíveis por muito tempo
    int new_count = 0;
    for (int i = 0; i < num_tracked_objects; i++) {
        if (tracked_objects[i].consecutive_invisible_count <= current_config.max_age) {
            if (i != new_count) {
                memcpy(&tracked_objects[new_count], &tracked_objects[i], sizeof(TrackedObject));
            }
            new_count++;
        }
    }
    num_tracked_objects = new_count;
    
    // Adicionar novas detecções como objetos rastreados
    for (int i = 0; i < num_detections; i++) {
        if (matched_detections[i] == -1 && num_tracked_objects < max_tracked_objects) {
            tracked_objects[num_tracked_objects].id = next_id++;
            tracked_objects[num_tracked_objects].x = detections[i].x;
            tracked_objects[num_tracked_objects].y = detections[i].y;
            tracked_objects[num_tracked_objects].width = detections[i].width;
            tracked_objects[num_tracked_objects].height = detections[i].height;
            tracked_objects[num_tracked_objects].age = 1;
            tracked_objects[num_tracked_objects].total_visible_count = 1;
            tracked_objects[num_tracked_objects].consecutive_invisible_count = 0;
            num_tracked_objects++;
        }
    }
    
    // Liberar memória
    for (int i = 0; i < num_detections; i++) {
        free(iou_matrix[i]);
    }
    free(iou_matrix);
    free(matched_detections);
    free(matched_tracks);
    
    *num_tracked = num_tracked_objects;
    return tracked_objects;
}

void tracker_cleanup() {
    if (tracked_objects) {
        free(tracked_objects);
        tracked_objects = NULL;
    }
    num_tracked_objects = 0;
}