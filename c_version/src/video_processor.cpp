#include "../include/video_processor.h"
#include <opencv2/opencv.hpp>

// Configuração global
static VideoProcessorConfig current_config;
static cv::VideoCapture capture;
static cv::VideoWriter writer;
static bool capture_open = false;
static bool writer_open = false;
static volatile bool stop_requested = false;
static int progress_current = 0;
static int progress_total = 0;

int video_processor_init(VideoProcessorConfig* config) {
    if (!config || !config->input_path[0]) {
        fprintf(stderr, "Erro: Configuração inválida\n");
        return 0;
    }
    
    // Copiar configuração
    memcpy(&current_config, config, sizeof(VideoProcessorConfig));
    
    // Abrir vídeo de entrada
    capture.open(config->input_path);
    if (!capture.isOpened()) {
        fprintf(stderr, "Erro: Não foi possível abrir o vídeo: %s\n", config->input_path);
        return 0;
    }
    capture_open = true;
    
    // Obter propriedades do vídeo
    int width = (int)capture.get(cv::CAP_PROP_FRAME_WIDTH);
    int height = (int)capture.get(cv::CAP_PROP_FRAME_HEIGHT);
    double fps = capture.get(cv::CAP_PROP_FPS);
    progress_total = (int)capture.get(cv::CAP_PROP_FRAME_COUNT);
    progress_current = 0;
    stop_requested = false;
    
    // Criar vídeo de saída se necessário
    if (config->output_path[0]) {
        writer.open(
            config->output_path,
            cv::VideoWriter::fourcc('M','J','P','G'),
            fps,
            cv::Size(width, height)
        );
        
        if (!writer.isOpened()) {
            fprintf(stderr, "Aviso: Não foi possível criar o vídeo de saída: %s\n", config->output_path);
        } else {
            writer_open = true;
        }
    }
    
    return 1;
}

CountingStats video_processor_run() {
    CountingStats stats = {0, 0, 0};
    
    if (!capture_open) {
        fprintf(stderr, "Erro: Processador de vídeo não inicializado\n");
        return stats;
    }
    
    // Contadores para veículos
    int frame_count = 0;
    
    // Criar janela de exibição se necessário
    if (current_config.show_display) {
        cv::namedWindow("Vehicle Detection", cv::WINDOW_NORMAL);
    }
    
    // Processar frames
    cv::Mat frame;
    while (capture.read(frame)) {
        progress_current++;
        if (stop_requested) {
            break;
        }
        // Processar apenas frames de acordo com o stride
        if (frame_count % current_config.video_stride == 0) {
            // Converter frame para formato adequado
            unsigned char* frame_data = frame.data;
            int width = frame.cols;
            int height = frame.rows;
            int channels = frame.channels();
            
            // Detectar veículos
            int num_detections = 0;
            Detection* detections = detector_process_frame(frame_data, width, height, channels, &num_detections);
            
            // Rastrear veículos
            int num_tracked = 0;
            TrackedObject* tracked_objects = tracker_update(detections, num_detections, &num_tracked);
            
            // Contar veículos que cruzam a linha
            for (int i = 0; i < num_tracked; i++) {
                // Verificar se o objeto cruzou a linha de contagem
                float y_center = tracked_objects[i].y;
                
                // Verificar se o objeto cruzou a linha de contagem
                // Implementação simplificada - na prática, precisaríamos verificar a direção do movimento
                if (abs(y_center - current_config.counting_line) < 5) {
                    if (y_center < current_config.counting_line) {
                        stats.vehicles_up++;
                    } else {
                        stats.vehicles_down++;
                    }
                    stats.total_vehicles++;
                }
            }
            
            // Desenhar resultados no frame
            if (current_config.show_display || writer_open) {
                // Desenhar linha de contagem
                cv::Point pt1(0, current_config.counting_line);
                cv::Point pt2(width, current_config.counting_line);
                cv::line(frame, pt1, pt2, cv::Scalar(255, 0, 0), 2);
                
                // Desenhar caixas delimitadoras
                for (int i = 0; i < num_tracked; i++) {
                    int x1 = (int)(tracked_objects[i].x - tracked_objects[i].width/2);
                    int y1 = (int)(tracked_objects[i].y - tracked_objects[i].height/2);
                    int x2 = (int)(tracked_objects[i].x + tracked_objects[i].width/2);
                    int y2 = (int)(tracked_objects[i].y + tracked_objects[i].height/2);
                    
                    cv::Point pt1(x1, y1);
                    cv::Point pt2(x2, y2);
                    cv::rectangle(frame, pt1, pt2, cv::Scalar(0, 255, 0), 2);
                    
                    // Desenhar ID
                    char id_text[20];
                    sprintf(id_text, "ID: %d", tracked_objects[i].id);
                    cv::putText(frame, id_text, cv::Point(x1, y1 - 10), 
                              cv::FONT_HERSHEY_SIMPLEX, 0.5, cv::Scalar(0, 255, 0), 1);
                }
                
                // Desenhar contadores
                char counter_text[100];
                sprintf(counter_text, "Up: %d | Down: %d | Total: %d", 
                        stats.vehicles_up, stats.vehicles_down, stats.total_vehicles);
                cv::putText(frame, counter_text, cv::Point(10, 30), 
                          cv::FONT_HERSHEY_SIMPLEX, 0.7, cv::Scalar(255, 255, 255), 2);
            }
            
            // Exibir frame
            if (current_config.show_display) {
                cv::imshow("Vehicle Detection", frame);
                
                // Verificar tecla pressionada (ESC para sair)
                if (cv::waitKey(1) == 27) {
                    break;
                }
            }
            
            // Salvar frame no vídeo de saída
            if (writer_open) {
                writer.write(frame);
            }
            
            // Liberar memória
            if (detections) {
                free(detections);
            }
        }
        
        frame_count++;
    }
    
    // Fechar janela de exibição
    if (current_config.show_display) {
        cv::destroyWindow("Vehicle Detection");
    }
    
    return stats;
}

void video_processor_cleanup() {
    if (capture_open) {
        capture.release();
        capture_open = false;
    }
    
    if (writer_open) {
        writer.release();
        writer_open = false;
    }
}

void video_processor_request_stop() {
    stop_requested = true;
}

void video_processor_reset_stop() {
    stop_requested = false;
}

int video_processor_get_progress(int* current, int* total) {
    if (!capture_open) return 0;
    if (current) *current = progress_current;
    if (total) *total = progress_total;
    return 1;
}