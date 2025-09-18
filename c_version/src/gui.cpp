#include "../include/gui.h"
#include <gtk/gtk.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Estrutura para armazenar widgets e dados da interface
typedef struct {
    GtkWidget *window;
    GtkWidget *model_entry;
    GtkWidget *input_entry;
    GtkWidget *output_entry;
    GtkWidget *conf_scale;
    GtkWidget *nms_scale;
    GtkWidget *line_spin;
    GtkWidget *stride_spin;
    GtkWidget *classes_entry;
    GtkWidget *display_check;
    GtkWidget *status_bar;
    GtkWidget *start_button;
    GtkWidget *stop_button;
    
    // Configurações atuais
    char model_path[256];
    char input_path[256];
    char output_path[256];
    float conf_threshold;
    float nms_threshold;
    int counting_line;
    int video_stride;
    char classes_str[256];
    int show_display;
    
    // Flag para indicar se o processamento está em execução
    int is_processing;
} GUIData;

// Variáveis globais
static GUIConfig current_config;
static GUIData gui_data;

// Função para selecionar arquivo
void select_file(GtkWidget *entry, const char *title, GtkFileChooserAction action) {
    GtkWidget *dialog;
    GtkFileChooserAction chooser_action = action;
    
    dialog = gtk_file_chooser_dialog_new(title,
                                        GTK_WINDOW(gui_data.window),
                                        chooser_action,
                                        "_Cancel", GTK_RESPONSE_CANCEL,
                                        "_Open", GTK_RESPONSE_ACCEPT,
                                        NULL);
    
    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT) {
        char *filename;
        filename = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dialog));
        gtk_entry_set_text(GTK_ENTRY(entry), filename);
        g_free(filename);
    }
    
    gtk_widget_destroy(dialog);
}

// Callback para botão de seleção de modelo
void on_model_button_clicked(GtkButton *button, gpointer user_data) {
    select_file(gui_data.model_entry, "Selecionar Modelo ONNX", GTK_FILE_CHOOSER_ACTION_OPEN);
}

// Callback para botão de seleção de vídeo de entrada
void on_input_button_clicked(GtkButton *button, gpointer user_data) {
    select_file(gui_data.input_entry, "Selecionar Vídeo de Entrada", GTK_FILE_CHOOSER_ACTION_OPEN);
}

// Callback para botão de seleção de vídeo de saída
void on_output_button_clicked(GtkButton *button, gpointer user_data) {
    select_file(gui_data.output_entry, "Selecionar Vídeo de Saída", GTK_FILE_CHOOSER_ACTION_SAVE);
}

// Função para atualizar a barra de status
void update_status(const char *message) {
    gtk_statusbar_push(GTK_STATUSBAR(gui_data.status_bar), 0, message);
}

