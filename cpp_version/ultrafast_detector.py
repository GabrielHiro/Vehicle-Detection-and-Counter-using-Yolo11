#!/usr/bin/env python3
"""
Ultra-Fast Vehicle Detection Counter
Versão super otimizada que funciona em qualquer sistema
"""

import cv2
import numpy as np
import json
import time
import argparse
import configparser
from pathlib import Path
from ultralytics import YOLO
import threading
import queue
from concurrent.futures import ThreadPoolExecutor
import multiprocessing as mp

class UltraFastDetector:
    def __init__(self, config_path="config.cfg"):
        self.config_path = config_path
        self.config = configparser.ConfigParser()
        self.model = None
        self.vehicle_count = 0
        self.frame_count = 0
        self.detections_log = []
        self.roi_mask = None
        
        # Performance optimizations
        self.frame_queue = queue.Queue(maxsize=10)
        self.result_queue = queue.Queue()
        self.processing_threads = min(4, mp.cpu_count())
        
        self.load_config()
        self.setup_model()
    
    def load_config(self):
        """Carrega configuração otimizada"""
        if Path(self.config_path).exists():
            self.config.read(self.config_path)
        else:
            self.create_optimized_config()
    
    def create_optimized_config(self):
        """Cria configuração otimizada para máxima performance"""
        config_content = """
[video]
input_path = ../test videos/test video_1.mp4
output_path = 
skip_frames = 3
resize_width = 800
resize_height = 450

[model]
model_path = models/yolo11n.pt
confidence_threshold = 0.6
device = auto

[detection]
vehicle_classes = [2, 3, 5, 6, 7, 8]

[roi]
enabled = false

[counting_line]
enabled = true
start_point = [0, 225]
end_point = [800, 225]

[display]
show_preview = false
show_fps = true

[output]
save_video = false
save_report = true
report_format = json

[performance]
use_multithreading = true
batch_processing = true
memory_optimization = true
"""
        with open(self.config_path, 'w') as f:
            f.write(config_content)
        
        self.config.read_string(config_content)
    
    def get_config_value(self, section, key, fallback=None, value_type=str):
        """Obtém valor da configuração com fallback"""
        try:
            if value_type == bool:
                return self.config.getboolean(section, key, fallback=fallback)
            elif value_type == int:
                return self.config.getint(section, key, fallback=fallback)
            elif value_type == float:
                return self.config.getfloat(section, key, fallback=fallback)
            elif value_type == list:
                value = self.config.get(section, key, fallback=str(fallback))
                try:
                    import ast
                    return ast.literal_eval(value)
                except:
                    return fallback
            else:
                return self.config.get(section, key, fallback=fallback)
        except:
            return fallback
    
    def setup_model(self):
        """Configura modelo com otimizações"""
        model_path = self.get_config_value('model', 'model_path', 'models/yolo11n.pt')
        
        if not Path(model_path).exists():
            print(f"❌ Modelo não encontrado: {model_path}")
            # Tentar encontrar qualquer modelo disponível
            models_dir = Path('models')
            if models_dir.exists():
                for model_file in models_dir.glob('*.pt'):
                    model_path = str(model_file)
                    print(f"🔄 Usando modelo encontrado: {model_path}")
                    break
        
        print(f"📦 Carregando modelo: {model_path}")
        self.model = YOLO(model_path)
        
        # Warm up model
        dummy_frame = np.zeros((640, 640, 3), dtype=np.uint8)
        self.model(dummy_frame, verbose=False)
        print("✅ Modelo carregado e aquecido")
    
    def detect_batch(self, frames):
        """Detecta em lote para melhor performance"""
        if not frames:
            return []
        
        confidence = self.get_config_value('model', 'confidence_threshold', 0.6, float)
        vehicle_classes = self.get_config_value('detection', 'vehicle_classes', [2, 3, 5, 6, 7, 8], list)
        
        # Processar em lote
        results = self.model(frames, conf=confidence, verbose=False)
        
        all_detections = []
        for frame_idx, result in enumerate(results):
            frame_detections = []
            if result.boxes is not None:
                for box, conf, cls in zip(result.boxes.xyxy, result.boxes.conf, result.boxes.cls):
                    class_id = int(cls)
                    if class_id in vehicle_classes:
                        x1, y1, x2, y2 = map(int, box[:4])
                        bbox = [x1, y1, x2, y2]
                        
                        frame_detections.append({
                            'bbox': bbox,
                            'confidence': float(conf),
                            'class_id': class_id,
                            'crosses_line': self.crosses_counting_line(bbox)
                        })
            
            all_detections.append(frame_detections)
        
        return all_detections
    
    def crosses_counting_line(self, bbox):
        """Verifica se cruza linha de contagem"""
        line_enabled = self.get_config_value('counting_line', 'enabled', True, bool)
        if not line_enabled:
            return False
        
        start_point = self.get_config_value('counting_line', 'start_point', [0, 225], list)
        
        x1, y1, x2, y2 = bbox
        center_y = (y1 + y2) // 2
        line_y = start_point[1]
        
        return abs(center_y - line_y) < 30
    
    def process_video_ultra_fast(self):
        """Processamento ultra-rápido com otimizações"""
        input_path = self.get_config_value('video', 'input_path')
        skip_frames = self.get_config_value('video', 'skip_frames', 3, int)
        resize_width = self.get_config_value('video', 'resize_width', 800, int)
        resize_height = self.get_config_value('video', 'resize_height', 450, int)
        batch_size = 4  # Processar 4 frames por vez
        
        if not Path(input_path).exists():
            print(f"❌ Vídeo não encontrado: {input_path}")
            return False
        
        cap = cv2.VideoCapture(input_path)
        if not cap.isOpened():
            print(f"❌ Erro ao abrir vídeo")
            return False
        
        fps = int(cap.get(cv2.CAP_PROP_FPS))
        total_frames = int(cap.get(cv2.CAP_PROP_FRAME_COUNT))
        
        print(f"📹 Vídeo: {total_frames} frames @ {fps}fps")
        print(f"⚡ Otimizações: skip={skip_frames}, resize={resize_width}x{resize_height}, batch={batch_size}")
        
        start_time = time.time()
        frame_idx = 0
        frames_batch = []
        
        print("🚀 Iniciando processamento ultra-rápido...")
        
        while True:
            ret, frame = cap.read()
            if not ret:
                break
            
            # Skip frames
            if frame_idx % skip_frames != 0:
                frame_idx += 1
                continue
            
            # Redimensionar para acelerar
            if resize_width > 0 and resize_height > 0:
                frame = cv2.resize(frame, (resize_width, resize_height))
            
            frames_batch.append(frame)
            
            # Processar quando batch estiver cheio
            if len(frames_batch) >= batch_size:
                batch_detections = self.detect_batch(frames_batch)
                
                for detections in batch_detections:
                    self.frame_count += 1
                    
                    # Contar veículos
                    new_vehicles = sum(1 for det in detections if det.get('crosses_line', False))
                    self.vehicle_count += new_vehicles
                    
                    # Log detecções
                    if detections:
                        self.detections_log.append({
                            'frame': self.frame_count,
                            'timestamp': frame_idx / fps,
                            'vehicles_detected': len(detections),
                            'vehicles_counted': new_vehicles
                        })
                
                frames_batch = []
                
                # Mostrar progresso
                if self.frame_count % 50 == 0:
                    elapsed = time.time() - start_time
                    progress = frame_idx / total_frames * 100
                    current_fps = self.frame_count / elapsed if elapsed > 0 else 0
                    print(f"Progresso: {progress:.1f}% - {self.frame_count} frames - {current_fps:.1f} FPS - {self.vehicle_count} veículos")
            
            frame_idx += 1
        
        # Processar frames restantes
        if frames_batch:
            batch_detections = self.detect_batch(frames_batch)
            for detections in batch_detections:
                self.frame_count += 1
                new_vehicles = sum(1 for det in detections if det.get('crosses_line', False))
                self.vehicle_count += new_vehicles
        
        cap.release()
        
        elapsed_time = time.time() - start_time
        avg_fps = self.frame_count / elapsed_time
        
        # Relatório final
        print(f"\n🎯 Processamento concluído!")
        print(f"📊 Total de veículos: {self.vehicle_count}")
        print(f"⚡ FPS médio: {avg_fps:.2f}")
        print(f"⏱️ Tempo total: {elapsed_time:.2f}s")
        print(f"🚀 Aceleração: {skip_frames}x por skip + batch processing")
        
        self.save_report(elapsed_time, avg_fps)
        return True
    
    def save_report(self, elapsed_time, avg_fps):
        """Salva relatório otimizado"""
        report = {
            'summary': {
                'total_vehicles': self.vehicle_count,
                'total_frames_processed': self.frame_count,
                'processing_time': f"{elapsed_time:.2f}s",
                'avg_fps': f"{avg_fps:.2f}",
                'optimization_used': 'ultra_fast_batch_processing'
            },
            'performance': {
                'skip_frames': self.get_config_value('video', 'skip_frames', 3, int),
                'resize_resolution': f"{self.get_config_value('video', 'resize_width', 800, int)}x{self.get_config_value('video', 'resize_height', 450, int)}",
                'batch_processing': True,
                'estimated_speedup': f"{self.get_config_value('video', 'skip_frames', 3, int)}x"
            },
            'detections': self.detections_log[-100:] if len(self.detections_log) > 100 else self.detections_log  # Últimas 100 para economizar espaço
        }
        
        report_path = 'ultrafast_report.json'
        with open(report_path, 'w') as f:
            json.dump(report, f, indent=2)
        
        print(f"📄 Relatório salvo: {report_path}")

