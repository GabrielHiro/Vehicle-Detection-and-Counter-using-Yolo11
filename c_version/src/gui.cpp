#include "../include/gui.h"
#include <gtk/gtk.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <opencv2/opencv.hpp>
#include <algorithm>
#include <cmath>

// Estrutura para armazenar widgets e dados da interface
typedef struct {
    GtkWidget *window;
    GtkWidget *drawing_area;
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
    GtkWidget *progress_bar;
    GtkWidget *start_button;
    GtkWidget *stop_button;
    GtkWidget *start_nodisplay_button;
    GtkWidget *select_roi_toggle;
    GtkWidget *select_line_toggle;
    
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

    // Pré-visualização e interação
    int video_width;
    int video_height;
    int has_preview;
    double zoom_scale; // 1.0 = tamanho para caber
    cv::Mat preview_bgr;

    // ROI em coordenadas do vídeo original
    int has_roi;
    cv::Rect roi_rect;
    // Estado de seleção
    int selecting_roi;
    int selecting_line;
    int is_dragging;
    cv::Point drag_start_orig;
} GUIData;

// Variáveis globais
static GUIConfig current_config;
static GUIData gui_data;

// Forward declaration para função utilizada antes da definição
void update_status(const char *message);

// Helpers de preview e desenho
static void load_preview_from_video(const char* path);
static gboolean on_draw(GtkWidget* widget, cairo_t* cr, gpointer user_data);
static gboolean on_button_press(GtkWidget* widget, GdkEventButton* event, gpointer user_data);
static gboolean on_button_release(GtkWidget* widget, GdkEventButton* event, gpointer user_data);
static gboolean on_motion_notify(GtkWidget* widget, GdkEventMotion* event, gpointer user_data);
static gboolean on_key_press(GtkWidget* widget, GdkEventKey* event, gpointer user_data);
static void queue_redraw();
static void set_selection_mode(int roi_mode, int line_mode);
static gpointer processing_thread_func(gpointer data);
static gboolean ui_update_progress(gpointer data);
static void show_final_report(const CountingStats& stats, const char* output_path);
typedef struct { CountingStats stats; char output_path[256]; } FinishData;
static gboolean on_processing_finished(gpointer user_data);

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
    const char* path = gtk_entry_get_text(GTK_ENTRY(gui_data.input_entry));
    if (path && *path) {
        load_preview_from_video(path);
        queue_redraw();
        update_status("Pré-visualização carregada. Use os botões para selecionar ROI ou Linha. Zoom: + / - / 0");
    }
}

// Callback para botão de seleção de vídeo de saída
void on_output_button_clicked(GtkButton *button, gpointer user_data) {
    select_file(gui_data.output_entry, "Selecionar Vídeo de Saída", GTK_FILE_CHOOSER_ACTION_SAVE);
}

// Função para atualizar a barra de status
void update_status(const char *message) {
    gtk_statusbar_push(GTK_STATUSBAR(gui_data.status_bar), 0, message);
}

static void queue_redraw() {
    if (gui_data.drawing_area) {
        gtk_widget_queue_draw(gui_data.drawing_area);
    }
}