// Função para iniciar o processamento de vídeo
void start_processing() {
    if (gui_data.is_processing) {
        update_status("Processamento já em execução");
        return;
    }
    
    // Obter configurações da interface
    strncpy(gui_data.model_path, gtk_entry_get_text(GTK_ENTRY(gui_data.model_entry)), sizeof(gui_data.model_path) - 1);
    strncpy(gui_data.input_path, gtk_entry_get_text(GTK_ENTRY(gui_data.input_entry)), sizeof(gui_data.input_path) - 1);
    strncpy(gui_data.output_path, gtk_entry_get_text(GTK_ENTRY(gui_data.output_entry)), sizeof(gui_data.output_path) - 1);
    gui_data.conf_threshold = (float)gtk_range_get_value(GTK_RANGE(gui_data.conf_scale));
    gui_data.nms_threshold = (float)gtk_range_get_value(GTK_RANGE(gui_data.nms_scale));
    gui_data.counting_line = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(gui_data.line_spin));
    gui_data.video_stride = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(gui_data.stride_spin));
    strncpy(gui_data.classes_str, gtk_entry_get_text(GTK_ENTRY(gui_data.classes_entry)), sizeof(gui_data.classes_str) - 1);
    gui_data.show_display = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(gui_data.display_check));
    
    // Verificar parâmetros obrigatórios
    if (!gui_data.model_path[0] || !gui_data.input_path[0]) {
        update_status("Erro: Modelo e vídeo de entrada são obrigatórios");
        return;
    }
    
    // Desativar botão de iniciar e ativar botão de parar
    gtk_widget_set_sensitive(gui_data.start_button, FALSE);
    gtk_widget_set_sensitive(gui_data.stop_button, TRUE);
    
    // Inicializar detector
    DetectorConfig detector_config;
    strncpy(detector_config.model_path, gui_data.model_path, sizeof(detector_config.model_path) - 1);
    detector_config.conf_threshold = gui_data.conf_threshold;
    detector_config.nms_threshold = gui_data.nms_threshold;
    
    // Analisar classes alvo
    int num_classes = 0;
    int* target_classes = NULL;
    
    // Implementação simplificada para análise de classes
    // Na prática, você usaria a função parse_classes do main.c
    detector_config.target_classes = NULL;
    detector_config.num_classes = 0;
    
    if (!detector_init(&detector_config)) {
        update_status("Erro: Falha ao inicializar o detector");
        gtk_widget_set_sensitive(gui_data.start_button, TRUE);
        gtk_widget_set_sensitive(gui_data.stop_button, FALSE);
        return;
    }
    
    // Inicializar rastreador
    TrackerConfig tracker_config;
    tracker_config.iou_threshold = 0.3f;
    tracker_config.max_age = 30;
    tracker_config.min_hits = 3;
    
    if (!tracker_init(&tracker_config)) {
        update_status("Erro: Falha ao inicializar o rastreador");
        detector_cleanup();
        gtk_widget_set_sensitive(gui_data.start_button, TRUE);
        gtk_widget_set_sensitive(gui_data.stop_button, FALSE);
        return;
    }
    
    // Inicializar processador de vídeo
    VideoProcessorConfig vp_config;
    strncpy(vp_config.input_path, gui_data.input_path, sizeof(vp_config.input_path) - 1);
    strncpy(vp_config.output_path, gui_data.output_path, sizeof(vp_config.output_path) - 1);
    vp_config.counting_line = gui_data.counting_line;
    vp_config.video_stride = gui_data.video_stride;
    vp_config.show_display = gui_data.show_display;
    
    if (!video_processor_init(&vp_config)) {
        update_status("Erro: Falha ao inicializar o processador de vídeo");
        tracker_cleanup();
        detector_cleanup();
        gtk_widget_set_sensitive(gui_data.start_button, TRUE);
        gtk_widget_set_sensitive(gui_data.stop_button, FALSE);
        return;
    }
    
    // Iniciar processamento em uma thread separada
    gui_data.is_processing = 1;
    update_status("Processando vídeo...");
    
    // Na prática, você iniciaria uma thread aqui
    // Por simplicidade, vamos chamar diretamente
    CountingStats stats = video_processor_run();
    
    // Exibir resultados
    char result_message[256];
    sprintf(result_message, "Resultados: %d subindo, %d descendo, %d total", 
            stats.vehicles_up, stats.vehicles_down, stats.total_vehicles);
    update_status(result_message);
    
    // Limpar recursos
    video_processor_cleanup();
    tracker_cleanup();
    detector_cleanup();
    
    // Restaurar estado da interface
    gui_data.is_processing = 0;
    gtk_widget_set_sensitive(gui_data.start_button, TRUE);
    gtk_widget_set_sensitive(gui_data.stop_button, FALSE);
}

// Callback para botão de iniciar
void on_start_button_clicked(GtkButton *button, gpointer user_data) {
    start_processing();
}

