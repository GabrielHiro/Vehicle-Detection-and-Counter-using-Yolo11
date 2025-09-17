import os
import argparse
from collections import defaultdict

os.environ['KMP_DUPLICATE_LIB_OK'] = 'TRUE'

import cv2
import torch
from ultralytics import YOLO


def parse_args():
    parser = argparse.ArgumentParser(description='Vehicle Detection & Counting with YOLOv11 (optimized)')
    parser.add_argument('--source', type=str, default='./test videos/test video_1.mp4', help='caminho do vídeo de entrada')
    parser.add_argument('--weights', type=str, default=None, help='caminho para pesos YOLO11 (ex: yolo11n.pt). Se None, tenta auto-seleção')
    parser.add_argument('--output', type=str, default='output_video.mp4', help='arquivo de vídeo de saída')
    parser.add_argument('--imgsz', type=int, default=640, help='tamanho da imagem de inferência')
    parser.add_argument('--conf', type=float, default=0.35, help='limiar de confiança')
    parser.add_argument('--iou', type=float, default=0.5, help='limiar IoU NMS')
    parser.add_argument('--max-det', type=int, default=100, help='número máximo de detecções por imagem')
    parser.add_argument('--classes', type=int, nargs='*', default=[1, 2, 3, 5, 6, 7], help='IDs COCO a rastrear')
    parser.add_argument('--device', type=str, default='auto', choices=['auto', 'cpu', 'cuda'], help='dispositivo')
    parser.add_argument('--half', action='store_true', help='usar FP16 (ativo automaticamente em CUDA se não especificado)')
    parser.add_argument('--vid-stride', type=int, default=1, help='pular frames (1 = processar todos)')
    parser.add_argument('--line-y', type=int, default=430, help='posição da linha vermelha em Y')
    parser.add_argument('--show', action='store_true', help='exibir janela com preview (mais lento)')
    parser.add_argument('--tracker', type=str, default='bytetrack.yaml', help='arquivo de tracker do Ultralytics (bytetrack.yaml/botsort.yaml)')
    parser.add_argument('--max-frames', type=int, default=None, help='limitar processamento a N frames (debug)')
    return parser.parse_args()


def auto_select_weights() -> str:
    # Prefira modelos menores para velocidade; usa o primeiro que existir localmente
    candidates = ['yolo11n.pt', 'yolo11s.pt', 'yolo11m.pt', 'yolo11l.pt']
    for w in candidates:
        if os.path.exists(w):
            return w
    # Se nenhum encontrado, mantenha padrão "l" por compatibilidade antiga (pode baixar automaticamente se suportado)
    return 'yolo11l.pt'


def get_device(user_choice: str) -> str:
    if user_choice == 'cpu':
        return 'cpu'
    if user_choice == 'cuda':
        return 'cuda' if torch.cuda.is_available() else 'cpu'
    # auto
    if torch.cuda.is_available():
        return 'cuda'
    return 'cpu'