static void set_selection_mode(int roi_mode, int line_mode) {
    gui_data.selecting_roi = roi_mode;
    gui_data.selecting_line = line_mode;
    if (gui_data.select_roi_toggle) gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(gui_data.select_roi_toggle), roi_mode);
    if (gui_data.select_line_toggle) gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(gui_data.select_line_toggle), line_mode);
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
    gtk_widget_set_sensitive(gui_data.start_button, FALSE);
    gtk_widget_set_sensitive(gui_data.start_nodisplay_button, FALSE);
    gtk_widget_set_sensitive(gui_data.stop_button, TRUE);
    gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(gui_data.progress_bar), 0.0);
    update_status("Processando vídeo...");
    video_processor_reset_stop();
    g_timeout_add(200, ui_update_progress, NULL);
    g_thread_new("processing-thread", processing_thread_func, NULL);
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
    
    // Solicitar parada da thread de processamento (limpeza ocorrerá no callback de finalização)
    video_processor_request_stop();
    update_status("Interrompendo processamento...");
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
    if (gui_data.has_roi) {
        fprintf(file, "roi_x=%d\n", gui_data.roi_rect.x);
        fprintf(file, "roi_y=%d\n", gui_data.roi_rect.y);
        fprintf(file, "roi_w=%d\n", gui_data.roi_rect.width);
        fprintf(file, "roi_h=%d\n", gui_data.roi_rect.height);
    }
    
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
            } else if (strcmp(key, "roi_x") == 0) {
                gui_data.roi_rect.x = atoi(value);
                gui_data.has_roi = 1;
            } else if (strcmp(key, "roi_y") == 0) {
                gui_data.roi_rect.y = atoi(value);
                gui_data.has_roi = 1;
            } else if (strcmp(key, "roi_w") == 0) {
                gui_data.roi_rect.width = atoi(value);
                gui_data.has_roi = 1;
            } else if (strcmp(key, "roi_h") == 0) {
                gui_data.roi_rect.height = atoi(value);
                gui_data.has_roi = 1;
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
    gtk_widget_add_events(gui_data.window, GDK_KEY_PRESS_MASK);
    g_signal_connect(gui_data.window, "key-press-event", G_CALLBACK(on_key_press), NULL);
    
    // Layout principal
    GtkWidget *main_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_container_add(GTK_CONTAINER(gui_data.window), main_vbox);
    
    // Frame para configurações
    GtkWidget *config_frame = gtk_frame_new("Configurações");
    gtk_box_pack_start(GTK_BOX(main_vbox), config_frame, FALSE, FALSE, 0);
    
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

    // Controles de seleção
    GtkWidget *selection_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gui_data.select_roi_toggle = gtk_toggle_button_new_with_label("Selecionar ROI");
    gui_data.select_line_toggle = gtk_toggle_button_new_with_label("Selecionar Linha");
    g_signal_connect(gui_data.select_roi_toggle, "toggled", G_CALLBACK(+[] (GtkToggleButton* btn, gpointer){
        gboolean active = gtk_toggle_button_get_active(btn);
        set_selection_mode(active, active ? 0 : gui_data.selecting_line);
        if (active) gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(gui_data.select_line_toggle), FALSE);
    }), NULL);
    g_signal_connect(gui_data.select_line_toggle, "toggled", G_CALLBACK(+[] (GtkToggleButton* btn, gpointer){
        gboolean active = gtk_toggle_button_get_active(btn);
        set_selection_mode(active ? 0 : gui_data.selecting_roi, active);
        if (active) gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(gui_data.select_roi_toggle), FALSE);
    }), NULL);
    gtk_box_pack_start(GTK_BOX(selection_box), gui_data.select_roi_toggle, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(selection_box), gui_data.select_line_toggle, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(main_vbox), selection_box, FALSE, FALSE, 0);

    // Área de pré-visualização
    GtkWidget *preview_frame = gtk_frame_new("Pré-visualização");
    gtk_box_pack_start(GTK_BOX(main_vbox), preview_frame, TRUE, TRUE, 0);
    gui_data.drawing_area = gtk_drawing_area_new();
    gtk_widget_set_size_request(gui_data.drawing_area, 960, 540);
    gtk_container_add(GTK_CONTAINER(preview_frame), gui_data.drawing_area);
    gtk_widget_add_events(gui_data.drawing_area,
        GDK_BUTTON_PRESS_MASK | GDK_POINTER_MOTION_MASK | GDK_BUTTON_RELEASE_MASK | GDK_SCROLL_MASK);
    g_signal_connect(gui_data.drawing_area, "draw", G_CALLBACK(on_draw), NULL);
    g_signal_connect(gui_data.drawing_area, "button-press-event", G_CALLBACK(on_button_press), NULL);
    g_signal_connect(gui_data.drawing_area, "button-release-event", G_CALLBACK(on_button_release), NULL);
    g_signal_connect(gui_data.drawing_area, "motion-notify-event", G_CALLBACK(on_motion_notify), NULL);
    
    // Botões de controle
    GtkWidget *button_box = gtk_button_box_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_button_box_set_layout(GTK_BUTTON_BOX(button_box), GTK_BUTTONBOX_CENTER);
    gtk_box_set_spacing(GTK_BOX(button_box), 10);
    gtk_box_pack_start(GTK_BOX(main_vbox), button_box, FALSE, FALSE, 0);
    
    // Botão de iniciar (com visualização atual)
    gui_data.start_button = gtk_button_new_with_label("Iniciar Processamento");
    g_signal_connect(gui_data.start_button, "clicked", G_CALLBACK(on_start_button_clicked), NULL);
    gtk_container_add(GTK_CONTAINER(button_box), gui_data.start_button);
    
    // Botão de iniciar sem visualização
    gui_data.start_nodisplay_button = gtk_button_new_with_label("Iniciar (sem visualização)");
    g_signal_connect(gui_data.start_nodisplay_button, "clicked", G_CALLBACK(+[] (GtkButton*, gpointer){
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(gui_data.display_check), FALSE);
        on_start_button_clicked(NULL, NULL);
    }), NULL);
    gtk_container_add(GTK_CONTAINER(button_box), gui_data.start_nodisplay_button);
    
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
    
    // Barra de progresso
    gui_data.progress_bar = gtk_progress_bar_new();
    gtk_box_pack_start(GTK_BOX(main_vbox), gui_data.progress_bar, FALSE, FALSE, 4);
    
    // Barra de status
    gui_data.status_bar = gtk_statusbar_new();
    gtk_box_pack_start(GTK_BOX(main_vbox), gui_data.status_bar, FALSE, FALSE, 0);
    update_status("Pronto");
    
    // Inicializar flags
    gui_data.is_processing = 0;
    gui_data.has_preview = 0;
    gui_data.video_width = 0;
    gui_data.video_height = 0;
    gui_data.zoom_scale = 1.0;
    gui_data.has_roi = 0;
    gui_data.roi_rect = cv::Rect(0,0,0,0);
    gui_data.selecting_roi = 0;
    gui_data.selecting_line = 0;
    gui_data.is_dragging = 0;
    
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

