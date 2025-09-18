#!/usr/bin/env python3
"""
🎮 Interface Gráfica Interativa - Vehicle Detection Counter
==========================================================

Interface drag & drop para configurar:
- ✅ Área de interesse (ROI) por clique e arraste
- ✅ Linha de contagem interativa  
- ✅ Múltiplas áreas de detecção
- ✅ Preview em tempo real
- ✅ Configurações visuais

Controles:
- Clique e arraste: Criar ROI retangular
- Ctrl + clique: Adicionar pontos para ROI poligonal
- Shift + clique: Definir linha de contagem
- 'R': Resetar seleções
- 'S': Salvar configuração
- 'Q': Sair
"""

import cv2
import numpy as np
import argparse
import configparser
import json
from pathlib import Path
import os

class InteractiveConfigurator:
    def __init__(self, video_path, config_path="config.cfg"):
        self.video_path = video_path
        self.config_path = config_path
        
        # Estados da interface
        self.drawing = False
        self.mode = 'roi'  # 'roi', 'line', 'polygon'
        self.current_roi = []
        self.roi_areas = []
        self.counting_line = []
        self.polygon_points = []
        
        # Cores para visualização
        self.colors = {
            'roi': (0, 255, 0),      # Verde
            'line': (0, 0, 255),     # Vermelho
            'polygon': (255, 255, 0), # Ciano
            'text': (255, 255, 255)   # Branco
        }
        
        # Configurações
        self.config = configparser.ConfigParser()
        self.load_config()
        
        # Variáveis do vídeo
        self.cap = None
        self.frame = None
        self.original_frame = None
        self.video_width = 0
        self.video_height = 0
        self.display_width = 1024
        self.display_height = 768
        
        # Interface
        self.window_name = "🎮 Configurador Interativo - Vehicle Detection"
        
        print("🎮 CONFIGURADOR INTERATIVO CARREGADO!")
        print("=" * 60)
        print("🖱️  CONTROLES:")
        print("   • Clique e arraste: ROI retangular")
        print("   • Ctrl + clique: ROI poligonal")
        print("   • Shift + clique: Linha de contagem")
        print("   • 'R': Resetar seleções")
        print("   • 'S': Salvar configuração")
        print("   • 'Q': Sair")
        print("=" * 60)

    def load_config(self):
        """Carrega configuração existente"""
        if Path(self.config_path).exists():
            try:
                self.config.read(self.config_path)
                print(f"✅ Configuração carregada: {self.config_path}")
            except Exception as e:
                print(f"⚠️ Erro ao carregar config: {e}")
                self.create_default_config()
        else:
            self.create_default_config()

    def create_default_config(self):
        """Cria configuração padrão"""
        default_config = """# Configuração Vehicle Detection Counter

[video]
input_path = ../videos/video_1.mp4
output_path = resultado_interativo.mp4
skip_frames = 1
resize_width = 1280
resize_height = 720

[model]
model_path = models/yolo11n.pt
confidence_threshold = 0.5
device = auto

[detection]
vehicle_classes = 2, 3, 5, 6, 7, 8

[roi]
enabled = true
coordinates = 
areas = 

[counting_line]
enabled = true
start_point = 0, 360
end_point = 1280, 360
thickness = 3

[output]
save_video = true
save_report = true

[performance]
use_multithreading = true
gpu_acceleration = true
"""
        with open(self.config_path, 'w') as f:
            f.write(default_config)
        self.config.read(self.config_path)

    def load_video(self):
        """Carrega o vídeo para configuração"""
        self.cap = cv2.VideoCapture(self.video_path)
        
        if not self.cap.isOpened():
            print(f"❌ Erro ao abrir vídeo: {self.video_path}")
            return False
        
        # Obter informações do vídeo
        self.video_width = int(self.cap.get(cv2.CAP_PROP_FRAME_WIDTH))
        self.video_height = int(self.cap.get(cv2.CAP_PROP_FRAME_HEIGHT))
        
        # Calcular tamanho de display mantendo aspect ratio
        aspect_ratio = self.video_width / self.video_height
        if aspect_ratio > (self.display_width / self.display_height):
            self.display_width = 1024
            self.display_height = int(1024 / aspect_ratio)
        else:
            self.display_height = 768
            self.display_width = int(768 * aspect_ratio)
        
        # Ler primeiro frame
        ret, frame = self.cap.read()
        if ret:
            self.original_frame = frame.copy()
            self.frame = cv2.resize(frame, (self.display_width, self.display_height))
            print(f"✅ Vídeo carregado: {self.video_width}x{self.video_height}")
            print(f"📺 Display: {self.display_width}x{self.display_height}")
            return True
        
        return False

    def scale_coords_to_original(self, x, y):
        """Converte coordenadas da tela para coordenadas originais do vídeo"""
        orig_x = int(x * self.video_width / self.display_width)
        orig_y = int(y * self.video_height / self.display_height)
        return orig_x, orig_y

    def scale_coords_to_display(self, x, y):
        """Converte coordenadas originais para coordenadas da tela"""
        disp_x = int(x * self.display_width / self.video_width)
        disp_y = int(y * self.display_height / self.video_height)
        return disp_x, disp_y

    def mouse_callback(self, event, x, y, flags, param):
        """Callback para eventos do mouse"""
        
        # Modo ROI retangular (clique e arraste)
        if self.mode == 'roi':
            if event == cv2.EVENT_LBUTTONDOWN:
                self.drawing = True
                self.current_roi = [x, y, x, y]
            
            elif event == cv2.EVENT_MOUSEMOVE and self.drawing:
                self.current_roi[2] = x
                self.current_roi[3] = y
                self.update_display()
            
            elif event == cv2.EVENT_LBUTTONUP:
                self.drawing = False
                self.current_roi[2] = x
                self.current_roi[3] = y
                
                # Validar ROI mínimo
                if abs(self.current_roi[2] - self.current_roi[0]) > 20 and \
                   abs(self.current_roi[3] - self.current_roi[1]) > 20:
                    self.roi_areas.append(self.current_roi.copy())
                    print(f"✅ ROI adicionado: {self.current_roi}")
                
                self.current_roi = []
                self.update_display()
        
        # Modo polígono (Ctrl + clique)
        elif self.mode == 'polygon' or (flags & cv2.EVENT_FLAG_CTRLKEY):
            if event == cv2.EVENT_LBUTTONDOWN:
                self.polygon_points.append([x, y])
                print(f"📍 Ponto adicionado: ({x}, {y})")
                self.update_display()
                
                # Fechar polígono com duplo clique
                if len(self.polygon_points) > 2:
                    last_point = self.polygon_points[-1]
                    first_point = self.polygon_points[0]
                    if abs(last_point[0] - first_point[0]) < 20 and \
                       abs(last_point[1] - first_point[1]) < 20:
                        self.roi_areas.append(self.polygon_points[:-1])  # Remove último ponto duplicado
                        print(f"✅ Polígono fechado: {len(self.polygon_points)-1} pontos")
                        self.polygon_points = []
                        self.update_display()
        
        # Modo linha de contagem (Shift + clique)
        elif self.mode == 'line' or (flags & cv2.EVENT_FLAG_SHIFTKEY):
            if event == cv2.EVENT_LBUTTONDOWN:
                if len(self.counting_line) == 0:
                    self.counting_line = [x, y, x, y]
                    print(f"📏 Início da linha: ({x}, {y})")
                elif len(self.counting_line) == 4:
                    self.counting_line = [self.counting_line[0], self.counting_line[1], x, y]
                    print(f"📏 Linha completa: {self.counting_line}")
                    self.update_display()
            
            elif event == cv2.EVENT_MOUSEMOVE and len(self.counting_line) == 4:
                if self.counting_line[2] == self.counting_line[0]:  # Ainda não finalizou
                    self.counting_line[2] = x
                    self.counting_line[3] = y
                    self.update_display()

    def update_display(self):
        """Atualiza a exibição com as seleções atuais"""
        display_frame = self.frame.copy()
        
        # Desenhar ROIs existentes
        for i, roi in enumerate(self.roi_areas):
            if len(roi) == 4:  # ROI retangular
                cv2.rectangle(display_frame, (roi[0], roi[1]), (roi[2], roi[3]), 
                             self.colors['roi'], 2)
                cv2.putText(display_frame, f"ROI {i+1}", (roi[0], roi[1]-10),
                           cv2.FONT_HERSHEY_SIMPLEX, 0.7, self.colors['text'], 2)
            elif len(roi) > 4:  # ROI poligonal
                points = np.array(roi, np.int32)
                cv2.polylines(display_frame, [points], True, self.colors['polygon'], 2)
                cv2.putText(display_frame, f"Polígono {i+1}", (roi[0][0], roi[0][1]-10),
                           cv2.FONT_HERSHEY_SIMPLEX, 0.7, self.colors['text'], 2)
        
        # Desenhar ROI atual sendo criado
        if self.current_roi and len(self.current_roi) == 4:
            cv2.rectangle(display_frame, (self.current_roi[0], self.current_roi[1]), 
                         (self.current_roi[2], self.current_roi[3]), 
                         self.colors['roi'], 2)
        
        # Desenhar pontos do polígono em progresso
        for i, point in enumerate(self.polygon_points):
            cv2.circle(display_frame, (point[0], point[1]), 5, self.colors['polygon'], -1)
            cv2.putText(display_frame, str(i+1), (point[0]+10, point[1]-10),
                       cv2.FONT_HERSHEY_SIMPLEX, 0.5, self.colors['text'], 1)
            
            # Conectar pontos
            if i > 0:
                cv2.line(display_frame, (self.polygon_points[i-1][0], self.polygon_points[i-1][1]),
                        (point[0], point[1]), self.colors['polygon'], 2)
        
        # Desenhar linha de contagem
        if self.counting_line and len(self.counting_line) == 4:
            cv2.line(display_frame, (self.counting_line[0], self.counting_line[1]),
                    (self.counting_line[2], self.counting_line[3]), 
                    self.colors['line'], 3)
            # Setas nas extremidades
            cv2.arrowedLine(display_frame, (self.counting_line[0], self.counting_line[1]),
                           (self.counting_line[2], self.counting_line[3]), 
                           self.colors['line'], 3, tipLength=0.1)
            cv2.putText(display_frame, "Linha de Contagem", 
                       (self.counting_line[0], self.counting_line[1]-10),
                       cv2.FONT_HERSHEY_SIMPLEX, 0.7, self.colors['text'], 2)
        
        # Informações de modo
        mode_text = "MODO: "
        if self.mode == 'roi':
            mode_text += "ROI Retangular (clique e arraste)"
        elif self.mode == 'polygon':
            mode_text += "ROI Poligonal (Ctrl + clique)"
        elif self.mode == 'line':
            mode_text += "Linha de Contagem (Shift + clique)"
        
        cv2.putText(display_frame, mode_text, (10, 30),
                   cv2.FONT_HERSHEY_SIMPLEX, 0.6, self.colors['text'], 2)
        
        # Instruções
        instructions = [
            "R: Resetar | S: Salvar | Q: Sair",
            f"ROIs: {len(self.roi_areas)} | Linha: {'✓' if self.counting_line else '✗'}"
        ]
        
        for i, instruction in enumerate(instructions):
            cv2.putText(display_frame, instruction, (10, display_frame.shape[0] - 40 + i*20),
                       cv2.FONT_HERSHEY_SIMPLEX, 0.5, self.colors['text'], 1)
        
        cv2.imshow(self.window_name, display_frame)

    def save_configuration(self):
        """Salva a configuração atual"""
        print("\n💾 SALVANDO CONFIGURAÇÃO...")
        
        # Converter ROIs para coordenadas originais
        roi_list = []
        for roi in self.roi_areas:
            if len(roi) == 4:  # Retangular
                x1, y1 = self.scale_coords_to_original(roi[0], roi[1])
                x2, y2 = self.scale_coords_to_original(roi[2], roi[3])
                roi_list.append(f"{x1},{y1},{x2},{y2}")
            else:  # Poligonal
                points = []
                for point in roi:
                    orig_x, orig_y = self.scale_coords_to_original(point[0], point[1])
                    points.append(f"{orig_x},{orig_y}")
                roi_list.append("|".join(points))
        
        # Atualizar seção ROI
        if not self.config.has_section('roi'):
            self.config.add_section('roi')
        
        self.config.set('roi', 'enabled', 'true' if roi_list else 'false')
        self.config.set('roi', 'areas', ";".join(roi_list))
        
        # Converter linha de contagem para coordenadas originais
        if self.counting_line and len(self.counting_line) == 4:
            x1, y1 = self.scale_coords_to_original(self.counting_line[0], self.counting_line[1])
            x2, y2 = self.scale_coords_to_original(self.counting_line[2], self.counting_line[3])
            
            if not self.config.has_section('counting_line'):
                self.config.add_section('counting_line')
            
            self.config.set('counting_line', 'enabled', 'true')
            self.config.set('counting_line', 'start_point', f"{x1}, {y1}")
            self.config.set('counting_line', 'end_point', f"{x2}, {y2}")
            self.config.set('counting_line', 'thickness', '3')
        
        # Salvar arquivo
        with open(self.config_path, 'w') as f:
            self.config.write(f)
        
        print(f"✅ Configuração salva: {self.config_path}")
        print(f"📊 ROIs configurados: {len(roi_list)}")
        print(f"📏 Linha de contagem: {'✓' if self.counting_line else '✗'}")
        
        # Mostrar resumo
        print("\n📋 RESUMO DA CONFIGURAÇÃO:")
        for i, roi in enumerate(roi_list):
            print(f"   ROI {i+1}: {roi}")
        if self.counting_line:
            print(f"   Linha: ({x1},{y1}) → ({x2},{y2})")

    def reset_selections(self):
        """Reseta todas as seleções"""
        self.roi_areas = []
        self.counting_line = []
        self.polygon_points = []
        self.current_roi = []
        print("🔄 Seleções resetadas")
        self.update_display()

    def run(self):
        """Executa a interface interativa"""
        if not self.load_video():
            print("❌ Erro ao carregar vídeo")
            return False
        
        try:
            cv2.namedWindow(self.window_name, cv2.WINDOW_NORMAL)
            cv2.resizeWindow(self.window_name, self.display_width, self.display_height)
            cv2.setMouseCallback(self.window_name, self.mouse_callback)
            
            self.update_display()
            
            print("\n🎮 Interface ativa! Use os controles para configurar...")
            
            while True:
                key = cv2.waitKey(1) & 0xFF
                
                if key == ord('q') or key == ord('Q'):
                    print("👋 Saindo...")
                    break
                elif key == ord('s') or key == ord('S'):
                    self.save_configuration()
                elif key == ord('r') or key == ord('R'):
                    self.reset_selections()
                elif key == ord('1'):
                    self.mode = 'roi'
                    print("🔄 Modo: ROI Retangular")
                elif key == ord('2'):
                    self.mode = 'polygon'
                    print("🔄 Modo: ROI Poligonal")
                elif key == ord('3'):
                    self.mode = 'line'
                    print("🔄 Modo: Linha de Contagem")
                elif key == 27:  # ESC
                    break
            
            cv2.destroyAllWindows()
            if self.cap:
                self.cap.release()
            
            return True
            
        except cv2.error as e:
            print(f"❌ Erro OpenCV: {e}")
            print("💡 Tente instalar: sudo apt-get install libgtk2.0-dev")
            return False

def main():
    parser = argparse.ArgumentParser(description='🎮 Interface Gráfica Interativa')
    parser.add_argument('--video', type=str, default='../videos/video_1.mp4',
                       help='Caminho do vídeo')
    parser.add_argument('--config', type=str, default='config.cfg',
                       help='Arquivo de configuração')
    
    args = parser.parse_args()
    
    print("🎮 CONFIGURADOR INTERATIVO COM DRAG & DROP")
    print("=" * 70)
    
    if not os.path.exists(args.video):
        print(f"❌ Vídeo não encontrado: {args.video}")
        print("💡 Verifique o caminho ou use --video para especificar")
        return
    
    configurator = InteractiveConfigurator(args.video, args.config)
    success = configurator.run()
    
    if success:
        print("\n🎉 Configuração concluída!")
        print("🚀 Execute agora:")
        print(f"   python ultrafast_detector.py --config {args.config}")
    else:
        print("\n💡 Use o configurador CLI como alternativa:")
        print(f"   python simple_configure.py --interactive")

if __name__ == "__main__":
    main()