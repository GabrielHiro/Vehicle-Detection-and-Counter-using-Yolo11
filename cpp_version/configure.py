#!/usr/bin/env python3
"""
Configurador Visual Interativo
Permite configurar ROI, linha de contagem e outras opções visualmente
"""

import cv2
import numpy as np
import json
import configparser
from pathlib import Path
import argparse

class VisualConfigurator:
    def __init__(self, video_path, config_path="config.cfg"):
        self.video_path = video_path
        self.config_path = config_path
        self.cap = None
        self.frame = None
        self.original_frame = None
        
        # Estado da configuração
        self.roi_points = []
        self.counting_line = {"start": None, "end": None}
        self.current_mode = "roi"  # "roi", "line", "done"
        self.config = configparser.ConfigParser()
        
        # Cores
        self.colors = {
            'roi': (0, 255, 255),      # Amarelo
            'line': (0, 0, 255),       # Vermelho
            'point': (255, 0, 0),      # Azul
            'text': (255, 255, 255)    # Branco
        }
        
        self.load_config()
        
    def load_config(self):
        """Carrega configuração existente"""
        if Path(self.config_path).exists():
            try:
                self.config.read(self.config_path)
                print(f"✅ Configuração carregada: {self.config_path}")
            except configparser.ParsingError as e:
                print(f"❌ Erro ao carregar configuração: {e}")
                print("🔧 Criando configuração corrigida...")
                self.create_default_config()
        else:
            print(f"⚠️ Criando nova configuração: {self.config_path}")
            self.create_default_config()
    
    def parse_color(self, color_str):
        """Converte string de cor para lista [B, G, R]"""
        try:
            if ',' in color_str:
                return [int(x.strip()) for x in color_str.split(',')]
            else:
                return [0, 255, 0]  # Verde padrão
        except:
            return [0, 255, 0]  # Verde padrão em caso de erro
    
    def create_default_config(self):
        """Cria configuração padrão válida"""
        default_config = """# Configuração do Vehicle Detection Counter

[video]
input_path = ../videos/video_1.mp4
output_path = output_result.mp4
skip_frames = 1
resize_width = 1280
resize_height = 720

[model]
model_path = models/yolo11n.pt
confidence_threshold = 0.5
nms_threshold = 0.4
device = auto

[detection]
vehicle_classes = 2, 3, 5, 6, 7, 8
class_names = car, motorcycle, airplane, bus, train, truck

[roi]
enabled = true
coordinates = 
mode = interactive

[counting_line]
enabled = true
start_point = 0, 400
end_point = 1920, 400
thickness = 3
color = 0, 0, 255

[tracking]
enabled = true
max_disappeared = 30
max_distance = 100
min_hits = 3

[display]
show_preview = true
preview_width = 1024
preview_height = 768
show_fps = true
show_count = true
show_roi = true
show_tracks = true
font_scale = 1.0
line_thickness = 2

[colors]
detection_box = 0, 255, 0
roi_area = 255, 255, 0
counting_line = 0, 0, 255
text_color = 255, 255, 255
track_colors = 0,255,0|255,0,0|0,255,255|255,0,255|255,255,0

[output]
save_video = true
save_report = true
report_format = json
report_path = detection_report.json
save_detections = true
save_tracks = true

[performance]
use_multithreading = true
batch_size = 1
memory_limit_mb = 2048
gpu_acceleration = true

[advanced]
debug_mode = false
verbose_logging = false
save_debug_frames = false
frame_buffer_size = 10
"""
        with open(self.config_path, 'w') as f:
            f.write(default_config)
        
        # Recarregar configuração
        self.config.read(self.config_path)
        print(f"✅ Configuração padrão criada: {self.config_path}")
    
    def save_config(self):
        """Salva configuração atual"""
        # Atualizar ROI
        if not self.config.has_section('roi'):
            self.config.add_section('roi')
        
        self.config.set('roi', 'coordinates', str(self.roi_points))
        self.config.set('roi', 'enabled', 'true' if self.roi_points else 'false')
        
        # Atualizar linha de contagem
        if not self.config.has_section('counting_line'):
            self.config.add_section('counting_line')
        
        if self.counting_line["start"] and self.counting_line["end"]:
            self.config.set('counting_line', 'start_point', str(list(self.counting_line["start"])))
            self.config.set('counting_line', 'end_point', str(list(self.counting_line["end"])))
            self.config.set('counting_line', 'enabled', 'true')
        
        # Salvar arquivo
        with open(self.config_path, 'w') as f:
            self.config.write(f)
        
        print(f"✅ Configuração salva: {self.config_path}")
    
    def mouse_callback(self, event, x, y, flags, param):
        """Callback do mouse para interação"""
        if event == cv2.EVENT_LBUTTONDOWN:
            if self.current_mode == "roi":
                self.roi_points.append([x, y])
                print(f"ROI ponto {len(self.roi_points)}: ({x}, {y})")
                
            elif self.current_mode == "line":
                if self.counting_line["start"] is None:
                    self.counting_line["start"] = (x, y)
                    print(f"Linha de contagem início: ({x}, {y})")
                elif self.counting_line["end"] is None:
                    self.counting_line["end"] = (x, y)
                    print(f"Linha de contagem fim: ({x}, {y})")
                    self.current_mode = "done"
    
    def draw_overlay(self, frame):
        """Desenha overlays na imagem"""
        overlay = frame.copy()
        
        # Desenhar ROI
        if len(self.roi_points) > 0:
            # Desenhar pontos
            for i, point in enumerate(self.roi_points):
                cv2.circle(overlay, tuple(point), 8, self.colors['point'], -1)
                cv2.putText(overlay, str(i+1), (point[0]+10, point[1]), 
                           cv2.FONT_HERSHEY_SIMPLEX, 0.7, self.colors['text'], 2)
            
            # Desenhar linhas conectando pontos
            if len(self.roi_points) > 1:
                pts = np.array(self.roi_points, np.int32)
                cv2.polylines(overlay, [pts], False, self.colors['roi'], 3)
                
                # Se temos 3+ pontos, mostrar área preenchida
                if len(self.roi_points) >= 3:
                    cv2.fillPoly(overlay, [pts], self.colors['roi'])
                    frame = cv2.addWeighted(frame, 0.7, overlay, 0.3, 0)
        
        # Desenhar linha de contagem
        if self.counting_line["start"]:
            cv2.circle(frame, self.counting_line["start"], 8, self.colors['line'], -1)
            
        if self.counting_line["start"] and self.counting_line["end"]:
            cv2.line(frame, self.counting_line["start"], self.counting_line["end"], 
                    self.colors['line'], 4)
        
        # Instruções
        instructions = []
        if self.current_mode == "roi":
            instructions = [
                "CONFIGURAÇÃO DE ROI",
                "• Clique para adicionar pontos do polígono",
                "• Pressione SPACE para finalizar ROI",
                "• Pressione R para reiniciar ROI",
            ]
        elif self.current_mode == "line":
            instructions = [
                "CONFIGURAÇÃO DE LINHA DE CONTAGEM",
                "• Clique no ponto inicial da linha",
                "• Clique no ponto final da linha",
            ]
        elif self.current_mode == "done":
            instructions = [
                "CONFIGURAÇÃO CONCLUÍDA",
                "• Pressione S para salvar",
                "• Pressione ESC para sair",
            ]
        
        # Desenhar instruções
        y_offset = 30
        for instruction in instructions:
            cv2.putText(frame, instruction, (10, y_offset), 
                       cv2.FONT_HERSHEY_SIMPLEX, 0.7, self.colors['text'], 2)
            y_offset += 30
        
        # Status atual
        status = f"Modo: {self.current_mode.upper()} | ROI: {len(self.roi_points)} pontos"
        cv2.putText(frame, status, (10, frame.shape[0] - 20), 
                   cv2.FONT_HERSHEY_SIMPLEX, 0.6, self.colors['text'], 2)
        
        return frame
    
    def run(self):
        """Executa o configurador visual"""
        # Abrir vídeo
        self.cap = cv2.VideoCapture(self.video_path)
        if not self.cap.isOpened():
            print(f"❌ Erro ao abrir vídeo: {self.video_path}")
            return False
        
        # Pegar primeiro frame
        ret, self.original_frame = self.cap.read()
        if not ret:
            print(f"❌ Erro ao ler frame do vídeo")
            return False
        
        # Redimensionar se muito grande
        height, width = self.original_frame.shape[:2]
        if width > 1600:
            scale = 1600 / width
            new_width = int(width * scale)
            new_height = int(height * scale)
            self.original_frame = cv2.resize(self.original_frame, (new_width, new_height))
        
        print(f"📹 Vídeo carregado: {width}x{height}")
        print(f"🎮 Iniciando configurador visual...")
        
        # Configurar janela
        window_name = "Vehicle Detection - Configurador Visual"
        cv2.namedWindow(window_name, cv2.WINDOW_AUTOSIZE)
        cv2.setMouseCallback(window_name, self.mouse_callback)
        
        print("\n🎯 INSTRUÇÕES:")
        print("1. Configure a Região de Interesse (ROI) clicando nos pontos")
        print("2. Pressione SPACE para finalizar ROI e configurar linha de contagem")
        print("3. Clique nos pontos inicial e final da linha de contagem")
        print("4. Pressione S para salvar configuração")
        print("5. Pressione ESC para sair")
        
        while True:
            self.frame = self.original_frame.copy()
            self.frame = self.draw_overlay(self.frame)
            
            cv2.imshow(window_name, self.frame)
            
            key = cv2.waitKey(1) & 0xFF
            
            if key == ord(' '):  # SPACE
                if self.current_mode == "roi" and len(self.roi_points) >= 3:
                    self.current_mode = "line"
                    print("✅ ROI configurado! Agora configure a linha de contagem.")
                elif self.current_mode == "roi":
                    print("⚠️ Adicione pelo menos 3 pontos para o ROI")
            
            elif key == ord('r'):  # R - Reset ROI
                self.roi_points = []
                print("🔄 ROI resetado")
            
            elif key == ord('s'):  # S - Save
                if self.current_mode == "done":
                    self.save_config()
                    print("✅ Configuração salva com sucesso!")
                    break
                else:
                    print("⚠️ Complete a configuração antes de salvar")
            
            elif key == 27:  # ESC
                print("❌ Configuração cancelada")
                break
        
        self.cap.release()
        cv2.destroyAllWindows()
        return True

def main():
    parser = argparse.ArgumentParser(description='Configurador Visual do Vehicle Detection')
    parser.add_argument('--video', required=True, help='Caminho do vídeo para configuração')
    parser.add_argument('--config', default='config.cfg', help='Arquivo de configuração')
    
    args = parser.parse_args()
    
    if not Path(args.video).exists():
        print(f"❌ Vídeo não encontrado: {args.video}")
        return
    
    configurator = VisualConfigurator(args.video, args.config)
    configurator.run()

if __name__ == "__main__":
    main()