def main():
    args = parse_args()

    # OpenCV otimizações leves
    cv2.setUseOptimized(True)
    try:
        cv2.setNumThreads(max(1, os.cpu_count() // 2))
    except Exception:
        pass

    device = get_device(args.device)
    use_half = args.half or (device == 'cuda')

    # Carrega modelo
    weights = args.weights or auto_select_weights()
    model = YOLO(weights)
    class_list = model.names

    # VideoCapture
    cap = cv2.VideoCapture(args.source)
    if not cap.isOpened():
        raise FileNotFoundError(f'Não foi possível abrir o vídeo: {args.source}')

    # Propriedades do vídeo
    frame_width = int(cap.get(cv2.CAP_PROP_FRAME_WIDTH))
    frame_height = int(cap.get(cv2.CAP_PROP_FRAME_HEIGHT))
    fps = cap.get(cv2.CAP_PROP_FPS)
    try:
        fps = float(fps)
    except Exception:
        fps = 30.0
    if fps <= 0 or fps != fps:  # NaN ou zero
        fps = 30.0

    # Writer de saída
    output_path = args.output
    fourcc = cv2.VideoWriter_fourcc(*'mp4v')
    out = cv2.VideoWriter(output_path, fourcc, fps, (frame_width, frame_height))

    line_y_red = args.line_y

    class_counts = defaultdict(int)
    crossed_ids = set()

    frame_idx = 0

    # Loop principal
    # Em modo CUDA, half-precision é útil; use torch.inference_mode para evitar gradientes
    with torch.inference_mode():
        while cap.isOpened():
            ret, frame = cap.read()
            if not ret:
                break

            frame_idx += 1
            if args.vid_stride > 1 and (frame_idx % args.vid_stride != 0):
                # Ainda assim escrevemos frame original para manter duração, mas sem atualização de contagem
                out.write(frame)
                if args.show:
                    cv2.imshow('YOLO Object Tracking and Counting', frame)
                    if cv2.waitKey(1) & 0xFF == ord('q'):
                        break
                if args.max_frames and frame_idx >= args.max_frames:
                    break
                continue

            # Rastreamento YOLO
            results = model.track(
                frame,
                persist=True,
                classes=args.classes,
                device=device,
                half=use_half,
                imgsz=args.imgsz,
                conf=args.conf,
                iou=args.iou,
                max_det=args.max_det,
                tracker=args.tracker,
                verbose=False,
            )

            # Linha vermelha (sempre desenhar)
            cv2.line(frame, (690, line_y_red), (1130, line_y_red), (0, 0, 255), 3)
            cv2.putText(frame, 'Red Line', (690, line_y_red - 10), cv2.FONT_HERSHEY_SIMPLEX, 0.5, (255, 255, 255), 1, cv2.LINE_AA)

            if results and results[0].boxes is not None and len(results[0].boxes) > 0:
                boxes = results[0].boxes.xyxy.cpu()
                track_ids = results[0].boxes.id.int().cpu().tolist() if results[0].boxes.id is not None else [None] * len(boxes)
                class_indices = results[0].boxes.cls.int().cpu().tolist()

                # Percorre detecções
                for box, track_id, class_idx in zip(boxes, track_ids, class_indices):
                    x1, y1, x2, y2 = map(int, box)
                    cx = (x1 + x2) // 2
                    cy = (y1 + y2) // 2
                    class_name = class_list[int(class_idx)]

                    # Desenho
                    cv2.circle(frame, (cx, cy), 4, (0, 0, 255), -1)
                    label = f"ID: {track_id} {class_name}" if track_id is not None else f"{class_name}"
                    cv2.putText(frame, label, (x1, max(0, y1 - 10)), cv2.FONT_HERSHEY_SIMPLEX, 0.5, (0, 255, 0), 2)
                    cv2.rectangle(frame, (x1, y1), (x2, y2), (0, 255, 0), 2)

                    # Contagem na linha vermelha (apenas quando cruza)
                    if cy > line_y_red and track_id is not None and track_id not in crossed_ids:
                        crossed_ids.add(track_id)
                        class_counts[class_name] += 1

            # Overlay de contagem
            y_offset = 30
            for class_name, count in class_counts.items():
                cv2.putText(frame, f"{class_name}: {count}", (50, y_offset), cv2.FONT_HERSHEY_SIMPLEX, 0.8, (0, 255, 0), 2)
                y_offset += 30

            # Escreve e (opcional) mostra
            out.write(frame)
            if args.show:
                cv2.imshow('YOLO Object Tracking and Counting', frame)
                if cv2.waitKey(1) & 0xFF == ord('q'):
                    break

            # Limite de frames para debug/benchmark curto
            if args.max_frames and frame_idx >= args.max_frames:
                break

    # Libera recursos
    cap.release()
    out.release()
    if args.show:
        cv2.destroyAllWindows()
    print(f"Processed video saved as {output_path}")


if __name__ == '__main__':
    main()
