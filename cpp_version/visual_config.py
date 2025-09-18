#!/usr/bin/env python3
"""
🎮 Configurador Visual Simples - Vehicle Detection Counter
=========================================================

Interface de linha de comando interativa para configurar:
- ✅ Área de interesse (ROI) com coordenadas
- ✅ Linha de contagem
- ✅ Parâmetros de performance
- ✅ Preview das configurações

Como usar:
1. Execute: python visual_config.py
2. Siga as instruções para configurar ROI e linha
3. Use coordenadas baseadas no tamanho do vídeo
"""

import os
import configparser
import cv2
import argparse
from pathlib import Path

class VisualConfig:
    def __init__(self, video_path=None, config_path="config.cfg"):
        self.video_path = video_path or "../videos/video_1.mp4"
        self.config_path = config_path
        self.config = configparser.ConfigParser()
        
        # Informações do vídeo
        self.video_width = 0
        self.video_height = 0
        self.fps = 0
        self.total_frames = 0
        
        # Configurações
        self.roi_areas = []
        self.counting_line = None
        
        print("🎮 CONFIGURADOR VISUAL SIMPLES")
        print("=" * 50)

    def get_video_info(self):
        """Obtém informações do vídeo"""
        if not os.path.exists(self.video_path):
            print(f"❌ Vídeo não encontrado: {self.video_path}")
            return False
        
        cap = cv2.VideoCapture(self.video_path)
        if not cap.isOpened():
            print(f"❌ Erro ao abrir vídeo: {self.video_path}")
            return False
        
        self.video_width = int(cap.get(cv2.CAP_PROP_FRAME_WIDTH))
        self.video_height = int(cap.get(cv2.CAP_PROP_FRAME_HEIGHT))
        self.fps = cap.get(cv2.CAP_PROP_FPS)
        self.total_frames = int(cap.get(cv2.CAP_PROP_FRAME_COUNT))
        
        cap.release()
        
        print(f"📹 INFORMAÇÕES DO VÍDEO:")
        print(f"   📐 Resolução: {self.video_width}x{self.video_height}")
        print(f"   🎬 FPS: {self.fps:.1f}")
        print(f"   📊 Frames: {self.total_frames}")
        print(f"   ⏱️  Duração: {self.total_frames/self.fps:.1f}s")
        print()
        
        return True

    def configure_roi_interactive(self):
        """Configuração interativa de ROI"""
        print("🎯 CONFIGURAÇÃO DE ÁREA DE INTERESSE (ROI)")
        print("=" * 50)
        print("💡 Configure áreas onde detectar veículos")
        print("📐 Use coordenadas baseadas na resolução do vídeo:")
        print(f"   • X: 0 a {self.video_width}")
        print(f"   • Y: 0 a {self.video_height}")
        print()
        
        # Exemplos visuais
        print("🎨 EXEMPLOS DE ROI:")
        print(f"   • Tela toda: 0 0 {self.video_width} {self.video_height}")
        print(f"   • Metade superior: 0 0 {self.video_width} {self.video_height//2}")
        print(f"   • Centro: {self.video_width//4} {self.video_height//4} {3*self.video_width//4} {3*self.video_height//4}")
        print(f"   • Faixa horizontal: 0 {self.video_height//3} {self.video_width} {2*self.video_height//3}")
        print()
        
        while True:
            print("➕ ADICIONAR ROI:")
            roi_input = input("   Coordenadas (x1 y1 x2 y2) ou ENTER para pular: ").strip()
            
            if not roi_input:
                break
            
            try:
                coords = [int(x) for x in roi_input.split()]
                if len(coords) == 4:
                    x1, y1, x2, y2 = coords
                    
                    # Validar coordenadas
                    if (0 <= x1 < self.video_width and 0 <= y1 < self.video_height and
                        0 <= x2 < self.video_width and 0 <= y2 < self.video_height and
                        x1 < x2 and y1 < y2):
                        
                        self.roi_areas.append([x1, y1, x2, y2])
                        print(f"   ✅ ROI {len(self.roi_areas)} adicionado: ({x1},{y1}) → ({x2},{y2})")
                        
                        # Calcular área
                        area_pixels = (x2-x1) * (y2-y1)
                        area_percent = (area_pixels / (self.video_width * self.video_height)) * 100
                        print(f"      📊 Área: {area_percent:.1f}% da tela")
                        
                    else:
                        print("   ❌ Coordenadas inválidas! Verifique os limites.")
                else:
                    print("   ❌ Digite 4 números: x1 y1 x2 y2")
            except ValueError:
                print("   ❌ Digite apenas números!")
        
        print(f"\n✅ Total de ROIs configurados: {len(self.roi_areas)}")

    def configure_counting_line_interactive(self):
        """Configuração interativa da linha de contagem"""
        print("\n📏 CONFIGURAÇÃO DE LINHA DE CONTAGEM")
        print("=" * 50)
        print("💡 Configure linha para contar veículos que atravessam")
        print()
        
        # Exemplos visuais
        print("🎨 EXEMPLOS DE LINHAS:")
        print(f"   • Horizontal (meio): 0 {self.video_height//2} {self.video_width} {self.video_height//2}")
        print(f"   • Vertical (meio): {self.video_width//2} 0 {self.video_width//2} {self.video_height}")
        print(f"   • Diagonal: 0 0 {self.video_width} {self.video_height}")
        print(f"   • Horizontal (1/3): 0 {self.video_height//3} {self.video_width} {self.video_height//3}")
        print()
        
        line_input = input("📏 Coordenadas da linha (x1 y1 x2 y2) ou ENTER para linha automática: ").strip()
        
        if line_input:
            try:
                coords = [int(x) for x in line_input.split()]
                if len(coords) == 4:
                    x1, y1, x2, y2 = coords
                    
                    # Validar coordenadas
                    if (0 <= x1 <= self.video_width and 0 <= y1 <= self.video_height and
                        0 <= x2 <= self.video_width and 0 <= y2 <= self.video_height):
                        
                        self.counting_line = [x1, y1, x2, y2]
                        
                        # Calcular comprimento
                        import math
                        length = math.sqrt((x2-x1)**2 + (y2-y1)**2)
                        
                        print(f"   ✅ Linha configurada: ({x1},{y1}) → ({x2},{y2})")
                        print(f"      📏 Comprimento: {length:.0f} pixels")
                        
                        # Determinar orientação
                        if abs(x2-x1) > abs(y2-y1):
                            orientation = "Horizontal"
                        else:
                            orientation = "Vertical"
                        print(f"      🧭 Orientação: {orientation}")
                        
                    else:
                        print("   ❌ Coordenadas fora dos limites do vídeo!")
                        self.set_default_line()
                else:
                    print("   ❌ Digite 4 números: x1 y1 x2 y2")
                    self.set_default_line()
            except ValueError:
                print("   ❌ Digite apenas números!")
                self.set_default_line()
        else:
            self.set_default_line()

    def set_default_line(self):
        """Define linha padrão horizontal no meio"""
        x1, y1 = 0, self.video_height // 2
        x2, y2 = self.video_width, self.video_height // 2
        self.counting_line = [x1, y1, x2, y2]
        print(f"   🔧 Linha automática: ({x1},{y1}) → ({x2},{y2})")

    def configure_performance(self):
        """Configuração de performance"""
        print("\n⚡ CONFIGURAÇÃO DE PERFORMANCE")
        print("=" * 50)
        
        print("🎯 MODOS DE PERFORMANCE:")
        print("   1. 🐌 Máxima precisão (mais lento)")
        print("   2. ⚖️  Balanceado (recomendado)")
        print("   3. ⚡ Máxima velocidade (mais rápido)")
        print()
        
        while True:
            mode = input("Escolha o modo [1/2/3]: ").strip()
            
            if mode == "1":
                self.skip_frames = 1
                self.confidence = 0.3
                self.resize_width = 1280
                print("✅ Modo: Máxima precisão")
                break
            elif mode == "2":
                self.skip_frames = 2
                self.confidence = 0.5
                self.resize_width = 1280
                print("✅ Modo: Balanceado")
                break
            elif mode == "3":
                self.skip_frames = 3
                self.confidence = 0.7
                self.resize_width = 640
                print("✅ Modo: Máxima velocidade")
                break
            else:
                print("❌ Digite 1, 2 ou 3")

    def preview_configuration(self):
        """Mostra preview da configuração"""
        print("\n📋 PREVIEW DA CONFIGURAÇÃO")
        print("=" * 50)
        
        print(f"📹 Vídeo: {os.path.basename(self.video_path)}")
        print(f"📐 Resolução: {self.video_width}x{self.video_height}")
        print()
        
        if self.roi_areas:
            print(f"🎯 ROIs configurados: {len(self.roi_areas)}")
            for i, roi in enumerate(self.roi_areas):
                area_percent = ((roi[2]-roi[0]) * (roi[3]-roi[1])) / (self.video_width * self.video_height) * 100
                print(f"   ROI {i+1}: ({roi[0]},{roi[1]}) → ({roi[2]},{roi[3]}) - {area_percent:.1f}% da tela")
        else:
            print("🎯 ROI: Tela inteira (padrão)")
        
        print()
        if self.counting_line:
            print(f"📏 Linha de contagem: ({self.counting_line[0]},{self.counting_line[1]}) → ({self.counting_line[2]},{self.counting_line[3]})")
        else:
            print("📏 Linha: Não configurada")
        
        print()
        print(f"⚡ Performance:")
        print(f"   • Skip frames: {self.skip_frames}")
        print(f"   • Confiança: {self.confidence}")
        print(f"   • Resolução: {self.resize_width}x{int(self.resize_width * 9/16)}")

    def save_configuration(self):
        """Salva a configuração"""
        print(f"\n💾 SALVANDO CONFIGURAÇÃO EM {self.config_path}")
        print("=" * 50)
        
        # Criar seções
        sections = ['video', 'model', 'detection', 'roi', 'counting_line', 'output', 'performance']
        for section in sections:
            if not self.config.has_section(section):
                self.config.add_section(section)
        
        # Configurações básicas
        self.config.set('video', 'input_path', self.video_path)
        self.config.set('video', 'output_path', 'resultado_visual.mp4')
        self.config.set('video', 'skip_frames', str(self.skip_frames))
        self.config.set('video', 'resize_width', str(self.resize_width))
        self.config.set('video', 'resize_height', str(int(self.resize_width * 9/16)))
        
        self.config.set('model', 'model_path', 'models/yolo11n.pt')
        self.config.set('model', 'confidence_threshold', str(self.confidence))
        self.config.set('model', 'device', 'auto')
        
        self.config.set('detection', 'vehicle_classes', '2, 3, 5, 6, 7, 8')
        
        # ROIs
        if self.roi_areas:
            roi_strings = []
            for roi in self.roi_areas:
                roi_strings.append(f"{roi[0]},{roi[1]},{roi[2]},{roi[3]}")
            self.config.set('roi', 'enabled', 'true')
            self.config.set('roi', 'areas', ";".join(roi_strings))
        else:
            self.config.set('roi', 'enabled', 'false')
            self.config.set('roi', 'areas', '')
        
        # Linha de contagem
        if self.counting_line:
            self.config.set('counting_line', 'enabled', 'true')
            self.config.set('counting_line', 'start_point', f"{self.counting_line[0]}, {self.counting_line[1]}")
            self.config.set('counting_line', 'end_point', f"{self.counting_line[2]}, {self.counting_line[3]}")
            self.config.set('counting_line', 'thickness', '3')
        else:
            self.config.set('counting_line', 'enabled', 'false')
        
        self.config.set('output', 'save_video', 'true')
        self.config.set('output', 'save_report', 'true')
        
        self.config.set('performance', 'use_multithreading', 'true')
        self.config.set('performance', 'gpu_acceleration', 'true')
        
        # Salvar arquivo
        with open(self.config_path, 'w') as f:
            self.config.write(f)
        
        print(f"✅ Configuração salva: {self.config_path}")
        print(f"📊 ROIs: {len(self.roi_areas)}")
        print(f"📏 Linha: {'✓' if self.counting_line else '✗'}")
        print(f"⚡ Performance: {['Máxima precisão', 'Balanceado', 'Máxima velocidade'][self.skip_frames-1]}")

    def run_interactive(self):
        """Executa configuração interativa"""
        print("🎮 CONFIGURADOR VISUAL INTERATIVO")
        print("=" * 60)
        
        # Obter informações do vídeo
        if not self.get_video_info():
            return False
        
        # Configuração passo a passo
        print("🎯 PASSO 1: Configurar áreas de interesse")
        self.configure_roi_interactive()
        
        print("\n📏 PASSO 2: Configurar linha de contagem")
        self.configure_counting_line_interactive()
        
        print("\n⚡ PASSO 3: Configurar performance")
        self.configure_performance()
        
        # Preview
        self.preview_configuration()
        
        # Confirmar salvamento
        while True:
            save = input("\n💾 Salvar configuração? [S/n]: ").strip().lower()
            if save in ['', 's', 'sim', 'y', 'yes']:
                self.save_configuration()
                print("\n🎉 Configuração concluída!")
                print("\n🚀 Execute agora:")
                print(f"   python ultrafast_detector.py --config {self.config_path}")
                return True
            elif save in ['n', 'nao', 'não', 'no']:
                print("❌ Configuração não salva")
                return False
            else:
                print("❌ Digite S para sim ou N para não")

def main():
    parser = argparse.ArgumentParser(description='🎮 Configurador Visual Simples')
    parser.add_argument('--video', type=str, default='../videos/video_1.mp4',
                       help='Caminho do vídeo')
    parser.add_argument('--config', type=str, default='config.cfg',
                       help='Arquivo de configuração')
    parser.add_argument('--quick', action='store_true',
                       help='Configuração rápida automática')
    
    args = parser.parse_args()
    
    configurator = VisualConfig(args.video, args.config)
    
    if args.quick:
        print("⚡ CONFIGURAÇÃO RÁPIDA AUTOMÁTICA")
        if configurator.get_video_info():
            configurator.skip_frames = 3
            configurator.confidence = 0.7
            configurator.resize_width = 640
            configurator.set_default_line()
            configurator.save_configuration()
            print("\n🎉 Configuração rápida concluída!")
    else:
        configurator.run_interactive()

if __name__ == "__main__":
    main()