// Thread de processamento
static gpointer processing_thread_func(gpointer data) {
    // Executar pipeline
    CountingStats stats = video_processor_run();
    // Preparar dados para finalizar na thread principal
    FinishData* fd = new FinishData();
    fd->stats = stats;
    strncpy(fd->output_path, gui_data.output_path, sizeof(fd->output_path)-1);
    fd->output_path[sizeof(fd->output_path)-1] = '\0';
    g_idle_add_full(G_PRIORITY_DEFAULT, on_processing_finished, fd, NULL);
    return NULL;
}

static gboolean on_processing_finished(gpointer user_data) {
    FinishData* fd = (FinishData*)user_data;
    // Mostrar resultados
    char result_message[256];
    sprintf(result_message, "Resultados: %d subindo, %d descendo, %d total", 
            fd->stats.vehicles_up, fd->stats.vehicles_down, fd->stats.total_vehicles);
    update_status(result_message);
    gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(gui_data.progress_bar), 1.0);
    
    // Limpar recursos
    video_processor_cleanup();
    tracker_cleanup();
    detector_cleanup();
    
    // Restaurar estado
    gui_data.is_processing = 0;
    gtk_widget_set_sensitive(gui_data.start_button, TRUE);
    gtk_widget_set_sensitive(gui_data.start_nodisplay_button, TRUE);
    gtk_widget_set_sensitive(gui_data.stop_button, FALSE);
    
    // Diálogo final: abrir vídeo de saída?
    show_final_report(fd->stats, fd->output_path);
    
    delete fd;
    return FALSE; // run once
}

