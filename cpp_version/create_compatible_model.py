#!/usr/bin/env python3
"""
Script para criar modelo YOLO compatível com OpenCV 4.2.0
"""

def create_simple_onnx():
    """
    Cria um modelo ONNX simples para testar a compatibilidade
    """
    try:
        # Método 1: Tentar com YOLOv5 PyTorch Hub
        print("Tentando YOLOv5...")
        import torch
        
        # Baixar YOLOv5s
        model = torch.hub.load('ultralytics/yolov5', 'yolov5s', pretrained=True, trust_repo=True)
        
        # Configurar para CPU
        model.cpu()
        model.eval()
        
        # Criar input dummy
        dummy_input = torch.randn(1, 3, 640, 640)
        
        # Exportar para ONNX
        torch.onnx.export(
            model, 
            dummy_input, 
            "models/yolov5s_simple.onnx",
            export_params=True,
            opset_version=11,
            do_constant_folding=False,
            input_names=['images'],
            output_names=['output'],
            dynamic_axes={'images': {0: 'batch_size'}, 'output': {0: 'batch_size'}}
        )
        
        print("✅ YOLOv5s simples criado: models/yolov5s_simple.onnx")
        return True
        
    except Exception as e:
        print(f"❌ Erro com YOLOv5: {e}")
        return False

def download_pretrained_onnx():
    """
    Baixa modelo ONNX pré-treinado compatível
    """
    try:
        import urllib.request
        import os
        
        # URLs de modelos compatíveis
        models = {
            "yolov5s_opencv.onnx": "https://github.com/opencv/opencv_zoo/raw/main/models/object_detection_yolo/yolo/yolov5s.onnx"
        }
        
        for name, url in models.items():
            output_path = f"models/{name}"
            if not os.path.exists(output_path):
                print(f"Baixando {name}...")
                urllib.request.urlretrieve(url, output_path)
                print(f"✅ {name} baixado")
                return output_path
        
        return None
        
    except Exception as e:
        print(f"❌ Erro no download: {e}")
        return None

if __name__ == "__main__":
    import os
    
    # Criar pasta models se não existir
    os.makedirs("models", exist_ok=True)
    
    print("🔧 Criando modelo compatível com OpenCV 4.2.0...")
    
    # Tentar criar modelo simples
    if create_simple_onnx():
        print("✅ Modelo criado com sucesso!")
    else:
        print("⚠️ Tentando download de modelo pré-compatível...")
        if download_pretrained_onnx():
            print("✅ Modelo baixado com sucesso!")
        else:
            print("❌ Falha em todas as tentativas")
            print("💡 Sugestão: Atualize o OpenCV para versão 4.5+ para melhor compatibilidade ONNX")