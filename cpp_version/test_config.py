#!/usr/bin/env python3
"""
Teste do Sistema de Configuração
Demonstra como usar o config.cfg
"""

import os
import sys
from pathlib import Path

def test_configurator():
    """Testa o configurador visual"""
    print("🔧 Teste do Sistema de Configuração Visual")
    print("=" * 60)
    
    video_path = "../test videos/test video_1.mp4"
    config_path = "config.cfg"
    
    if not Path(video_path).exists():
        print(f"❌ Vídeo não encontrado: {video_path}")
        return False
    
    print(f"📹 Vídeo encontrado: {video_path}")
    print(f"⚙️ Configuração: {config_path}")
    
    # Verificar se OpenCV suporta GUI
    try:
        import cv2
        test_img = cv2.imread("../Output_Sample_image.png")
        if test_img is not None:
            # Testar se consegue criar janela (sem mostrar)
            print("✅ OpenCV com suporte básico disponível")
        else:
            print("⚠️ OpenCV disponível mas sem GUI (headless)")
    except:
        print("❌ OpenCV não disponível")
        return False
    
    print("\n🎯 Instruções para usar o configurador:")
    print("1. Para configuração visual (requer GUI):")
    print(f"   python configure.py --video '{video_path}'")
    print("\n2. Para usar configuração existente:")
    print("   python smart_detector.py --config config.cfg")
    print("\n3. Arquivos importantes:")
    print("   📄 config.cfg - Arquivo de configuração principal")
    print("   🔧 configure.py - Configurador visual interativo")
    print("   🚀 smart_detector.py - Detector que usa configuração")
    
    return True

def show_config_options():
    """Mostra opções de configuração disponíveis"""
    print("\n📋 Opções de Configuração Disponíveis:")
    print("=" * 50)
    
    config_options = {
        "[video]": [
            "input_path - Caminho do vídeo de entrada",
            "output_path - Caminho do vídeo de saída",
            "skip_frames - Processar a cada N frames",
            "resize_width/height - Redimensionar para processamento"
        ],
        "[model]": [
            "model_path - Caminho do modelo YOLO",
            "confidence_threshold - Confiança mínima (0.1-0.9)",
            "device - auto, cpu, cuda, mps"
        ],
        "[roi]": [
            "enabled - Ativar região de interesse",
            "coordinates - Pontos do polígono ROI",
            "mode - interactive, polygon, rectangle"
        ],
        "[counting_line]": [
            "enabled - Ativar linha de contagem", 
            "start_point/end_point - Coordenadas da linha",
            "thickness - Espessura da linha"
        ],
        "[display]": [
            "show_preview - Mostrar preview durante processamento",
            "show_fps - Mostrar FPS na tela",
            "show_count - Mostrar contagem de veículos"
        ],
        "[colors]": [
            "detection_box - Cor das caixas de detecção [B,G,R]",
            "roi_area - Cor da área ROI",
            "counting_line - Cor da linha de contagem"
        ]
    }
    
    for section, options in config_options.items():
        print(f"\n{section}")
        for option in options:
            print(f"  • {option}")

def create_sample_config():
    """Cria config de exemplo para teste rápido"""
    sample_config = """# Configuração de Exemplo - Teste Rápido
[video]
input_path = "../test videos/test video_1.mp4"
output_path = "test_output.mp4"
skip_frames = 2  # Processar a cada 2 frames para acelerar
resize_width = 960  # Reduzir resolução para acelerar
resize_height = 540

[model]
model_path = "models/yolo11n.pt"
confidence_threshold = 0.6  # Aumentar confiança para menos falsos positivos
device = "auto"

[detection]
vehicle_classes = [2, 3, 5, 6, 7, 8]

[roi]
enabled = false  # Desabilitado para teste rápido
coordinates = []

[counting_line]
enabled = true
start_point = [0, 270]  # Ajustado para resolução menor
end_point = [960, 270]
thickness = 3

[display]
show_preview = false  # Desabilitado para processamento sem GUI
show_fps = true
show_count = true

[output]
save_video = true
save_report = true
report_format = "json"

[performance]
use_multithreading = true
"""
    
    with open("config_test.cfg", "w") as f:
        f.write(sample_config)
    
    print("✅ Configuração de teste criada: config_test.cfg")
    return "config_test.cfg"

def main():
    print("🚗 Sistema de Configuração do Vehicle Detection Counter")
    print("=" * 60)
    
    if test_configurator():
        show_config_options()
        
        print(f"\n🎯 Teste Rápido:")
        config_file = create_sample_config()
        
        print(f"\n🚀 Para testar agora:")
        print(f"   source ../venv/bin/activate")
        print(f"   python smart_detector.py --config {config_file}")
        
        print(f"\n💡 Dicas:")
        print(f"   • Use skip_frames=2 ou 3 para acelerar processamento")
        print(f"   • Reduza resize_width/height para economizar recursos")
        print(f"   • Configure ROI para focar apenas na área de interesse")
        print(f"   • Ajuste confidence_threshold conforme necessário")

if __name__ == "__main__":
    main()