static gboolean ui_update_progress(gpointer data) {
    if (!gui_data.is_processing) return FALSE; // para o timer
    int cur=0, tot=0;
    if (video_processor_get_progress(&cur, &tot) && tot > 0) {
        double frac = (double)cur / (double)tot;
        gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(gui_data.progress_bar), frac);
        char txt[64];
        snprintf(txt, sizeof(txt), "%d/%d", cur, tot);
        gtk_progress_bar_set_text(GTK_PROGRESS_BAR(gui_data.progress_bar), txt);
        gtk_progress_bar_set_show_text(GTK_PROGRESS_BAR(gui_data.progress_bar), TRUE);
    }
    return TRUE; // continue
}

static void show_final_report(const CountingStats& stats, const char* output_path) {
    GtkWidget* dialog = gtk_message_dialog_new(GTK_WINDOW(gui_data.window), GTK_DIALOG_MODAL,
        GTK_MESSAGE_INFO, GTK_BUTTONS_NONE,
        "Processamento concluído!\nUp: %d | Down: %d | Total: %d\nDeseja abrir o vídeo de saída?",
        stats.vehicles_up, stats.vehicles_down, stats.total_vehicles);
    gtk_dialog_add_buttons(GTK_DIALOG(dialog), "Não", GTK_RESPONSE_NO, "Sim", GTK_RESPONSE_YES, NULL);
    int resp = gtk_dialog_run(GTK_DIALOG(dialog));
    gtk_widget_destroy(dialog);
    if (resp == GTK_RESPONSE_YES) {
        if (output_path && output_path[0]) {
            // Tentar abrir com xdg-open
            char cmd[512];
            snprintf(cmd, sizeof(cmd), "xdg-open '%s'", output_path);
            int rc = system(cmd);
            (void)rc;
        } else {
            GtkWidget* d = gtk_message_dialog_new(GTK_WINDOW(gui_data.window), GTK_DIALOG_MODAL,
                GTK_MESSAGE_WARNING, GTK_BUTTONS_OK,
                "Nenhum caminho de vídeo de saída foi definido.");
            gtk_dialog_run(GTK_DIALOG(d));
            gtk_widget_destroy(d);
        }
    }
}

// ==========================
// Implementações auxiliares
// ==========================

static void load_preview_from_video(const char* path) {
    try {
        cv::VideoCapture cap;
        cap.open(path);
        if (!cap.isOpened()) {
            update_status("Não foi possível abrir o vídeo para pré-visualização");
            gui_data.has_preview = 0;
            return;
        }
        cap.read(gui_data.preview_bgr);
        cap.release();
        if (gui_data.preview_bgr.empty()) {
            update_status("Não foi possível ler frame do vídeo");
            gui_data.has_preview = 0;
            return;
        }
        gui_data.video_width = gui_data.preview_bgr.cols;
        gui_data.video_height = gui_data.preview_bgr.rows;
        gui_data.has_preview = 1;
        gui_data.zoom_scale = 1.0; // reset zoom
    } catch (...) {
        update_status("Falha inesperada ao carregar pré-visualização");
        gui_data.has_preview = 0;
    }
}

static void draw_text(cairo_t* cr, const char* text, double x, double y) {
    cairo_set_source_rgba(cr, 1, 1, 1, 0.9);
    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, 14);
    cairo_move_to(cr, x+1, y+1);
    cairo_set_source_rgba(cr, 0, 0, 0, 0.6);
    cairo_show_text(cr, text);
    cairo_move_to(cr, x, y);
    cairo_set_source_rgba(cr, 1, 1, 1, 0.95);
    cairo_show_text(cr, text);
}