// Callback para botão de parar
void on_stop_button_clicked(GtkButton *button, gpointer user_data) {
    if (!gui_data.is_processing) {
        return;
    }
    
    // Na prática, você interromperia a thread de processamento aqui
    update_status("Processamento interrompido");
    
    // Limpar recursos
    video_processor_cleanup();
    tracker_cleanup();
    detector_cleanup();
    
    // Restaurar estado da interface
    gui_data.is_processing = 0;
    gtk_widget_set_sensitive(gui_data.start_button, TRUE);
    gtk_widget_set_sensitive(gui_data.stop_button, FALSE);
}

// Callback para botão de salvar configuração
void on_save_config_button_clicked(GtkButton *button, gpointer user_data) {
    GtkWidget *dialog;
    
    dialog = gtk_file_chooser_dialog_new("Salvar Configuração",
                                        GTK_WINDOW(gui_data.window),
                                        GTK_FILE_CHOOSER_ACTION_SAVE,
                                        "_Cancel", GTK_RESPONSE_CANCEL,
                                        "_Save", GTK_RESPONSE_ACCEPT,
                                        NULL);
    
    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT) {
        char *filename;
        filename = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dialog));
        
        if (gui_save_config(filename)) {
            update_status("Configuração salva com sucesso");
        } else {
            update_status("Erro ao salvar configuração");
        }
        
        g_free(filename);
    }
    
    gtk_widget_destroy(dialog);
}

// Callback para botão de carregar configuração
void on_load_config_button_clicked(GtkButton *button, gpointer user_data) {
    GtkWidget *dialog;
    
    dialog = gtk_file_chooser_dialog_new("Carregar Configuração",
                                        GTK_WINDOW(gui_data.window),
                                        GTK_FILE_CHOOSER_ACTION_OPEN,
                                        "_Cancel", GTK_RESPONSE_CANCEL,
                                        "_Open", GTK_RESPONSE_ACCEPT,
                                        NULL);
    
    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT) {
        char *filename;
        filename = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dialog));
        
        if (gui_load_config(filename)) {
            update_status("Configuração carregada com sucesso");
        } else {
            update_status("Erro ao carregar configuração");
        }
        
        g_free(filename);
    }
    
    gtk_widget_destroy(dialog);
}

// Função para salvar configurações em um arquivo
int gui_save_config(const char* config_path) {
    FILE* file = fopen(config_path, "w");
    if (!file) {
        return 0;
    }
    
    // Obter configurações atuais da interface
    strncpy(gui_data.model_path, gtk_entry_get_text(GTK_ENTRY(gui_data.model_entry)), sizeof(gui_data.model_path) - 1);
    strncpy(gui_data.input_path, gtk_entry_get_text(GTK_ENTRY(gui_data.input_entry)), sizeof(gui_data.input_path) - 1);
    strncpy(gui_data.output_path, gtk_entry_get_text(GTK_ENTRY(gui_data.output_entry)), sizeof(gui_data.output_path) - 1);
    gui_data.conf_threshold = (float)gtk_range_get_value(GTK_RANGE(gui_data.conf_scale));
    gui_data.nms_threshold = (float)gtk_range_get_value(GTK_RANGE(gui_data.nms_scale));
    gui_data.counting_line = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(gui_data.line_spin));
    gui_data.video_stride = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(gui_data.stride_spin));
    strncpy(gui_data.classes_str, gtk_entry_get_text(GTK_ENTRY(gui_data.classes_entry)), sizeof(gui_data.classes_str) - 1);
    gui_data.show_display = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(gui_data.display_check));
    
    // Escrever configurações no arquivo
    fprintf(file, "model_path=%s\n", gui_data.model_path);
    fprintf(file, "input_path=%s\n", gui_data.input_path);
    fprintf(file, "output_path=%s\n", gui_data.output_path);
    fprintf(file, "conf_threshold=%.2f\n", gui_data.conf_threshold);
    fprintf(file, "nms_threshold=%.2f\n", gui_data.nms_threshold);
    fprintf(file, "counting_line=%d\n", gui_data.counting_line);
    fprintf(file, "video_stride=%d\n", gui_data.video_stride);
    fprintf(file, "classes=%s\n", gui_data.classes_str);
    fprintf(file, "show_display=%d\n", gui_data.show_display);
    
    fclose(file);
    return 1;
}

