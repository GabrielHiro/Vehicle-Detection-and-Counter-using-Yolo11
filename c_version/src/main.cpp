#include "../include/detector.h"
#include "../include/tracker.h"
#include "../include/video_processor.h"
#include <iostream>
#include <string>
#include <vector>
#include <cstdlib>
#include <cstring>
#include <getopt.h>

void print_usage(const char* program_name) {
    std::cout << "Uso: " << program_name << " [OPÇÕES]" << std::endl;
    std::cout << std::endl;
    std::cout << "Detector e Contador de Veículos - Versão C++" << std::endl;
    std::cout << "Detecção e contagem de veículos de alto desempenho usando YOLO e rastreamento SORT" << std::endl;
    std::cout << std::endl;
    std::cout << "Opções:" << std::endl;
    std::cout << "  -m, --model CAMINHO      Caminho para o arquivo do modelo YOLO ONNX (obrigatório)" << std::endl;
    std::cout << "  -i, --input CAMINHO      Caminho para o arquivo de vídeo de entrada (obrigatório)" << std::endl;
    std::cout << "  -o, --output CAMINHO     Caminho para o arquivo de vídeo de saída (opcional)" << std::endl;
    std::cout << "  -c, --conf FLOAT         Limiar de confiança (padrão: 0.35)" << std::endl;
    std::cout << "  -n, --nms FLOAT          Limiar de NMS (padrão: 0.5)" << std::endl;
    std::cout << "  -l, --line INT           Posição Y da linha de contagem (padrão: 430)" << std::endl;
    std::cout << "  -s, --stride INT         Stride de processamento de vídeo (padrão: 1)" << std::endl;
    std::cout << "  --classes INT[,INT...]   IDs de classes alvo (padrão: 1,2,3,5,6,7)" << std::endl;
    std::cout << "  -d, --display            Mostrar visualização (opcional)" << std::endl;
    std::cout << "  -h, --help               Mostrar esta mensagem de ajuda" << std::endl;
    std::cout << std::endl;
    std::cout << "Exemplos:" << std::endl;
    std::cout << "  " << program_name << " -m yolo11n.onnx -i video.mp4" << std::endl;
    std::cout << "  " << program_name << " -m model.onnx -i input.mp4 -o output.mp4 -c 0.4" << std::endl;
    std::cout << "  " << program_name << " -m model.onnx -i video.mp4 --classes 1,2,3 -s 2" << std::endl;
    std::cout << std::endl;
    std::cout << "Nota: Você precisa exportar seu modelo YOLO para o formato ONNX primeiro." << std::endl;
    std::cout << "Exemplo: yolo export model=yolo11n.pt format=onnx" << std::endl;
}

int* parse_classes(const char* classes_str, int* num_classes) {
    // Contar o número de classes
    int count = 1;
    for (int i = 0; classes_str[i]; i++) {
        if (classes_str[i] == ',') {
            count++;
        }
    }
    
    // Alocar memória para as classes
    int* classes = new int[count];
    if (!classes) {
        std::cerr << "Erro: Falha na alocação de memória" << std::endl;
        *num_classes = 0;
        return NULL;
    }
    
    // Analisar a string de classes
    char* str_copy = strdup(classes_str);
    char* token = strtok(str_copy, ",");
    int i = 0;
    
    while (token && i < count) {
        classes[i++] = atoi(token);
        token = strtok(NULL, ",");
    }
    
    free(str_copy);
    *num_classes = i;
    return classes;
}

