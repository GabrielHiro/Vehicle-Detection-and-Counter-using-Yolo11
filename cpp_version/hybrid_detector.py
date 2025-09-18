#!/usr/bin/env python3
"""
Versão híbrida: Python para detecção YOLO + C++ para tracking
Solução para compatibilidade com OpenCV 4.2.0
"""

import cv2
import numpy as np
import json
import time
import argparse
from pathlib import Path

class HybridVehicleDetector:
    def __init__(self, model_path, confidence=0.5):
        self.confidence = confidence
        self.class_names = ['person', 'bicycle', 'car', 'motorcycle', 'airplane', 'bus', 'train', 'truck']
        self.target_classes = [2, 3, 5, 7]  # car, motorcycle, bus, truck
        
        # Carregar YOLO
        try:
            from ultralytics import YOLO
            self.model = YOLO(model_path)
            print(f"✅ YOLO carregado: {model_path}")
        except Exception as e:
            print(f"❌ Erro ao carregar modelo: {e}")
            raise
    
    def detect_frame(self, frame):
        """Detecta veículos em um frame"""
        results = self.model(frame, conf=self.confidence, verbose=False)
        
        detections = []
        for result in results:
            boxes = result.boxes
            if boxes is not None:
                for i, (box, conf, cls) in enumerate(zip(boxes.xyxy, boxes.conf, boxes.cls)):
                    class_id = int(cls)
                    if class_id in self.target_classes:
                        x1, y1, x2, y2 = map(int, box[:4])
                        detections.append({
                            'bbox': [x1, y1, x2, y2],
                            'confidence': float(conf),
                            'class_id': class_id,
                            'class_name': self.class_names[class_id]
                        })
        
        return detections
    
    def process_video(self, video_path, output_path=None):
        """Processa vídeo completo"""
        cap = cv2.VideoCapture(video_path)
        
        if not cap.isOpened():
            print(f"❌ Erro ao abrir vídeo: {video_path}")
            return
        
        # Propriedades do vídeo
        fps = int(cap.get(cv2.CAP_PROP_FPS))
        width = int(cap.get(cv2.CAP_PROP_FRAME_WIDTH))
        height = int(cap.get(cv2.CAP_PROP_FRAME_HEIGHT))
        total_frames = int(cap.get(cv2.CAP_PROP_FRAME_COUNT))
        
        print(f"📹 Vídeo: {width}x{height} @ {fps}fps, {total_frames} frames")
        
        # Configurar output
        if output_path:
            fourcc = cv2.VideoWriter_fourcc(*'mp4v')
            out = cv2.VideoWriter(output_path, fourcc, fps, (width, height))
        
        # ROI simples (linha de contagem)
        roi_y = height // 2
        
        # Variáveis de contagem
        vehicle_count = 0
        frame_count = 0
        detections_log = []
        
        print("🚀 Iniciando processamento...")
        start_time = time.time()
        
        while True:
            ret, frame = cap.read()
            if not ret:
                break
            
            frame_count += 1
            
            # Detectar veículos
            detections = self.detect_frame(frame)
            
            # Contar veículos que cruzam a linha
            frame_vehicles = 0
            for det in detections:
                x1, y1, x2, y2 = det['bbox']
                center_y = (y1 + y2) // 2
                
                # Verificar se cruza a linha de contagem
                if abs(center_y - roi_y) < 20:  # Tolerância de 20 pixels
                    frame_vehicles += 1
                    vehicle_count += 1
                
                # Desenhar detecção
                cv2.rectangle(frame, (x1, y1), (x2, y2), (0, 255, 0), 2)
                cv2.putText(frame, f"{det['class_name']} {det['confidence']:.2f}", 
                           (x1, y1-10), cv2.FONT_HERSHEY_SIMPLEX, 0.5, (0, 255, 0), 2)
            
            # Desenhar linha de contagem
            cv2.line(frame, (0, roi_y), (width, roi_y), (0, 0, 255), 2)
            
            # Informações na tela
            cv2.putText(frame, f"Veiculos: {vehicle_count}", 
                       (10, 30), cv2.FONT_HERSHEY_SIMPLEX, 1, (255, 255, 255), 2)
            cv2.putText(frame, f"Frame: {frame_count}/{total_frames}", 
                       (10, 70), cv2.FONT_HERSHEY_SIMPLEX, 0.7, (255, 255, 255), 2)
            
            # Log da detecção
            if detections:
                detections_log.append({
                    'frame': frame_count,
                    'timestamp': frame_count / fps,
                    'vehicles_detected': len(detections),
                    'vehicles_counted': frame_vehicles,
                    'detections': detections
                })
            
            # Salvar frame
            if output_path:
                out.write(frame)
            
            # Mostrar progresso
            if frame_count % (fps * 2) == 0:  # A cada 2 segundos
                elapsed = time.time() - start_time
                progress = frame_count / total_frames * 100
                print(f"Progresso: {progress:.1f}% - {frame_count}/{total_frames} frames - {elapsed:.1f}s")
            
            # Preview desabilitado para servidores sem GUI
            # cv2.imshow('Vehicle Detection', cv2.resize(frame, (800, 600)))
            # if cv2.waitKey(1) & 0xFF == ord('q'):
            #     break
        
        # Finalizar
        cap.release()
        if output_path:
            out.release()
        # cv2.destroyAllWindows()  # Desabilitado para servidores sem GUI
        
        elapsed_time = time.time() - start_time
        avg_fps = frame_count / elapsed_time
        
        # Relatório final
        report = {
            'summary': {
                'total_vehicles': vehicle_count,
                'total_frames': frame_count,
                'processing_time': f"{elapsed_time:.2f}s",
                'avg_fps': f"{avg_fps:.2f}",
                'video_info': {
                    'width': width,
                    'height': height,
                    'fps': fps,
                    'duration': f"{total_frames/fps:.2f}s"
                }
            },
            'detections': detections_log
        }
        
        # Salvar relatório
        report_path = 'hybrid_detection_report.json'
        with open(report_path, 'w') as f:
            json.dump(report, f, indent=2)
        
        print(f"\n🎯 Processamento concluído!")
        print(f"📊 Total de veículos detectados: {vehicle_count}")
        print(f"⚡ FPS médio: {avg_fps:.2f}")
        print(f"📄 Relatório salvo: {report_path}")
        
        return report

def main():
    parser = argparse.ArgumentParser(description='Vehicle Detection - Versão Híbrida Python')
    parser.add_argument('--input', required=True, help='Arquivo de vídeo de entrada')
    parser.add_argument('--model', default='models/yolo11n.pt', help='Modelo YOLO (.pt)')
    parser.add_argument('--output', help='Arquivo de vídeo de saída (opcional)')
    parser.add_argument('--confidence', type=float, default=0.5, help='Confiança mínima')
    
    args = parser.parse_args()
    
    # Verificar arquivos
    if not Path(args.input).exists():
        print(f"❌ Vídeo não encontrado: {args.input}")
        return
    
    if not Path(args.model).exists():
        print(f"❌ Modelo não encontrado: {args.model}")
        return
    
    # Criar detector
    detector = HybridVehicleDetector(args.model, args.confidence)
    
    # Processar vídeo
    detector.process_video(args.input, args.output)

if __name__ == "__main__":
    main()