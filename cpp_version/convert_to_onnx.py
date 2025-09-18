# Script para converter modelo YOLO11 para ONNX

from ultralytics import YOLO
import sys
import os

def convert_to_onnx(model_path, output_path=None):
    """
    Converte modelo YOLO11 (.pt) para formato ONNX
    
    Args:
        model_path: Caminho para o modelo .pt
        output_path: Caminho de saída (opcional)
    """
    try:
        # Carrega o modelo
        model = YOLO(model_path)
        
        # Define caminho de saída
        if output_path is None:
            base_name = os.path.splitext(model_path)[0]
            output_path = f"{base_name}.onnx"
        
        print(f"Convertendo {model_path} para ONNX...")
        
        # Exporta para ONNX com configurações para OpenCV 4.2.0
        model.export(
            format='onnx',
            imgsz=640,  # Tamanho da imagem
            optimize=False,  # Desabilitar otimizações para compatibilidade
            half=False,  # Usar FP32 para compatibilidade
            dynamic=False,  # Tamanho fixo para melhor performance
            simplify=False,  # Não simplificar para manter compatibilidade
            opset=11  # OpenCV 4.2.0 tem melhor suporte para opset 11
        )
        
        # Verifica se o arquivo foi criado
        expected_output = model_path.replace('.pt', '.onnx')
        if os.path.exists(expected_output):
            if output_path != expected_output:
                os.rename(expected_output, output_path)
            print(f"✅ Conversão concluída: {output_path}")
            print(f"📊 Tamanho do arquivo: {os.path.getsize(output_path) / 1024 / 1024:.2f} MB")
            return True
        else:
            print("❌ Erro: Arquivo ONNX não foi criado")
            return False
            
    except Exception as e:
        print(f"❌ Erro durante a conversão: {e}")
        return False

def main():
    if len(sys.argv) < 2:
        print("Uso: python convert_to_onnx.py <modelo.pt> [saida.onnx]")
        print("Exemplo: python convert_to_onnx.py yolo11n.pt")
        print("Exemplo: python convert_to_onnx.py yolo11n.pt modelo_otimizado.onnx")
        sys.exit(1)
    
    model_path = sys.argv[1]
    output_path = sys.argv[2] if len(sys.argv) > 2 else None
    
    if not os.path.exists(model_path):
        print(f"❌ Erro: Arquivo não encontrado: {model_path}")
        sys.exit(1)
    
    if not model_path.endswith('.pt'):
        print(f"❌ Erro: Arquivo deve ter extensão .pt")
        sys.exit(1)
    
    success = convert_to_onnx(model_path, output_path)
    sys.exit(0 if success else 1)

if __name__ == "__main__":
    main()