// Função para carregar configurações de um arquivo
int gui_load_config(const char* config_path) {
    FILE* file = fopen(config_path, "r");
    if (!file) {
        return 0;
    }
    
    char line[512];
    char key[256];
    char value[256];
    
    while (fgets(line, sizeof(line), file)) {
        // Remover quebra de linha
        line[strcspn(line, "\n")] = 0;
        
        // Analisar linha no formato chave=valor
        if (sscanf(line, "%[^=]=%[^\n]", key, value) == 2) {
            if (strcmp(key, "model_path") == 0) {
                strncpy(gui_data.model_path, value, sizeof(gui_data.model_path) - 1);
                gtk_entry_set_text(GTK_ENTRY(gui_data.model_entry), value);
            } else if (strcmp(key, "input_path") == 0) {
                strncpy(gui_data.input_path, value, sizeof(gui_data.input_path) - 1);
                gtk_entry_set_text(GTK_ENTRY(gui_data.input_entry), value);
            } else if (strcmp(key, "output_path") == 0) {
                strncpy(gui_data.output_path, value, sizeof(gui_data.output_path) - 1);
                gtk_entry_set_text(GTK_ENTRY(gui_data.output_entry), value);
            } else if (strcmp(key, "conf_threshold") == 0) {
                gui_data.conf_threshold = atof(value);
                gtk_range_set_value(GTK_RANGE(gui_data.conf_scale), gui_data.conf_threshold);
            } else if (strcmp(key, "nms_threshold") == 0) {
                gui_data.nms_threshold = atof(value);
                gtk_range_set_value(GTK_RANGE(gui_data.nms_scale), gui_data.nms_threshold);
            } else if (strcmp(key, "counting_line") == 0) {
                gui_data.counting_line = atoi(value);
                gtk_spin_button_set_value(GTK_SPIN_BUTTON(gui_data.line_spin), gui_data.counting_line);
            } else if (strcmp(key, "video_stride") == 0) {
                gui_data.video_stride = atoi(value);
                gtk_spin_button_set_value(GTK_SPIN_BUTTON(gui_data.stride_spin), gui_data.video_stride);
            } else if (strcmp(key, "classes") == 0) {
                strncpy(gui_data.classes_str, value, sizeof(gui_data.classes_str) - 1);
                gtk_entry_set_text(GTK_ENTRY(gui_data.classes_entry), value);
            } else if (strcmp(key, "show_display") == 0) {
                gui_data.show_display = atoi(value);
                gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(gui_data.display_check), gui_data.show_display);
            }
        }
    }
    
    fclose(file);
    return 1;
}

