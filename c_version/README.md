# Detector e Contador de Veículos em C

Este projeto é uma implementação em C puro do sistema de detecção e contagem de veículos, originalmente desenvolvido em C++.

## Estrutura do Projeto

O projeto está organizado da seguinte forma:

```
c_version/
├── include/           # Arquivos de cabeçalho
│   ├── detector.h     # Interface do detector de veículos
│   ├── gui.h          # Interface gráfica GTK
│   ├── tracker.h      # Rastreador de objetos
│   └── video_processor.h # Processador de vídeo
├── src/               # Código-fonte
│   ├── detector.c     # Implementação do detector
│   ├── gui.c          # Implementação da interface GTK
│   ├── gui_main.c     # Ponto de entrada da versão GUI
│   ├── main.c         # Ponto de entrada da versão CLI
│   ├── tracker.c      # Implementação do rastreador
│   └── video_processor.c # Implementação do processador de vídeo
├── bin/               # Executáveis compilados
└── build/             # Arquivos intermediários de compilação
```

## Requisitos

Para compilar e executar este projeto, você precisa:

- GCC (GNU Compiler Collection)
- OpenCV (versão compatível com a API C)
- GTK+ 3.0 (para a interface gráfica)

## Compilação

Para compilar o projeto:

```bash
make
```

Isso gerará dois executáveis:
- `bin/vehicle_detector`: Versão de linha de comando
- `bin/vehicle_detector_gui`: Versão com interface gráfica

## Uso

### Versão CLI

```bash
./bin/vehicle_detector --input video.mp4 --output resultado.avi --model modelo.weights --conf 0.5
```

### Versão GUI

```bash
./bin/vehicle_detector_gui
```

## Nota sobre Compatibilidade

Este projeto foi projetado para usar a API C do OpenCV. No entanto, as versões mais recentes do OpenCV (4.x+) não oferecem suporte completo à API C e requerem C++11. Para usar este projeto com OpenCV 4.x+, seria necessário:

1. Converter o código para C++ ou
2. Usar uma versão mais antiga do OpenCV (2.x ou 3.x) que ainda suporte totalmente a API C

## Funcionalidades

- Detecção de veículos usando algoritmos de visão computacional
- Rastreamento de objetos usando algoritmo SORT
- Contagem de veículos que cruzam uma linha definida
- Interface gráfica para configuração de parâmetros
- Geração de vídeo com resultados da detecção

## Limitações Atuais

- A implementação atual é simplificada e não inclui todas as funcionalidades da versão C++
- A detecção baseada em YOLO foi substituída por uma abordagem mais simples devido às limitações da API C
- A compatibilidade com versões recentes do OpenCV é limitada