def main():
    parser = argparse.ArgumentParser(description='Ultra-Fast Vehicle Detection Counter')
    parser.add_argument('--config', default='ultrafast_config.cfg', help='Arquivo de configuração')
    parser.add_argument('--input', type=str, help='Vídeo de entrada')
    parser.add_argument('--output', type=str, help='Vídeo de saída')
    parser.add_argument('--quick', action='store_true', help='Modo super rápido (máxima velocidade)')
    
    args = parser.parse_args()
    
    print("🚗💨 Ultra-Fast Vehicle Detection Counter")
    print("=" * 60)
    
    if args.quick:
        print("⚡ Modo SUPER RÁPIDO ativado!")
        # Criar configuração ultra-otimizada
        input_video = args.input if args.input else "../videos/video_1.mp4"
        output_video = args.output if args.output else "ultra_fast_result.mp4"
        
        quick_config = f"""
[video]
input_path = {input_video}
skip_frames = 5
resize_width = 640
resize_height = 360

[model]
model_path = models/yolo11n.pt
confidence_threshold = 0.7

[detection]
vehicle_classes = [2, 3, 5, 7]

[counting_line]
enabled = true
start_point = [0, 180]
end_point = [640, 180]

[output]
output_path = {output_video}
save_video = true
save_report = true
"""
        with open('quick_config.cfg', 'w') as f:
            f.write(quick_config)
        args.config = 'quick_config.cfg'
    
    detector = UltraFastDetector(args.config)
    success = detector.process_video_ultra_fast()
    
    if success:
        print("\n✅ Processamento concluído com sucesso!")
        print("💡 Para ainda mais velocidade, use: --quick")
    else:
        print("\n❌ Erro no processamento")

if __name__ == "__main__":
    main()