int main(int argc, char* argv[]) {
    std::cout << "Detector e Contador de Veículos - Versão C++" << std::endl;
    std::cout << "==========================================" << std::endl;
    
    // Parâmetros padrão
    std::string model_path = "";
    std::string input_path = "";
    std::string output_path = "";
    float conf_threshold = 0.35f;
    float nms_threshold = 0.5f;
    int counting_line = 430;
    int video_stride = 1;
    int show_display = 0;
    int* target_classes = nullptr;
    int num_classes = 0;
    std::string classes_str = "1,2,3,5,6,7";  // Classes de veículos padrão
    
    // Opções de linha de comando
    static struct option long_options[] = {
        {"help",    no_argument,       0, 'h'},
        {"model",   required_argument, 0, 'm'},
        {"input",   required_argument, 0, 'i'},
        {"output",  required_argument, 0, 'o'},
        {"conf",    required_argument, 0, 'c'},
        {"nms",     required_argument, 0, 'n'},
        {"line",    required_argument, 0, 'l'},
        {"stride",  required_argument, 0, 's'},
        {"classes", required_argument, 0, 'C'},
        {"display", no_argument,       0, 'd'},
        {0, 0, 0, 0}
    };
    
    int opt;
    int option_index = 0;
    
    while ((opt = getopt_long(argc, argv, "hm:i:o:c:n:l:s:d", long_options, &option_index)) != -1) {
        switch (opt) {
            case 'h':
                print_usage(argv[0]);
                return 0;
            case 'm':
                model_path = optarg;
                break;
            case 'i':
                input_path = optarg;
                break;
            case 'o':
                output_path = optarg;
                break;
            case 'c':
                conf_threshold = std::stof(optarg);
                break;
            case 'n':
                nms_threshold = std::stof(optarg);
                break;
            case 'l':
                counting_line = std::stoi(optarg);
                break;
            case 's':
                video_stride = std::stoi(optarg);
                break;
            case 'C':
                classes_str = optarg;
                break;
            case 'd':
                show_display = 1;
                break;
            default:
                std::cerr << "Opção inválida" << std::endl;
                print_usage(argv[0]);
                return 1;
        }
    }
    
    // Verificar parâmetros obrigatórios
    if (model_path.empty() || input_path.empty()) {
        std::cerr << "Erro: Os parâmetros --model e --input são obrigatórios" << std::endl;
        print_usage(argv[0]);
        return 1;
    }
    
    // Analisar classes alvo
    target_classes = parse_classes(classes_str.c_str(), &num_classes);
    if (!target_classes || num_classes == 0) {
        std::cerr << "Erro: Falha ao analisar classes alvo" << std::endl;
        return 1;
    }
    
    // Configurar detector
    DetectorConfig detector_config;
    strncpy(detector_config.model_path, model_path.c_str(), sizeof(detector_config.model_path) - 1);
    detector_config.model_path[sizeof(detector_config.model_path) - 1] = '\0';
    detector_config.conf_threshold = conf_threshold;
    detector_config.nms_threshold = nms_threshold;
    detector_config.target_classes = target_classes;
    detector_config.num_classes = num_classes;
    
    // Inicializar detector
    if (!detector_init(&detector_config)) {
        std::cerr << "Erro: Falha ao inicializar detector" << std::endl;
        delete[] target_classes;
        return 1;
    }
    
    // Configurar rastreador
    TrackerConfig tracker_config;
    tracker_config.iou_threshold = 0.3f;
    tracker_config.max_age = 10;
    tracker_config.min_hits = 3;
    
    if (!tracker_init(&tracker_config)) {
        std::cerr << "Erro: Falha ao inicializar rastreador" << std::endl;
        detector_cleanup();
        delete[] target_classes;
        return 1;
    }
    
    // Configurar processador de vídeo
    VideoProcessorConfig vp_config;
    std::string input_str = input_path;
    std::string output_str = output_path;
    
    strncpy(vp_config.input_path, input_str.c_str(), sizeof(vp_config.input_path) - 1);
    vp_config.input_path[sizeof(vp_config.input_path) - 1] = '\0';
    
    if (!output_str.empty()) {
        strncpy(vp_config.output_path, output_str.c_str(), sizeof(vp_config.output_path) - 1);
        vp_config.output_path[sizeof(vp_config.output_path) - 1] = '\0';
    } else {
        vp_config.output_path[0] = '\0';
    }
    
    vp_config.counting_line = counting_line;
    vp_config.video_stride = video_stride;
    vp_config.show_display = show_display;
    
    // Inicializar processador de vídeo
    if (!video_processor_init(&vp_config)) {
        std::cerr << "Erro: Falha ao inicializar processador de vídeo" << std::endl;
        tracker_cleanup();
        detector_cleanup();
        delete[] target_classes;
        return 1;
    }
    
    std::cout << "Processando vídeo: " << input_path << std::endl;
    
    // Executar processamento
    CountingStats stats = video_processor_run();
    
    // Exibir resultados
    std::cout << "\nResultados da contagem:" << std::endl;
    std::cout << "Veículos subindo: " << stats.vehicles_up << std::endl;
    std::cout << "Veículos descendo: " << stats.vehicles_down << std::endl;
    std::cout << "Total de veículos: " << stats.total_vehicles << std::endl;
    
    // Limpar recursos
    video_processor_cleanup();
    tracker_cleanup();
    detector_cleanup();
    delete[] target_classes;
    
    std::cout << "Processamento concluído com sucesso!" << std::endl;
    return 0;
}