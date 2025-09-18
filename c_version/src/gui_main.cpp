#include "../include/gui.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char* argv[]) {
    printf("Detector e Contador de Veículos - Interface Gráfica\n");
    printf("=================================================\n");
    
    // Configuração da interface gráfica
    GUIConfig config;
    config.window_width = 800;
    config.window_height = 600;
    
    // Verificar se foi especificado um arquivo de configuração
    if (argc > 1) {
        strncpy(config.config_file_path, argv[1], sizeof(config.config_file_path) - 1);
    } else {
        config.config_file_path[0] = '\0';
    }
    
    // Inicializar interface gráfica
    if (!gui_init(argc, argv, &config)) {
        fprintf(stderr, "Erro: Falha ao inicializar a interface gráfica\n");
        return 1;
    }
    
    // Executar loop principal
    gui_run();
    
    // Limpar recursos
    gui_cleanup();
    
    return 0;
}