static gboolean on_draw(GtkWidget* widget, cairo_t* cr, gpointer user_data) {
    int alloc_w = gtk_widget_get_allocated_width(widget);
    int alloc_h = gtk_widget_get_allocated_height(widget);

    // Fundo
    cairo_set_source_rgb(cr, 0.1, 0.1, 0.1);
    cairo_paint(cr);

    if (!gui_data.has_preview || gui_data.preview_bgr.empty()) {
        draw_text(cr, "Selecione um vídeo para pré-visualizar.", 20, 30);
        draw_text(cr, "Controles: + aumenta zoom, - diminui, 0 reset | R reset ROI/Linha | S salvar config", 20, 55);
        return FALSE;
    }

    // Converter para RGB
    cv::Mat rgb;
    if (gui_data.preview_bgr.channels() == 3) {
        cv::cvtColor(gui_data.preview_bgr, rgb, cv::COLOR_BGR2RGB);
    } else if (gui_data.preview_bgr.channels() == 4) {
        cv::cvtColor(gui_data.preview_bgr, rgb, cv::COLOR_BGRA2RGBA);
    } else {
        cv::cvtColor(gui_data.preview_bgr, rgb, cv::COLOR_GRAY2RGB);
    }

    double fit_scale = std::min(alloc_w / (double)rgb.cols, alloc_h / (double)rgb.rows);
    if (fit_scale <= 0) fit_scale = 1.0;
    double scale = fit_scale * (gui_data.zoom_scale > 0 ? gui_data.zoom_scale : 1.0);
    int draw_w = (int)std::round(rgb.cols * scale);
    int draw_h = (int)std::round(rgb.rows * scale);

    // Escalar pixbuf
    GdkPixbuf* src = gdk_pixbuf_new_from_data(
        rgb.data, GDK_COLORSPACE_RGB, FALSE, 8, rgb.cols, rgb.rows, (int)rgb.step, NULL, NULL);
    GdkPixbuf* scaled = gdk_pixbuf_scale_simple(src, draw_w, draw_h, GDK_INTERP_BILINEAR);
    g_object_unref(src);

    // Desenhar imagem
    gdk_cairo_set_source_pixbuf(cr, scaled, 0, 0);
    cairo_paint(cr);

    // Overlays: ROI
    if (gui_data.has_roi && gui_data.roi_rect.width > 0 && gui_data.roi_rect.height > 0) {
        double x = gui_data.roi_rect.x * scale;
        double y = gui_data.roi_rect.y * scale;
        double w = gui_data.roi_rect.width * scale;
        double h = gui_data.roi_rect.height * scale;
        // Área semi-transparente
        cairo_set_source_rgba(cr, 0.0, 1.0, 0.0, 0.15);
        cairo_rectangle(cr, x, y, w, h);
        cairo_fill(cr);
        // Borda
        cairo_set_source_rgba(cr, 0.0, 1.0, 0.0, 0.9);
        cairo_set_line_width(cr, 2.0);
        cairo_rectangle(cr, x, y, w, h);
        cairo_stroke(cr);
    }

    // Overlays: Linha de contagem
    if (gui_data.counting_line > 0) {
        double ly = gui_data.counting_line * scale;
        cairo_set_source_rgba(cr, 0.2, 0.6, 1.0, 0.9);
        cairo_set_line_width(cr, 2.0);
        cairo_move_to(cr, 0, ly);
        cairo_line_to(cr, draw_w, ly);
        cairo_stroke(cr);
    }

    // Infos
    char info[256];
    snprintf(info, sizeof(info), "Resolução: %dx%d  |  Zoom: %.2fx",
             gui_data.video_width, gui_data.video_height, gui_data.zoom_scale);
    draw_text(cr, info, 10, 20);
    if (gui_data.has_roi) {
        snprintf(info, sizeof(info), "ROI: x=%d y=%d w=%d h=%d",
                 gui_data.roi_rect.x, gui_data.roi_rect.y, gui_data.roi_rect.width, gui_data.roi_rect.height);
        draw_text(cr, info, 10, 40);
    }
    snprintf(info, sizeof(info), "Linha Y: %d", gui_data.counting_line);
    draw_text(cr, info, 10, 60);

    g_object_unref(scaled);
    return FALSE;
}

