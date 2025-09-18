#!/usr/bin/env python3
"""
Vehicle Detection Counter com Sistema de Configuração
Usa config.cfg para todas as configurações
"""

import cv2
import numpy as np
import json
import configparser
import time
import argparse
from pathlib import Path
from ultralytics import YOLO
import ast

class ConfigurableDetector:
    def __init__(self, config_path="config.cfg"):
        self.config_path = config_path
        self.config = configparser.ConfigParser()
        self.model = None
        self.roi_mask = None
        self.vehicle_count = 0
        self.frame_count = 0
        self.detections_log = []
        
        self.load_config()
        self.setup_model()
    
    def load_config(self):
        """Carrega configuração do arquivo"""
        if not Path(self.config_path).exists():
            print(f"❌ Arquivo de configuração não encontrado: {self.config_path}")
            print("💡 Execute: python configure.py --video seu_video.mp4")
            exit(1)
        
        self.config.read(self.config_path)
        print(f"✅ Configuração carregada: {self.config_path}")
        
        # Validar seções essenciais
        required_sections = ['video', 'model', 'detection']
        for section in required_sections:
            if not self.config.has_section(section):
                print(f"❌ Seção obrigatória não encontrada: [{section}]")
                exit(1)
    
    def get_config_value(self, section, key, fallback=None, value_type=str):
        """Obtém valor da configuração com tipo específico"""
        try:
            if value_type == bool:
                return self.config.getboolean(section, key)
            elif value_type == int:
                return self.config.getint(section, key)
            elif value_type == float:
                return self.config.getfloat(section, key)
            elif value_type == list:
                value = self.config.get(section, key, fallback=str(fallback))
                return ast.literal_eval(value) if value else fallback
            else:
                return self.config.get(section, key, fallback=fallback)
        except:
            return fallback
    
    def setup_model(self):
        """Configura o modelo YOLO"""
        model_path = self.get_config_value('model', 'model_path')
        if not Path(model_path).exists():
            print(f"❌ Modelo não encontrado: {model_path}")
            exit(1)
        
        print(f"📦 Carregando modelo: {model_path}")
        self.model = YOLO(model_path)
        print("✅ Modelo carregado com sucesso")
    
    def create_roi_mask(self, frame_shape):
        """Cria máscara da ROI"""
        roi_enabled = self.get_config_value('roi', 'enabled', False, bool)
        if not roi_enabled:
            return None
        
        roi_coords = self.get_config_value('roi', 'coordinates', [], list)
        if not roi_coords or len(roi_coords) < 3:
            print("⚠️ ROI não configurado adequadamente")
            return None
        
        # Criar máscara
        mask = np.zeros(frame_shape[:2], dtype=np.uint8)
        points = np.array(roi_coords, dtype=np.int32)
        cv2.fillPoly(mask, [points], 255)
        
        print(f"✅ ROI criado com {len(roi_coords)} pontos")
        return mask
    
    def is_in_roi(self, bbox):
        """Verifica se detecção está na ROI"""
        if self.roi_mask is None:
            return True
        
        x1, y1, x2, y2 = bbox
        center_x = (x1 + x2) // 2
        center_y = (y1 + y2) // 2
        
        return self.roi_mask[center_y, center_x] > 0
    
    def crosses_counting_line(self, bbox):
        """Verifica se veículo cruza linha de contagem"""
        line_enabled = self.get_config_value('counting_line', 'enabled', False, bool)
        if not line_enabled:
            return False
        
        start_point = self.get_config_value('counting_line', 'start_point', [0, 400], list)
        end_point = self.get_config_value('counting_line', 'end_point', [1920, 400], list)
        
        x1, y1, x2, y2 = bbox
        center_x = (x1 + x2) // 2
        center_y = (y1 + y2) // 2
        
        # Verificar se centro está próximo da linha (tolerância de 20 pixels)
        line_y = start_point[1]  # Assumindo linha horizontal
        return abs(center_y - line_y) < 20
    
    def detect_frame(self, frame):
        """Detecta veículos em um frame"""
        confidence = self.get_config_value('model', 'confidence_threshold', 0.5, float)
        vehicle_classes = self.get_config_value('detection', 'vehicle_classes', [2, 3, 5, 6, 7, 8], list)
        
        results = self.model(frame, conf=confidence, verbose=False)
        
        detections = []
        for result in results:
            boxes = result.boxes
            if boxes is not None:
                for box, conf, cls in zip(boxes.xyxy, boxes.conf, boxes.cls):
                    class_id = int(cls)
                    if class_id in vehicle_classes:
                        x1, y1, x2, y2 = map(int, box[:4])
                        bbox = [x1, y1, x2, y2]
                        
                        # Verificar ROI
                        if self.is_in_roi(bbox):
                            detections.append({
                                'bbox': bbox,
                                'confidence': float(conf),
                                'class_id': class_id,
                                'in_roi': True,
                                'crosses_line': self.crosses_counting_line(bbox)
                            })
        
        return detections
    
    def draw_overlays(self, frame, detections):
        """Desenha overlays no frame"""
        show_roi = self.get_config_value('display', 'show_roi', True, bool)
        show_count = self.get_config_value('display', 'show_count', True, bool)
        
        # Cores da configuração
        detection_color = tuple(self.get_config_value('colors', 'detection_box', [0, 255, 0], list))
        roi_color = tuple(self.get_config_value('colors', 'roi_area', [255, 255, 0], list))
        line_color = tuple(self.get_config_value('colors', 'counting_line', [0, 0, 255], list))
        text_color = tuple(self.get_config_value('colors', 'text_color', [255, 255, 255], list))
        
        # Desenhar ROI
        if show_roi and self.roi_mask is not None:
            roi_coords = self.get_config_value('roi', 'coordinates', [], list)
            if roi_coords:
                points = np.array(roi_coords, dtype=np.int32)
                cv2.polylines(frame, [points], True, roi_color, 3)
        
        # Desenhar linha de contagem
        line_enabled = self.get_config_value('counting_line', 'enabled', False, bool)
        if line_enabled:
            start_point = self.get_config_value('counting_line', 'start_point', [0, 400], list)
            end_point = self.get_config_value('counting_line', 'end_point', [1920, 400], list)
            thickness = self.get_config_value('counting_line', 'thickness', 3, int)
            
            cv2.line(frame, tuple(start_point), tuple(end_point), line_color, thickness)
        
        # Desenhar detecções
        for det in detections:
            x1, y1, x2, y2 = det['bbox']
            cv2.rectangle(frame, (x1, y1), (x2, y2), detection_color, 2)
            
            # Label
            label = f"Vehicle {det['confidence']:.2f}"
            cv2.putText(frame, label, (x1, y1-10), 
                       cv2.FONT_HERSHEY_SIMPLEX, 0.5, text_color, 2)
        
        # Informações na tela
        if show_count:
            font_scale = self.get_config_value('display', 'font_scale', 1.0, float)
            cv2.putText(frame, f"Veiculos: {self.vehicle_count}", 
                       (10, 30), cv2.FONT_HERSHEY_SIMPLEX, font_scale, text_color, 2)
            cv2.putText(frame, f"Frame: {self.frame_count}", 
                       (10, 70), cv2.FONT_HERSHEY_SIMPLEX, font_scale, text_color, 2)
        
        return frame
    
    def process_video(self):
        """Processa vídeo principal"""
        input_path = self.get_config_value('video', 'input_path')
        output_path = self.get_config_value('video', 'output_path', None)
        skip_frames = self.get_config_value('video', 'skip_frames', 1, int)
        resize_width = self.get_config_value('video', 'resize_width', 0, int)
        resize_height = self.get_config_value('video', 'resize_height', 0, int)
        
        if not Path(input_path).exists():
            print(f"❌ Vídeo não encontrado: {input_path}")
            return False
        
        # Abrir vídeo
        cap = cv2.VideoCapture(input_path)
        if not cap.isOpened():
            print(f"❌ Erro ao abrir vídeo: {input_path}")
            return False
        
        # Propriedades do vídeo
        fps = int(cap.get(cv2.CAP_PROP_FPS))
        width = int(cap.get(cv2.CAP_PROP_FRAME_WIDTH))
        height = int(cap.get(cv2.CAP_PROP_FRAME_HEIGHT))
        total_frames = int(cap.get(cv2.CAP_PROP_FRAME_COUNT))
        
        print(f"📹 Vídeo: {width}x{height} @ {fps}fps, {total_frames} frames")
        
        # Configurar saída
        out = None
        if output_path and self.get_config_value('output', 'save_video', True, bool):
            fourcc = cv2.VideoWriter_fourcc(*'mp4v')
            out_width = resize_width if resize_width > 0 else width
            out_height = resize_height if resize_height > 0 else height
            out = cv2.VideoWriter(output_path, fourcc, fps, (out_width, out_height))
        
        # Criar ROI mask
        first_frame_shape = (height, width, 3) if resize_height == 0 else (resize_height, resize_width, 3)
        self.roi_mask = self.create_roi_mask(first_frame_shape)
        
        print("🚀 Iniciando processamento...")
        start_time = time.time()
        
        frame_idx = 0
        while True:
            ret, frame = cap.read()
            if not ret:
                break
            
            # Skip frames se configurado
            if frame_idx % skip_frames != 0:
                frame_idx += 1
                continue
            
            # Redimensionar se configurado
            if resize_width > 0 and resize_height > 0:
                frame = cv2.resize(frame, (resize_width, resize_height))
            
            self.frame_count += 1
            
            # Detectar veículos
            detections = self.detect_frame(frame)
            
            # Contar veículos que cruzam linha
            new_vehicles = sum(1 for det in detections if det.get('crosses_line', False))
            self.vehicle_count += new_vehicles
            
            # Desenhar overlays
            frame = self.draw_overlays(frame, detections)
            
            # Salvar frame
            if out:
                out.write(frame)
            
            # Log detecções
            if detections:
                self.detections_log.append({
                    'frame': self.frame_count,
                    'timestamp': frame_idx / fps,
                    'vehicles_detected': len(detections),
                    'vehicles_counted': new_vehicles,
                    'detections': detections
                })
            
            # Mostrar progresso
            if self.frame_count % (fps * 2) == 0:  # A cada 2 segundos
                elapsed = time.time() - start_time
                progress = frame_idx / total_frames * 100
                print(f"Progresso: {progress:.1f}% - {self.frame_count} frames - {elapsed:.1f}s")
            
            frame_idx += 1
        
        # Finalizar
        cap.release()
        if out:
            out.release()
        
        elapsed_time = time.time() - start_time
        avg_fps = self.frame_count / elapsed_time
        
        # Salvar relatório
        self.save_report(elapsed_time, avg_fps)
        
        print(f"\n🎯 Processamento concluído!")
        print(f"📊 Total de veículos: {self.vehicle_count}")
        print(f"⚡ FPS médio: {avg_fps:.2f}")
        
        return True
    
    def save_report(self, elapsed_time, avg_fps):
        """Salva relatório final"""
        if not self.get_config_value('output', 'save_report', True, bool):
            return
        
        report_path = self.get_config_value('output', 'report_path', 'detection_report.json')
        
        report = {
            'configuration': dict(self.config._sections),
            'summary': {
                'total_vehicles': self.vehicle_count,
                'total_frames': self.frame_count,
                'processing_time': f"{elapsed_time:.2f}s",
                'avg_fps': f"{avg_fps:.2f}",
            },
            'detections': self.detections_log if self.get_config_value('output', 'save_detections', True, bool) else []
        }
        
        with open(report_path, 'w') as f:
            json.dump(report, f, indent=2)
        
        print(f"📄 Relatório salvo: {report_path}")

def main():
    parser = argparse.ArgumentParser(description='Vehicle Detection Counter Configurável')
    parser.add_argument('--config', default='config.cfg', help='Arquivo de configuração')
    
    args = parser.parse_args()
    
    detector = ConfigurableDetector(args.config)
    detector.process_video()

if __name__ == "__main__":
    main()