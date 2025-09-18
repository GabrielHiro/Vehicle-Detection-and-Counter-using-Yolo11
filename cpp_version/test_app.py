#!/usr/bin/env python3
"""
Script de teste para facilitar o uso da aplicação C++ de contagem de veículos.
Automatiza o download do modelo YOLO e conversão para ONNX.
"""

import os
import sys
import subprocess
import urllib.request
from pathlib import Path

class VehicleDetectionTester:
    def __init__(self):
        self.script_dir = Path(__file__).parent
        self.models_dir = self.script_dir / "models"
        self.build_dir = self.script_dir / "build"
        self.executable = self.build_dir / "VehicleDetectionCounter"
        
    def check_dependencies(self):
        """Verifica se as dependências estão instaladas"""
        try:
            import ultralytics
            import onnx
            print("✅ Dependências Python encontradas")
            return True
        except ImportError as e:
            print(f"❌ Dependência faltando: {e}")
            print("Instale com: pip install ultralytics onnx")
            return False
    
    def create_directories(self):
        """Cria diretórios necessários"""
        self.models_dir.mkdir(exist_ok=True)
        print(f"✅ Diretório de modelos criado: {self.models_dir}")
    
    def download_yolo_model(self):
        """Baixa modelo YOLO11 se não existir"""
        model_path = self.models_dir / "yolo11n.pt"
        
        if model_path.exists():
            print(f"✅ Modelo já existe: {model_path}")
            return str(model_path)
        
        print("📥 Baixando modelo YOLO11n...")
        try:
            from ultralytics import YOLO
            model = YOLO('yolo11n.pt')  # Baixa automaticamente
            
            # Move para o diretório de modelos
            if Path('yolo11n.pt').exists():
                Path('yolo11n.pt').rename(model_path)
                
            print(f"✅ Modelo baixado: {model_path}")
            return str(model_path)
        except Exception as e:
            print(f"❌ Erro ao baixar modelo: {e}")
            return None
    
    def convert_to_onnx(self, model_path):
        """Converte modelo para ONNX"""
        onnx_path = self.models_dir / "yolo11n.onnx"
        
        if onnx_path.exists():
            print(f"✅ Modelo ONNX já existe: {onnx_path}")
            return str(onnx_path)
        
        print("🔄 Convertendo para ONNX...")
        try:
            from ultralytics import YOLO
            model = YOLO(model_path)
            model.export(format='onnx', imgsz=640)
            
            # Move para o diretório correto
            current_onnx = Path(model_path).with_suffix('.onnx')
            if current_onnx.exists():
                current_onnx.rename(onnx_path)
            
            print(f"✅ Modelo ONNX criado: {onnx_path}")
            return str(onnx_path)
        except Exception as e:
            print(f"❌ Erro na conversão: {e}")
            return None
    
    def check_build(self):
        """Verifica se a aplicação está compilada"""
        if self.executable.exists():
            print(f"✅ Executável encontrado: {self.executable}")
            return True
        else:
            print(f"❌ Executável não encontrado: {self.executable}")
            print("Execute 'make' ou 'cmake --build build' para compilar")
            return False
    
    def run_with_video(self, video_path, model_path):
        """Executa a aplicação com um vídeo"""
        if not Path(video_path).exists():
            print(f"❌ Vídeo não encontrado: {video_path}")
            return False
        
        cmd = [
            str(self.executable),
            "--input", video_path,
            "--model", model_path,
            "--confidence", "0.5",
            "--output", "output_results.txt"
        ]
        
        print(f"🚀 Executando: {' '.join(cmd)}")
        try:
            subprocess.run(cmd, cwd=self.script_dir)
            return True
        except Exception as e:
            print(f"❌ Erro na execução: {e}")
            return False
    
    def test_with_sample_video(self):
        """Testa com vídeo de exemplo se disponível"""
        # Procura por vídeos de teste
        test_videos = []
        
        # Verifica pasta test videos
        test_dir = self.script_dir.parent / "test videos"
        if test_dir.exists():
            for ext in ['*.mp4', '*.avi', '*.mov']:
                test_videos.extend(test_dir.glob(ext))
        
        # Verifica pasta atual
        for ext in ['*.mp4', '*.avi', '*.mov']:
            test_videos.extend(self.script_dir.glob(ext))
        
        if test_videos:
            video_path = test_videos[0]
            print(f"🎥 Vídeo de teste encontrado: {video_path}")
            return str(video_path)
        else:
            print("ℹ️  Nenhum vídeo de teste encontrado")
            print("Coloque um arquivo de vídeo (.mp4, .avi, .mov) na pasta para testar")
            return None
    
    def run_full_test(self):
        """Executa teste completo"""
        print("🔧 Iniciando teste da aplicação de contagem de veículos...")
        print("=" * 60)
        
        # 1. Verificar dependências
        if not self.check_dependencies():
            return False
        
        # 2. Criar diretórios
        self.create_directories()
        
        # 3. Baixar modelo
        model_path = self.download_yolo_model()
        if not model_path:
            return False
        
        # 4. Converter para ONNX
        onnx_path = self.convert_to_onnx(model_path)
        if not onnx_path:
            return False
        
        # 5. Verificar build
        if not self.check_build():
            return False
        
        # 6. Testar com vídeo se disponível
        video_path = self.test_with_sample_video()
        if video_path:
            success = self.run_with_video(video_path, onnx_path)
            if success:
                print("\n✅ Teste concluído com sucesso!")
                print("🎯 Use a interface para selecionar ROI e começar a contagem")
            return success
        else:
            print("\n✅ Setup concluído!")
            print(f"🎯 Para testar, execute:")
            print(f"   {self.executable} --input SEU_VIDEO.mp4 --model {onnx_path}")
            return True
    
    def show_usage(self):
        """Mostra instruções de uso"""
        print("🚗 Vehicle Detection Counter - Guia de Uso")
        print("=" * 50)
        print("\n1. Para testar automaticamente:")
        print("   python test_app.py")
        print("\n2. Para usar com seu próprio vídeo:")
        print(f"   {self.executable} --input video.mp4 --model models/yolo11n.onnx")
        print("\n3. Opções disponíveis:")
        print("   --confidence 0.5    # Confiança mínima (0.1-0.9)")
        print("   --output result.txt # Arquivo de saída")
        print("   --help             # Ajuda completa")
        print("\n4. Como usar a interface:")
        print("   - Clique para criar pontos do polígono ROI")
        print("   - Pressione ENTER para confirmar ROI")
        print("   - Pressione SPACE para pausar/retomar")
        print("   - Pressione ESC para sair")

def main():
    if len(sys.argv) > 1 and sys.argv[1] == "--help":
        tester = VehicleDetectionTester()
        tester.show_usage()
        return
    
    tester = VehicleDetectionTester()
    tester.run_full_test()

if __name__ == "__main__":
    main()