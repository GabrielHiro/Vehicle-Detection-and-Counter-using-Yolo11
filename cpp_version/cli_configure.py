#!/usr/bin/env python3
"""
🎨 Configurador de Linha de Comando - Vehicle Detection Counter
===============================================================

Alternativa para sistemas sem interface gráfica OpenCV.
Configura ROI, linha de contagem e parâmetros via linha de comando.
"""

import argparse
import configparser
import json
from pathlib import Path

class CLIConfigurator:
    def __init__(self, config_path="config.cfg"):
        self.config_path = config_path
        self.config = configparser.ConfigParser()
        self.load_config()
    
    def load_config(self):
        """Carrega configuração existente"""
        if Path(self.config_path).exists():
            try:
                self.config.read(self.config_path)
                print(f"✅ Configuração carregada: {self.config_path}")
            except Exception as e:
                print(f"❌ Erro ao carregar: {e}")
                self.create_default_config()
        else:
            print(f"📝 Criando nova configuração: {self.config_path}")
            self.create_default_config()
    
    def create_default_config(self):
        """Cria configuração padrão"""
        config_content = """# Configuração do Vehicle Detection Counter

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
            f.write(config_content)
        self.config.read(self.config_path)
        print(f"✅ Configuração criada: {self.config_path}")
    
    def show_current_config(self):
        """Mostra configuração atual"""
        print("\n📋 CONFIGURAÇÃO ATUAL:")
        print("=" * 60)
        
        for section in self.config.sections():
            print(f"\n[{section}]")
            for key, value in self.config.items(section):
                print(f"   {key} = {value}")
    
    def configure_video(self):
        """Configura parâmetros de vídeo"""
        print("\n🎬 CONFIGURAÇÃO DE VÍDEO:")
        print("-" * 40)
        
        input_path = input(f"📹 Vídeo de entrada [{self.config.get('video', 'input_path')}]: ").strip()
        if input_path:
            self.config.set('video', 'input_path', input_path)
        
        output_path = input(f"📽️  Vídeo de saída [{self.config.get('video', 'output_path')}]: ").strip()
        if output_path:
            self.config.set('video', 'output_path', output_path)
        
        skip_frames = input(f"⏭️  Pular frames [{self.config.get('video', 'skip_frames')}]: ").strip()
        if skip_frames and skip_frames.isdigit():
            self.config.set('video', 'skip_frames', skip_frames)
        
        print("✅ Configuração de vídeo atualizada")
    
    def configure_counting_line(self):
        """Configura linha de contagem"""
        print("\n📏 CONFIGURAÇÃO DA LINHA DE CONTAGEM:")
        print("-" * 50)
        
        current_start = self.config.get('counting_line', 'start_point')
        current_end = self.config.get('counting_line', 'end_point')
        
        print(f"📍 Linha atual: {current_start} → {current_end}")
        print("\n💡 Exemplos de linhas:")
        print("   • Horizontal: 0,400 → 1920,400")
        print("   • Vertical: 960,0 → 960,1080")
        print("   • Diagonal: 0,0 → 1920,1080")
        
        start_point = input(f"📍 Ponto inicial (x,y) [{current_start}]: ").strip()
        if start_point and ',' in start_point:
            self.config.set('counting_line', 'start_point', start_point)
        
        end_point = input(f"📍 Ponto final (x,y) [{current_end}]: ").strip()
        if end_point and ',' in end_point:
            self.config.set('counting_line', 'end_point', end_point)
        
        thickness = input(f"📏 Espessura da linha [{self.config.get('counting_line', 'thickness')}]: ").strip()
        if thickness and thickness.isdigit():
            self.config.set('counting_line', 'thickness', thickness)
        
        print("✅ Linha de contagem configurada")
    
    def configure_roi(self):
        """Configura região de interesse"""
        print("\n🎯 CONFIGURAÇÃO DA REGIÃO DE INTERESSE (ROI):")
        print("-" * 60)
        
        print("💡 Exemplos de ROI:")
        print("   • Tela toda: (deixar vazio)")
        print("   • Retângulo: 100,100 200,100 200,200 100,200")
        print("   • Área custom: x1,y1 x2,y2 x3,y3 x4,y4")
        
        coordinates = input("📍 Coordenadas do ROI (x1,y1 x2,y2 ...): ").strip()
        if coordinates:
            # Converter para formato adequado
            points = coordinates.replace(',', ' ').split()
            if len(points) >= 6 and len(points) % 2 == 0:
                formatted_coords = []
                for i in range(0, len(points), 2):
                    formatted_coords.append(f"{points[i]},{points[i+1]}")
                roi_str = " ".join(formatted_coords)
                self.config.set('roi', 'coordinates', roi_str)
                print(f"✅ ROI configurado: {roi_str}")
            else:
                print("❌ Formato inválido. Use: x1,y1 x2,y2 x3,y3 x4,y4")
        else:
            self.config.set('roi', 'coordinates', '')
            print("✅ ROI removido (tela toda)")
    
    def configure_model(self):
        """Configura parâmetros do modelo"""
        print("\n🤖 CONFIGURAÇÃO DO MODELO:")
        print("-" * 40)
        
        confidence = input(f"🎯 Confiança mínima [0.1-0.9] [{self.config.get('model', 'confidence_threshold')}]: ").strip()
        if confidence:
            try:
                conf_val = float(confidence)
                if 0.1 <= conf_val <= 0.9:
                    self.config.set('model', 'confidence_threshold', confidence)
                    print(f"✅ Confiança definida: {confidence}")
                else:
                    print("❌ Valor deve estar entre 0.1 e 0.9")
            except ValueError:
                print("❌ Valor inválido")
        
        model_path = input(f"📦 Caminho do modelo [{self.config.get('model', 'model_path')}]: ").strip()
        if model_path:
            self.config.set('model', 'model_path', model_path)
    
    def configure_performance(self):
        """Configura parâmetros de performance"""
        print("\n⚡ CONFIGURAÇÃO DE PERFORMANCE:")
        print("-" * 40)
        
        skip_frames = input(f"⏭️  Pular frames [1=todos, 2=metade, 3=1/3] [{self.config.get('video', 'skip_frames')}]: ").strip()
        if skip_frames and skip_frames.isdigit():
            self.config.set('video', 'skip_frames', skip_frames)
        
        width = input(f"📐 Largura processamento [640=rápido, 1280=normal] [{self.config.get('video', 'resize_width')}]: ").strip()
        if width and width.isdigit():
            self.config.set('video', 'resize_width', width)
            # Calcular altura proporcional
            height = int(int(width) * 9 / 16)  # Aspect ratio 16:9
            self.config.set('video', 'resize_height', str(height))
            print(f"✅ Resolução: {width}x{height}")
        
        gpu = input(f"🚀 Usar GPU? [auto/cpu/cuda] [{self.config.get('model', 'device')}]: ").strip()
        if gpu:
            self.config.set('model', 'device', gpu)
    
    def save_config(self):
        """Salva configuração"""
        with open(self.config_path, 'w') as f:
            self.config.write(f)
        print(f"\n💾 Configuração salva: {self.config_path}")
    
    def interactive_menu(self):
        """Menu interativo"""
        while True:
            print("\n🎮 CONFIGURADOR INTERATIVO")
            print("=" * 50)
            print("1. 🎬 Configurar vídeo")
            print("2. 📏 Configurar linha de contagem")
            print("3. 🎯 Configurar ROI")
            print("4. 🤖 Configurar modelo")
            print("5. ⚡ Configurar performance")
            print("6. 📋 Ver configuração atual")
            print("7. 💾 Salvar e sair")
            print("8. ❌ Sair sem salvar")
            
            choice = input("\n🔢 Escolha uma opção: ").strip()
            
            if choice == '1':
                self.configure_video()
            elif choice == '2':
                self.configure_counting_line()
            elif choice == '3':
                self.configure_roi()
            elif choice == '4':
                self.configure_model()
            elif choice == '5':
                self.configure_performance()
            elif choice == '6':
                self.show_current_config()
            elif choice == '7':
                self.save_config()
                print("✅ Configuração salva com sucesso!")
                break
            elif choice == '8':
                print("❌ Saindo sem salvar...")
                break
            else:
                print("❌ Opção inválida")

def main():
    parser = argparse.ArgumentParser(description='Configurador CLI para Vehicle Detection')
    parser.add_argument('--config', default='config.cfg', help='Arquivo de configuração')
    parser.add_argument('--interactive', action='store_true', help='Modo interativo')
    parser.add_argument('--show', action='store_true', help='Mostrar configuração atual')
    
    args = parser.parse_args()
    
    print("🎨 Configurador CLI - Vehicle Detection Counter")
    print("=" * 60)
    
    configurator = CLIConfigurator(args.config)
    
    if args.show:
        configurator.show_current_config()
    elif args.interactive:
        configurator.interactive_menu()
    else:
        print("\n💡 Use --interactive para menu interativo")
        print("💡 Use --show para ver configuração atual")
        configurator.show_current_config()

if __name__ == "__main__":
    main()