// Inicializa a interface gráfica
int gui_init(int argc, char* argv[], GUIConfig* config) {
    // Inicializar GTK
    gtk_init(&argc, &argv);
    
    // Copiar configuração
    if (config) {
        memcpy(&current_config, config, sizeof(GUIConfig));
    } else {
        // Configurações padrão
        current_config.window_width = 800;
        current_config.window_height = 600;
        strcpy(current_config.config_file_path, "");
    }
    
    // Criar janela principal
    gui_data.window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(gui_data.window), "Detector e Contador de Veículos");
    gtk_window_set_default_size(GTK_WINDOW(gui_data.window), current_config.window_width, current_config.window_height);
    g_signal_connect(gui_data.window, "destroy", G_CALLBACK(gtk_main_quit), NULL);
    
    // Layout principal
    GtkWidget *main_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_container_add(GTK_CONTAINER(gui_data.window), main_vbox);
    
    // Frame para configurações
    GtkWidget *config_frame = gtk_frame_new("Configurações");
    gtk_box_pack_start(GTK_BOX(main_vbox), config_frame, TRUE, TRUE, 0);
    
    // Grid para organizar os widgets
    GtkWidget *grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid), 10);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 10);
    gtk_container_set_border_width(GTK_CONTAINER(grid), 10);
    gtk_container_add(GTK_CONTAINER(config_frame), grid);
    
    // Modelo YOLO
    GtkWidget *model_label = gtk_label_new("Modelo YOLO:");
    gtk_widget_set_halign(model_label, GTK_ALIGN_START);
    gtk_grid_attach(GTK_GRID(grid), model_label, 0, 0, 1, 1);
    
    gui_data.model_entry = gtk_entry_new();
    gtk_grid_attach(GTK_GRID(grid), gui_data.model_entry, 1, 0, 1, 1);
    
    GtkWidget *model_button = gtk_button_new_with_label("Selecionar");
    g_signal_connect(model_button, "clicked", G_CALLBACK(on_model_button_clicked), NULL);
    gtk_grid_attach(GTK_GRID(grid), model_button, 2, 0, 1, 1);
    
    // Vídeo de entrada
    GtkWidget *input_label = gtk_label_new("Vídeo de entrada:");
    gtk_widget_set_halign(input_label, GTK_ALIGN_START);
    gtk_grid_attach(GTK_GRID(grid), input_label, 0, 1, 1, 1);
    
    gui_data.input_entry = gtk_entry_new();
    gtk_grid_attach(GTK_GRID(grid), gui_data.input_entry, 1, 1, 1, 1);
    
    GtkWidget *input_button = gtk_button_new_with_label("Selecionar");
    g_signal_connect(input_button, "clicked", G_CALLBACK(on_input_button_clicked), NULL);
    gtk_grid_attach(GTK_GRID(grid), input_button, 2, 1, 1, 1);
    
    // Vídeo de saída
    GtkWidget *output_label = gtk_label_new("Vídeo de saída:");
    gtk_widget_set_halign(output_label, GTK_ALIGN_START);
    gtk_grid_attach(GTK_GRID(grid), output_label, 0, 2, 1, 1);
    
    gui_data.output_entry = gtk_entry_new();
    gtk_grid_attach(GTK_GRID(grid), gui_data.output_entry, 1, 2, 1, 1);
    
    GtkWidget *output_button = gtk_button_new_with_label("Selecionar");
    g_signal_connect(output_button, "clicked", G_CALLBACK(on_output_button_clicked), NULL);
    gtk_grid_attach(GTK_GRID(grid), output_button, 2, 2, 1, 1);
    
    // Limiar de confiança
    GtkWidget *conf_label = gtk_label_new("Limiar de confiança:");
    gtk_widget_set_halign(conf_label, GTK_ALIGN_START);
    gtk_grid_attach(GTK_GRID(grid), conf_label, 0, 3, 1, 1);
    
    gui_data.conf_scale = gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, 0.0, 1.0, 0.01);
    gtk_range_set_value(GTK_RANGE(gui_data.conf_scale), 0.35);
    gtk_grid_attach(GTK_GRID(grid), gui_data.conf_scale, 1, 3, 2, 1);
    
    // Limiar de NMS
    GtkWidget *nms_label = gtk_label_new("Limiar de NMS:");
    gtk_widget_set_halign(nms_label, GTK_ALIGN_START);
    gtk_grid_attach(GTK_GRID(grid), nms_label, 0, 4, 1, 1);
    
    gui_data.nms_scale = gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, 0.0, 1.0, 0.01);
    gtk_range_set_value(GTK_RANGE(gui_data.nms_scale), 0.5);
    gtk_grid_attach(GTK_GRID(grid), gui_data.nms_scale, 1, 4, 2, 1);
    
    // Linha de contagem
    GtkWidget *line_label = gtk_label_new("Linha de contagem:");
    gtk_widget_set_halign(line_label, GTK_ALIGN_START);
    gtk_grid_attach(GTK_GRID(grid), line_label, 0, 5, 1, 1);
    
    gui_data.line_spin = gtk_spin_button_new_with_range(0, 2000, 1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(gui_data.line_spin), 430);
    gtk_grid_attach(GTK_GRID(grid), gui_data.line_spin, 1, 5, 2, 1);
    
    // Stride de vídeo
    GtkWidget *stride_label = gtk_label_new("Stride de vídeo:");
    gtk_widget_set_halign(stride_label, GTK_ALIGN_START);
    gtk_grid_attach(GTK_GRID(grid), stride_label, 0, 6, 1, 1);
    
    gui_data.stride_spin = gtk_spin_button_new_with_range(1, 10, 1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(gui_data.stride_spin), 1);
    gtk_grid_attach(GTK_GRID(grid), gui_data.stride_spin, 1, 6, 2, 1);
    
    // Classes alvo
    GtkWidget *classes_label = gtk_label_new("Classes alvo:");
    gtk_widget_set_halign(classes_label, GTK_ALIGN_START);
    gtk_grid_attach(GTK_GRID(grid), classes_label, 0, 7, 1, 1);
    
    gui_data.classes_entry = gtk_entry_new();
    gtk_entry_set_text(GTK_ENTRY(gui_data.classes_entry), "1,2,3,5,6,7");
    gtk_grid_attach(GTK_GRID(grid), gui_data.classes_entry, 1, 7, 2, 1);
    
    // Mostrar visualização
    gui_data.display_check = gtk_check_button_new_with_label("Mostrar visualização");
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(gui_data.display_check), TRUE);
    gtk_grid_attach(GTK_GRID(grid), gui_data.display_check, 0, 8, 3, 1);
    
    // Botões de controle
    GtkWidget *button_box = gtk_button_box_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_button_box_set_layout(GTK_BUTTON_BOX(button_box), GTK_BUTTONBOX_CENTER);
    gtk_box_set_spacing(GTK_BOX(button_box), 10);
    gtk_box_pack_start(GTK_BOX(main_vbox), button_box, FALSE, FALSE, 0);
    
    // Botão de iniciar
    gui_data.start_button = gtk_button_new_with_label("Iniciar Processamento");
    g_signal_connect(gui_data.start_button, "clicked", G_CALLBACK(on_start_button_clicked), NULL);
    gtk_container_add(GTK_CONTAINER(button_box), gui_data.start_button);
    
    // Botão de parar
    gui_data.stop_button = gtk_button_new_with_label("Parar Processamento");
    g_signal_connect(gui_data.stop_button, "clicked", G_CALLBACK(on_stop_button_clicked), NULL);
    gtk_widget_set_sensitive(gui_data.stop_button, FALSE);
    gtk_container_add(GTK_CONTAINER(button_box), gui_data.stop_button);
    
    // Botões de configuração
    GtkWidget *save_config_button = gtk_button_new_with_label("Salvar Configuração");
    g_signal_connect(save_config_button, "clicked", G_CALLBACK(on_save_config_button_clicked), NULL);
    gtk_container_add(GTK_CONTAINER(button_box), save_config_button);
    
    GtkWidget *load_config_button = gtk_button_new_with_label("Carregar Configuração");
    g_signal_connect(load_config_button, "clicked", G_CALLBACK(on_load_config_button_clicked), NULL);
    gtk_container_add(GTK_CONTAINER(button_box), load_config_button);
    
    // Barra de status
    gui_data.status_bar = gtk_statusbar_new();
    gtk_box_pack_start(GTK_BOX(main_vbox), gui_data.status_bar, FALSE, FALSE, 0);
    update_status("Pronto");
    
    // Inicializar flags
    gui_data.is_processing = 0;
    
    // Carregar configuração se especificada
    if (current_config.config_file_path[0]) {
        gui_load_config(current_config.config_file_path);
    }
    
    // Mostrar todos os widgets
    gtk_widget_show_all(gui_data.window);
    
    return 1;
}

// Executa o loop principal da interface gráfica
void gui_run() {
    gtk_main();
}

// Libera recursos da interface gráfica
void gui_cleanup() {
    // Nada a fazer aqui, GTK cuida da limpeza
}