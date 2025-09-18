#ifndef GUI_H
#define GUI_H

#include "detector.h"
#include "tracker.h"
#include "video_processor.h"

// Estrutura para configuração da interface gráfica
typedef struct {
    char config_file_path[256];
    int window_width;
    int window_height;
} GUIConfig;

// Inicializa a interface gráfica
int gui_init(int argc, char* argv[], GUIConfig* config);

// Executa o loop principal da interface gráfica
void gui_run();

// Libera recursos da interface gráfica
void gui_cleanup();

// Função para carregar configurações de um arquivo
int gui_load_config(const char* config_path);

// Função para salvar configurações em um arquivo
int gui_save_config(const char* config_path);

#endif // GUI_H