static cv::Point map_display_to_original(double x, double y, GtkWidget* widget) {
    int alloc_w = gtk_widget_get_allocated_width(widget);
    int alloc_h = gtk_widget_get_allocated_height(widget);
    double fit_scale = std::min(alloc_w / (double)gui_data.video_width, alloc_h / (double)gui_data.video_height);
    if (fit_scale <= 0) fit_scale = 1.0;
    double scale = fit_scale * (gui_data.zoom_scale > 0 ? gui_data.zoom_scale : 1.0);
    int ox = (int)std::round(x / scale);
    int oy = (int)std::round(y / scale);
    // Clampar
    ox = std::max(0, std::min(ox, gui_data.video_width - 1));
    oy = std::max(0, std::min(oy, gui_data.video_height - 1));
    return cv::Point(ox, oy);
}

static gboolean on_button_press(GtkWidget* widget, GdkEventButton* event, gpointer user_data) {
    if (!gui_data.has_preview) return FALSE;
    if (event->button == 1) {
        if (gui_data.selecting_roi) {
            gui_data.is_dragging = 1;
            gui_data.drag_start_orig = map_display_to_original(event->x, event->y, widget);
            gui_data.roi_rect = cv::Rect(gui_data.drag_start_orig.x, gui_data.drag_start_orig.y, 0, 0);
            gui_data.has_roi = 1;
            queue_redraw();
        } else if (gui_data.selecting_line) {
            cv::Point p = map_display_to_original(event->x, event->y, widget);
            gui_data.counting_line = p.y;
            gtk_spin_button_set_value(GTK_SPIN_BUTTON(gui_data.line_spin), gui_data.counting_line);
            queue_redraw();
        }
    }
    return TRUE;
}

static gboolean on_button_release(GtkWidget* widget, GdkEventButton* event, gpointer user_data) {
    if (gui_data.is_dragging && event->button == 1) {
        gui_data.is_dragging = 0;
        queue_redraw();
    }
    return TRUE;
}

static gboolean on_motion_notify(GtkWidget* widget, GdkEventMotion* event, gpointer user_data) {
    if (gui_data.is_dragging && gui_data.selecting_roi) {
        cv::Point p = map_display_to_original(event->x, event->y, widget);
        int x0 = std::min(gui_data.drag_start_orig.x, p.x);
        int y0 = std::min(gui_data.drag_start_orig.y, p.y);
        int x1 = std::max(gui_data.drag_start_orig.x, p.x);
        int y1 = std::max(gui_data.drag_start_orig.y, p.y);
        gui_data.roi_rect = cv::Rect(x0, y0, x1 - x0, y1 - y0);
        gui_data.has_roi = (gui_data.roi_rect.width > 0 && gui_data.roi_rect.height > 0);
        queue_redraw();
    }
    return TRUE;
}

static gboolean on_key_press(GtkWidget* widget, GdkEventKey* event, gpointer user_data) {
    switch (event->keyval) {
        case GDK_KEY_plus:
        case GDK_KEY_KP_Add:
            gui_data.zoom_scale = std::min(4.0, gui_data.zoom_scale + 0.25);
            queue_redraw();
            break;
        case GDK_KEY_minus:
        case GDK_KEY_KP_Subtract:
            gui_data.zoom_scale = std::max(0.25, gui_data.zoom_scale - 0.25);
            queue_redraw();
            break;
        case GDK_KEY_0:
        case GDK_KEY_KP_0:
            gui_data.zoom_scale = 1.0;
            queue_redraw();
            break;
        case GDK_KEY_r:
        case GDK_KEY_R:
            gui_data.has_roi = 0;
            gui_data.roi_rect = cv::Rect(0,0,0,0);
            gui_data.counting_line = 0;
            gtk_spin_button_set_value(GTK_SPIN_BUTTON(gui_data.line_spin), gui_data.counting_line);
            queue_redraw();
            break;
        case GDK_KEY_s:
        case GDK_KEY_S:
            // salvar usando último caminho se houver ou pedir
            if (current_config.config_file_path[0]) {
                if (gui_save_config(current_config.config_file_path)) {
                    update_status("Configuração salva com sucesso");
                } else {
                    update_status("Erro ao salvar configuração");
                }
            } else {
                on_save_config_button_clicked(NULL, NULL);
            }
            break;
        default:
            break;
    }
    return FALSE;
}