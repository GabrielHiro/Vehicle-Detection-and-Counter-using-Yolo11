# Makefile para o Detector e Contador de Veículos em C++

# Compilador e flags
CC = g++
CFLAGS = -Wall -Wextra -O3 -g -std=c++11
LDFLAGS = 

# Diretórios
SRC_DIR = src
INCLUDE_DIR = include
BUILD_DIR = build
BIN_DIR = bin

# Bibliotecas
PKG_CONFIG = pkg-config
# Usar flags específicas para OpenCV C++ API
OPENCV_CFLAGS = `pkg-config --cflags opencv4`
OPENCV_LIBS = `pkg-config --libs opencv4`
GTK_LIBS = `pkg-config --cflags --libs gtk+-3.0`

# Arquivos fonte
BACKEND_SOURCES = $(SRC_DIR)/detector.cpp $(SRC_DIR)/tracker.cpp $(SRC_DIR)/video_processor.cpp
CLI_SOURCES = $(SRC_DIR)/main.cpp
GUI_SOURCES = $(SRC_DIR)/gui.cpp $(SRC_DIR)/gui_main.cpp

# Objetos
BACKEND_OBJECTS = $(BACKEND_SOURCES:$(SRC_DIR)/%.cpp=$(BUILD_DIR)/%.o)
CLI_OBJECTS = $(CLI_SOURCES:$(SRC_DIR)/%.cpp=$(BUILD_DIR)/%.o)
GUI_OBJECTS = $(GUI_SOURCES:$(SRC_DIR)/%.cpp=$(BUILD_DIR)/%.o)

# Executáveis
CLI_TARGET = $(BIN_DIR)/vehicle_detector
GUI_TARGET = $(BIN_DIR)/vehicle_detector_gui

# Alvos principais
all: directories $(CLI_TARGET) $(GUI_TARGET)

# Criar diretórios necessários
directories:
	mkdir -p $(BUILD_DIR)
	mkdir -p $(BIN_DIR)

# Compilar backend
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.cpp
	$(CC) $(CFLAGS) $(OPENCV_CFLAGS) `pkg-config --cflags gtk+-3.0` -I$(INCLUDE_DIR) -c $< -o $@

# Compilar CLI
$(CLI_TARGET): $(BACKEND_OBJECTS) $(CLI_OBJECTS)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS) $(OPENCV_LIBS)

# Compilar GUI
$(GUI_TARGET): $(BACKEND_OBJECTS) $(GUI_OBJECTS)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS) $(OPENCV_LIBS) $(GTK_LIBS)

# Limpar arquivos gerados
clean:
	rm -rf $(BUILD_DIR)/*.o $(CLI_TARGET) $(GUI_TARGET)

# Instalar
install: all
	install -d $(DESTDIR)/usr/local/bin
	install -m 755 $(CLI_TARGET) $(DESTDIR)/usr/local/bin
	install -m 755 $(GUI_TARGET) $(DESTDIR)/usr/local/bin

# Desinstalar
uninstall:
	rm -f $(DESTDIR)/usr/local/bin/vehicle_detector
	rm -f $(DESTDIR)/usr/local/bin/vehicle_detector_gui

# Regras especiais
.PHONY: all clean install uninstall directories