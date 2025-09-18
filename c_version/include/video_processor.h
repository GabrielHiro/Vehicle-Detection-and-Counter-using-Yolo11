#ifndef VIDEO_PROCESSOR_H
#define VIDEO_PROCESSOR_H

#include "detector.h"
#include "tracker.h"

// Estrutura para configuração do processador de vídeo
typedef struct {
    char input_path[256];
    char output_path[256];
    int counting_line;
    int video_stride;
    int show_display;
} VideoProcessorConfig;

// Estrutura para estatísticas de contagem
typedef struct {
    int vehicles_up;
    int vehicles_down;
    int total_vehicles;
} CountingStats;

// Inicializa o processador de vídeo
int video_processor_init(VideoProcessorConfig* config);

// Processa o vídeo e retorna estatísticas
CountingStats video_processor_run();

// Libera recursos do processador de vídeo
void video_processor_cleanup();

// Solicita parada graciosa do processamento (verificada entre frames)
void video_processor_request_stop();

// Reseta o sinal de parada antes de iniciar novo processamento
void video_processor_reset_stop();

// Obtém progresso atual (frames lidos) e total estimado; retorna 1 se disponível
int video_processor_get_progress(int* current, int* total);

#endif // VIDEO_PROCESSOR_H