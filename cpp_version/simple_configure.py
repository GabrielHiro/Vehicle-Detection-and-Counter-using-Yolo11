#!/usr/bin/env python3
"""
🛠️ Configurador Simples para Vehicle Detection Counter
=====================================================

Script para configurar rapidamente os parâmetros do detector.
Funciona em sistemas sem interface gráfica OpenCV.
"""

import argparse
import os
import json
from pathlib import Path

def create_simple_config(video_path=None, output_path=None, quick_mode=False):
    """Cria configuração simples e funcional"""
    
    # Valores padrão otimizados
    if not video_path:
        video_path = "../videos/video_1.mp4"
    if not output_path:
        output_path = "resultado_deteccao.mp4"
    
    # Configuração para modo rápido
    if quick_mode:
        skip_frames = 3
        resize_width = 640
        resize_height = 360
        confidence = 0.7
    else:
        skip_frames = 1
        resize_width = 1280
        resize_height = 720
        confidence = 0.5
    
    config_content = f"""# Configuração Vehicle Detection Counter

[video]
input_path = {video_path}
output_path = {output_path}
skip_frames = {skip_frames}
resize_width = {resize_width}
resize_height = {resize_height}

[model]
model_path = models/yolo11n.pt
confidence_threshold = {confidence}
device = auto

[detection]
vehicle_classes = 2, 3, 5, 6, 7, 8

[counting_line]
enabled = true
start_point = 0, {resize_height//2}
end_point = {resize_width}, {resize_height//2}
thickness = 3

[output]
save_video = true
save_report = true

[performance]
use_multithreading = true
gpu_acceleration = true
"""
    
    return config_content

def configure_interactive():
    """Configuração interativa simples"""
    print("🎮 CONFIGURADOR INTERATIVO")
    print("=" * 50)
    
    # Pergunta básica sobre vídeo
    print("\n📹 CONFIGURAÇÃO DO VÍDEO:")
    video_path = input("Caminho do vídeo [../videos/video_1.mp4]: ").strip()
    if not video_path:
        video_path = "../videos/video_1.mp4"
    
    output_path = input("Nome do arquivo de saída [resultado.mp4]: ").strip()
    if not output_path:
        output_path = "resultado.mp4"
    
    # Modo de performance
    print("\n⚡ MODO DE PERFORMANCE:")
    print("1. 🐌 Normal (mais preciso)")
    print("2. ⚡ Rápido (mais velocidade)")
    mode = input("Escolha [1/2]: ").strip()
    quick_mode = mode == "2"
    
    # Linha de contagem
    print("\n📏 LINHA DE CONTAGEM:")
    print("💡 A linha será posicionada no meio da tela automaticamente")
    custom_line = input("Posição customizada? (ex: 0,300 1920,300) [Enter=automático]: ").strip()
    
    # Gerar configuração
    config = create_simple_config(video_path, output_path, quick_mode)
    
    # Aplicar linha customizada se fornecida
    if custom_line and "," in custom_line:
        try:
            parts = custom_line.replace(" ", ",").split(",")
            if len(parts) >= 4:
                start_point = f"{parts[0]}, {parts[1]}"
                end_point = f"{parts[2]}, {parts[3]}"
                config = config.replace("start_point = 0,", f"start_point = {start_point}")
                config = config.replace("end_point = ", f"end_point = {end_point}")
                print(f"✅ Linha customizada: {start_point} → {end_point}")
        except:
            print("⚠️ Formato inválido, usando posição automática")
    
    # Salvar configuração
    with open("config.cfg", "w") as f:
        f.write(config)
    
    print("\n✅ Configuração salva em config.cfg")
    
    # Mostrar próximos passos
    print("\n🚀 PRÓXIMOS PASSOS:")
    if quick_mode:
        print("   python ultrafast_detector.py --quick")
    else:
        print("   python ultrafast_detector.py")
    
    return "config.cfg"

def quick_setup(video_path, output_path):
    """Setup rápido com parâmetros otimizados"""
    print("⚡ SETUP RÁPIDO - Configuração Ultra-Otimizada")
    print("=" * 60)
    
    config = create_simple_config(video_path, output_path, quick_mode=True)
    
    with open("quick_config.cfg", "w") as f:
        f.write(config)
    
    print(f"✅ Configuração rápida criada: quick_config.cfg")
    print(f"📹 Vídeo: {video_path}")
    print(f"📽️ Saída: {output_path}")
    print("⚡ Otimizações: skip=3, resize=640x360, confidence=0.7")
    print("\n🚀 Para executar:")
    print("   python ultrafast_detector.py --config quick_config.cfg")
    
    return "quick_config.cfg"

def fix_existing_config():
    """Corrige arquivo config.cfg existente com problemas"""
    print("🔧 CORRIGINDO CONFIGURAÇÃO EXISTENTE")
    print("=" * 50)
    
    if not os.path.exists("config.cfg"):
        print("❌ Arquivo config.cfg não encontrado")
        return None
    
    # Backup do arquivo original
    if os.path.exists("config.cfg.backup"):
        os.remove("config.cfg.backup")
    os.rename("config.cfg", "config.cfg.backup")
    print("💾 Backup criado: config.cfg.backup")
    
    # Criar nova configuração limpa
    config = create_simple_config()
    
    with open("config.cfg", "w") as f:
        f.write(config)
    
    print("✅ Configuração corrigida e limpa")
    print("📋 Arquivo original salvo como config.cfg.backup")
    
    return "config.cfg"

def show_config():
    """Mostra configuração atual"""
    print("📋 CONFIGURAÇÃO ATUAL")
    print("=" * 40)
    
    if os.path.exists("config.cfg"):
        with open("config.cfg", "r") as f:
            content = f.read()
        print(content)
    else:
        print("❌ Arquivo config.cfg não encontrado")
        print("💡 Use --interactive para criar uma nova configuração")

def main():
    parser = argparse.ArgumentParser(description='🛠️ Configurador Simples')
    parser.add_argument('--interactive', action='store_true', 
                       help='Modo interativo de configuração')
    parser.add_argument('--quick', action='store_true',
                       help='Setup rápido otimizado')
    parser.add_argument('--fix', action='store_true',
                       help='Corrige config.cfg com problemas')
    parser.add_argument('--show', action='store_true',
                       help='Mostra configuração atual')
    parser.add_argument('--video', type=str,
                       help='Caminho do vídeo')
    parser.add_argument('--output', type=str,
                       help='Arquivo de saída')
    
    args = parser.parse_args()
    
    print("🛠️ Configurador Simples - Vehicle Detection")
    print("=" * 60)
    
    if args.fix:
        fix_existing_config()
    elif args.show:
        show_config()
    elif args.interactive:
        configure_interactive()
    elif args.quick:
        video = args.video or "../videos/video_1.mp4"
        output = args.output or "resultado_rapido.mp4"
        quick_setup(video, output)
    else:
        print("\n💡 OPÇÕES DISPONÍVEIS:")
        print("   --interactive    Configuração passo a passo")
        print("   --quick          Setup rápido otimizado")
        print("   --fix            Corrige problemas no config.cfg")
        print("   --show           Mostra configuração atual")
        print("\n🎯 EXEMPLO DE USO:")
        print("   python simple_configure.py --quick --video ../videos/video_1.mp4")
        print("   python simple_configure.py --interactive")
        print("   python simple_configure.py --fix")

if __name__ == "__main__":
    main()