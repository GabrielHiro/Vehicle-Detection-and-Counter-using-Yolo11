#!/usr/bin/env python3
"""
🎨 Interface Tkinter Drag & Drop - Vehicle Detection Counter
===========================================================

Interface gráfica moderna com Tkinter para configurar:
- ✅ Arrastar e soltar para selecionar área (ROI)
- ✅ Linha de contagem interativa
- ✅ Preview do vídeo
- ✅ Configurações em tempo real
- ✅ Funciona em qualquer sistema

Controles:
- Clique e arraste: Área de interesse
- Shift + arrastar: Linha de contagem
- Botão direito: Menu de contexto
"""

import tkinter as tk
from tkinter import ttk, filedialog, messagebox
import cv2
import numpy as np
from PIL import Image, ImageTk
import configparser
import os
import threading
import time

class TkinterConfigurator:
    def __init__(self):
        self.root = tk.Tk()
        self.root.title("🎨 Configurador Drag & Drop - Vehicle Detection")
        self.root.geometry("1400x900")
        self.root.configure(bg='#2b2b2b')
        
        # Variáveis
        self.video_path = ""
        self.config_path = "config.cfg"
        self.cap = None
        self.current_frame = None
        self.original_frame = None
        
        # Estados da interface
        self.drawing = False
        self.mode = tk.StringVar(value="roi")
        self.start_x = 0
        self.start_y = 0
        
        # Seleções
        self.roi_areas = []
        self.counting_line = None
        self.temp_rect = None
        self.temp_line = None
        
        # Configuração
        self.config = configparser.ConfigParser()
        
        # Canvas para vídeo
        self.canvas_width = 800
        self.canvas_height = 600
        
        self.setup_ui()
        self.load_default_config()
        
        print("🎨 Interface Tkinter carregada!")

    def setup_ui(self):
        """Configura a interface do usuário"""
        
        # Frame principal
        main_frame = ttk.Frame(self.root, padding="10")
        main_frame.grid(row=0, column=0, sticky=(tk.W, tk.E, tk.N, tk.S))
        
        # Frame superior - Controles
        control_frame = ttk.LabelFrame(main_frame, text="🎮 Controles", padding="10")
        control_frame.grid(row=0, column=0, columnspan=2, sticky=(tk.W, tk.E), pady=(0, 10))
        
        # Seleção de vídeo
        ttk.Button(control_frame, text="📹 Selecionar Vídeo", 
                  command=self.select_video).grid(row=0, column=0, padx=(0, 10))
        
        self.video_label = ttk.Label(control_frame, text="Nenhum vídeo selecionado")
        self.video_label.grid(row=0, column=1, padx=(0, 20))
        
        # Modos de seleção
        ttk.Label(control_frame, text="Modo:").grid(row=0, column=2, padx=(0, 5))
        
        mode_frame = ttk.Frame(control_frame)
        mode_frame.grid(row=0, column=3, padx=(0, 20))
        
        ttk.Radiobutton(mode_frame, text="🎯 ROI", variable=self.mode, 
                       value="roi").grid(row=0, column=0, padx=(0, 10))
        ttk.Radiobutton(mode_frame, text="📏 Linha", variable=self.mode, 
                       value="line").grid(row=0, column=1)
        
        # Botões de ação
        action_frame = ttk.Frame(control_frame)
        action_frame.grid(row=0, column=4, padx=(20, 0))
        
        ttk.Button(action_frame, text="🔄 Resetar", 
                  command=self.reset_selections).grid(row=0, column=0, padx=(0, 5))
        ttk.Button(action_frame, text="💾 Salvar", 
                  command=self.save_config).grid(row=0, column=1, padx=(0, 5))
        ttk.Button(action_frame, text="▶️ Testar", 
                  command=self.test_config).grid(row=0, column=2)
        
        # Frame do vídeo
        video_frame = ttk.LabelFrame(main_frame, text="📹 Preview do Vídeo", padding="5")
        video_frame.grid(row=1, column=0, sticky=(tk.W, tk.E, tk.N, tk.S), pady=(0, 10))
        
        # Canvas para exibir vídeo
        self.video_canvas = tk.Canvas(video_frame, width=self.canvas_width, 
                                     height=self.canvas_height, bg='black')
        self.video_canvas.pack()
        
        # Bind eventos do mouse
        self.video_canvas.bind("<Button-1>", self.on_click)
        self.video_canvas.bind("<B1-Motion>", self.on_drag)
        self.video_canvas.bind("<ButtonRelease-1>", self.on_release)
        self.video_canvas.bind("<Button-3>", self.on_right_click)
        
        # Frame de configurações
        config_frame = ttk.LabelFrame(main_frame, text="⚙️ Configurações", padding="10")
        config_frame.grid(row=1, column=1, sticky=(tk.W, tk.E, tk.N, tk.S), padx=(10, 0))
        
        # Lista de ROIs
        ttk.Label(config_frame, text="🎯 Áreas de Interesse:").grid(row=0, column=0, sticky=tk.W, pady=(0, 5))
        
        self.roi_listbox = tk.Listbox(config_frame, height=6, width=30)
        self.roi_listbox.grid(row=1, column=0, columnspan=2, sticky=(tk.W, tk.E), pady=(0, 10))
        
        roi_buttons = ttk.Frame(config_frame)
        roi_buttons.grid(row=2, column=0, columnspan=2, sticky=(tk.W, tk.E), pady=(0, 15))
        
        ttk.Button(roi_buttons, text="❌ Remover ROI", 
                  command=self.remove_roi).grid(row=0, column=0, padx=(0, 5))
        ttk.Button(roi_buttons, text="✏️ Editar ROI", 
                  command=self.edit_roi).grid(row=0, column=1)
        
        # Configurações da linha
        ttk.Label(config_frame, text="📏 Linha de Contagem:").grid(row=3, column=0, sticky=tk.W, pady=(0, 5))
        
        self.line_info = ttk.Label(config_frame, text="Nenhuma linha definida")
        self.line_info.grid(row=4, column=0, columnspan=2, sticky=tk.W, pady=(0, 10))
        
        # Configurações avançadas
        ttk.Separator(config_frame, orient='horizontal').grid(row=5, column=0, columnspan=2, 
                                                             sticky=(tk.W, tk.E), pady=10)
        
        ttk.Label(config_frame, text="🛠️ Configurações Avançadas:").grid(row=6, column=0, sticky=tk.W)
        
        # Confiança
        ttk.Label(config_frame, text="Confiança:").grid(row=7, column=0, sticky=tk.W, pady=(5, 0))
        self.confidence_var = tk.DoubleVar(value=0.5)
        confidence_scale = ttk.Scale(config_frame, from_=0.1, to=0.9, 
                                   variable=self.confidence_var, orient='horizontal')
        confidence_scale.grid(row=8, column=0, columnspan=2, sticky=(tk.W, tk.E), pady=(0, 5))
        
        self.confidence_label = ttk.Label(config_frame, text="0.5")
        self.confidence_label.grid(row=9, column=0, sticky=tk.W)
        
        # Skip frames
        ttk.Label(config_frame, text="Pular Frames:").grid(row=10, column=0, sticky=tk.W, pady=(5, 0))
        self.skip_frames_var = tk.IntVar(value=1)
        skip_frames_scale = ttk.Scale(config_frame, from_=1, to=10, 
                                    variable=self.skip_frames_var, orient='horizontal')
        skip_frames_scale.grid(row=11, column=0, columnspan=2, sticky=(tk.W, tk.E), pady=(0, 5))
        
        self.skip_label = ttk.Label(config_frame, text="1")
        self.skip_label.grid(row=12, column=0, sticky=tk.W)
        
        # Bind para atualizar labels
        self.confidence_var.trace('w', self.update_confidence_label)
        self.skip_frames_var.trace('w', self.update_skip_label)
        
        # Status bar
        self.status_var = tk.StringVar(value="Pronto para configurar")
        status_bar = ttk.Label(main_frame, textvariable=self.status_var, 
                              relief=tk.SUNKEN, anchor=tk.W)
        status_bar.grid(row=2, column=0, columnspan=2, sticky=(tk.W, tk.E), pady=(10, 0))
        
        # Configurar grid weights
        self.root.columnconfigure(0, weight=1)
        self.root.rowconfigure(0, weight=1)
        main_frame.columnconfigure(0, weight=2)
        main_frame.columnconfigure(1, weight=1)
        main_frame.rowconfigure(1, weight=1)

    def update_confidence_label(self, *args):
        """Atualiza label de confiança"""
        self.confidence_label.config(text=f"{self.confidence_var.get():.1f}")

    def update_skip_label(self, *args):
        """Atualiza label de skip frames"""
        self.skip_label.config(text=str(self.skip_frames_var.get()))

    def select_video(self):
        """Seleciona vídeo para configuração"""
        file_path = filedialog.askopenfilename(
            title="Selecionar Vídeo",
            filetypes=[
                ("Vídeos", "*.mp4 *.avi *.mov *.mkv"),
                ("Todos os arquivos", "*.*")
            ]
        )
        
        if file_path:
            self.video_path = file_path
            self.video_label.config(text=os.path.basename(file_path))
            self.load_video()
            self.status_var.set(f"Vídeo carregado: {os.path.basename(file_path)}")

    def load_video(self):
        """Carrega o vídeo"""
        if not self.video_path:
            return
        
        self.cap = cv2.VideoCapture(self.video_path)
        if self.cap.isOpened():
            ret, frame = self.cap.read()
            if ret:
                self.original_frame = frame
                self.display_frame(frame)
                print(f"✅ Vídeo carregado: {frame.shape}")

    def display_frame(self, frame):
        """Exibe frame no canvas"""
        # Redimensionar frame para canvas
        height, width = frame.shape[:2]
        
        # Calcular scale mantendo aspect ratio
        scale_w = self.canvas_width / width
        scale_h = self.canvas_height / height
        scale = min(scale_w, scale_h)
        
        new_width = int(width * scale)
        new_height = int(height * scale)
        
        # Redimensionar
        resized_frame = cv2.resize(frame, (new_width, new_height))
        
        # Converter para RGB
        rgb_frame = cv2.cvtColor(resized_frame, cv2.COLOR_BGR2RGB)
        
        # Converter para PIL
        pil_image = Image.fromarray(rgb_frame)
        self.photo = ImageTk.PhotoImage(pil_image)
        
        # Limpar canvas e adicionar imagem
        self.video_canvas.delete("all")
        
        # Centralizar imagem
        x_offset = (self.canvas_width - new_width) // 2
        y_offset = (self.canvas_height - new_height) // 2
        
        self.video_canvas.create_image(x_offset, y_offset, anchor=tk.NW, image=self.photo)
        
        # Armazenar escala para conversão de coordenadas
        self.scale = scale
        self.x_offset = x_offset
        self.y_offset = y_offset
        self.display_width = new_width
        self.display_height = new_height
        
        # Redesenhar seleções
        self.redraw_selections()

    def coords_to_original(self, x, y):
        """Converte coordenadas do canvas para coordenadas originais"""
        # Ajustar offset
        x_adj = x - self.x_offset
        y_adj = y - self.y_offset
        
        # Converter escala
        orig_x = int(x_adj / self.scale)
        orig_y = int(y_adj / self.scale)
        
        return orig_x, orig_y

    def coords_to_display(self, orig_x, orig_y):
        """Converte coordenadas originais para coordenadas do canvas"""
        x = int(orig_x * self.scale) + self.x_offset
        y = int(orig_y * self.scale) + self.y_offset
        return x, y

    def on_click(self, event):
        """Evento de clique do mouse"""
        if not hasattr(self, 'scale'):
            return
        
        self.drawing = True
        self.start_x = event.x
        self.start_y = event.y
        
        # Verificar se clique está dentro da imagem
        if (self.x_offset <= event.x <= self.x_offset + self.display_width and
            self.y_offset <= event.y <= self.y_offset + self.display_height):
            
            if self.mode.get() == "roi":
                self.temp_rect = self.video_canvas.create_rectangle(
                    event.x, event.y, event.x, event.y, 
                    outline='green', width=2
                )
            elif self.mode.get() == "line":
                self.temp_line = self.video_canvas.create_line(
                    event.x, event.y, event.x, event.y,
                    fill='red', width=3
                )

    def on_drag(self, event):
        """Evento de arrastar do mouse"""
        if not self.drawing or not hasattr(self, 'scale'):
            return
        
        if self.mode.get() == "roi" and self.temp_rect:
            self.video_canvas.coords(self.temp_rect, 
                                   self.start_x, self.start_y, event.x, event.y)
        elif self.mode.get() == "line" and self.temp_line:
            self.video_canvas.coords(self.temp_line,
                                   self.start_x, self.start_y, event.x, event.y)

    def on_release(self, event):
        """Evento de soltar botão do mouse"""
        if not self.drawing or not hasattr(self, 'scale'):
            return
        
        self.drawing = False
        
        # Verificar se está dentro da área da imagem
        if not (self.x_offset <= event.x <= self.x_offset + self.display_width and
                self.y_offset <= event.y <= self.y_offset + self.display_height):
            return
        
        if self.mode.get() == "roi":
            # Validar tamanho mínimo do ROI
            if abs(event.x - self.start_x) > 20 and abs(event.y - self.start_y) > 20:
                # Converter para coordenadas originais
                x1, y1 = self.coords_to_original(self.start_x, self.start_y)
                x2, y2 = self.coords_to_original(event.x, event.y)
                
                # Garantir que x1,y1 seja canto superior esquerdo
                roi = [min(x1, x2), min(y1, y2), max(x1, x2), max(y1, y2)]
                self.roi_areas.append(roi)
                
                # Atualizar lista
                self.update_roi_list()
                self.status_var.set(f"ROI adicionado: {roi}")
                print(f"✅ ROI adicionado: {roi}")
            
            if self.temp_rect:
                self.video_canvas.delete(self.temp_rect)
                self.temp_rect = None
        
        elif self.mode.get() == "line":
            # Converter para coordenadas originais
            x1, y1 = self.coords_to_original(self.start_x, self.start_y)
            x2, y2 = self.coords_to_original(event.x, event.y)
            
            self.counting_line = [x1, y1, x2, y2]
            self.update_line_info()
            self.status_var.set(f"Linha de contagem definida")
            print(f"✅ Linha definida: {self.counting_line}")
            
            if self.temp_line:
                self.video_canvas.delete(self.temp_line)
                self.temp_line = None
        
        # Redesenhar seleções permanentes
        self.redraw_selections()

    def on_right_click(self, event):
        """Menu de contexto"""
        menu = tk.Menu(self.root, tearoff=0)
        menu.add_command(label="🔄 Resetar Tudo", command=self.reset_selections)
        menu.add_command(label="❌ Remover Última Seleção", command=self.remove_last_selection)
        menu.add_separator()
        menu.add_command(label="💾 Salvar Configuração", command=self.save_config)
        
        try:
            menu.tk_popup(event.x_root, event.y_root)
        finally:
            menu.grab_release()

    def redraw_selections(self):
        """Redesenha todas as seleções no canvas"""
        if not hasattr(self, 'scale'):
            return
        
        # Limpar seleções antigas (exceto imagem)
        for item in self.video_canvas.find_all():
            tags = self.video_canvas.gettags(item)
            if 'selection' in tags:
                self.video_canvas.delete(item)
        
        # Desenhar ROIs
        for i, roi in enumerate(self.roi_areas):
            x1, y1 = self.coords_to_display(roi[0], roi[1])
            x2, y2 = self.coords_to_display(roi[2], roi[3])
            
            rect = self.video_canvas.create_rectangle(
                x1, y1, x2, y2,
                outline='green', width=2, tags='selection'
            )
            
            # Label do ROI
            self.video_canvas.create_text(
                x1, y1 - 10, text=f"ROI {i+1}",
                fill='white', font=('Arial', 8, 'bold'),
                tags='selection'
            )
        
        # Desenhar linha de contagem
        if self.counting_line:
            x1, y1 = self.coords_to_display(self.counting_line[0], self.counting_line[1])
            x2, y2 = self.coords_to_display(self.counting_line[2], self.counting_line[3])
            
            self.video_canvas.create_line(
                x1, y1, x2, y2,
                fill='red', width=3, tags='selection'
            )
            
            # Setas
            self.video_canvas.create_text(
                (x1 + x2) // 2, (y1 + y2) // 2 - 15,
                text="📏 Linha de Contagem",
                fill='white', font=('Arial', 8, 'bold'),
                tags='selection'
            )

    def update_roi_list(self):
        """Atualiza lista de ROIs"""
        self.roi_listbox.delete(0, tk.END)
        for i, roi in enumerate(self.roi_areas):
            self.roi_listbox.insert(tk.END, f"ROI {i+1}: ({roi[0]},{roi[1]}) → ({roi[2]},{roi[3]})")

    def update_line_info(self):
        """Atualiza informações da linha"""
        if self.counting_line:
            info = f"({self.counting_line[0]},{self.counting_line[1]}) → ({self.counting_line[2]},{self.counting_line[3]})"
            self.line_info.config(text=info)
        else:
            self.line_info.config(text="Nenhuma linha definida")

    def remove_roi(self):
        """Remove ROI selecionado"""
        selection = self.roi_listbox.curselection()
        if selection:
            index = selection[0]
            del self.roi_areas[index]
            self.update_roi_list()
            self.redraw_selections()
            self.status_var.set(f"ROI {index+1} removido")

    def edit_roi(self):
        """Edita ROI selecionado"""
        selection = self.roi_listbox.curselection()
        if selection:
            messagebox.showinfo("Info", "Clique e arraste para redefinir o ROI selecionado")
            # Implementar edição se necessário

    def remove_last_selection(self):
        """Remove última seleção"""
        if self.roi_areas:
            self.roi_areas.pop()
            self.update_roi_list()
            self.redraw_selections()
            self.status_var.set("Último ROI removido")
        elif self.counting_line:
            self.counting_line = None
            self.update_line_info()
            self.redraw_selections()
            self.status_var.set("Linha de contagem removida")

    def reset_selections(self):
        """Reseta todas as seleções"""
        self.roi_areas = []
        self.counting_line = None
        self.update_roi_list()
        self.update_line_info()
        self.redraw_selections()
        self.status_var.set("Todas as seleções resetadas")

    def load_default_config(self):
        """Carrega configuração padrão"""
        if os.path.exists(self.config_path):
            try:
                self.config.read(self.config_path)
                
                # Carregar confiança
                if self.config.has_option('model', 'confidence_threshold'):
                    conf = float(self.config.get('model', 'confidence_threshold'))
                    self.confidence_var.set(conf)
                
                # Carregar skip frames
                if self.config.has_option('video', 'skip_frames'):
                    skip = int(self.config.get('video', 'skip_frames'))
                    self.skip_frames_var.set(skip)
                
                print(f"✅ Configuração carregada: {self.config_path}")
            except Exception as e:
                print(f"⚠️ Erro ao carregar config: {e}")

    def save_config(self):
        """Salva configuração"""
        if not self.video_path:
            messagebox.showwarning("Aviso", "Selecione um vídeo primeiro!")
            return
        
        # Criar configuração
        if not self.config.has_section('video'):
            self.config.add_section('video')
        if not self.config.has_section('model'):
            self.config.add_section('model')
        if not self.config.has_section('detection'):
            self.config.add_section('detection')
        if not self.config.has_section('roi'):
            self.config.add_section('roi')
        if not self.config.has_section('counting_line'):
            self.config.add_section('counting_line')
        if not self.config.has_section('output'):
            self.config.add_section('output')
        if not self.config.has_section('performance'):
            self.config.add_section('performance')
        
        # Configurações básicas
        self.config.set('video', 'input_path', self.video_path)
        self.config.set('video', 'output_path', 'resultado_gui.mp4')
        self.config.set('video', 'skip_frames', str(self.skip_frames_var.get()))
        self.config.set('video', 'resize_width', '1280')
        self.config.set('video', 'resize_height', '720')
        
        self.config.set('model', 'model_path', 'models/yolo11n.pt')
        self.config.set('model', 'confidence_threshold', str(self.confidence_var.get()))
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
        try:
            with open(self.config_path, 'w') as f:
                self.config.write(f)
            
            messagebox.showinfo("Sucesso", 
                              f"Configuração salva em {self.config_path}\n\n"
                              f"ROIs: {len(self.roi_areas)}\n"
                              f"Linha de contagem: {'✓' if self.counting_line else '✗'}")
            
            self.status_var.set(f"Configuração salva: {len(self.roi_areas)} ROIs, linha: {'✓' if self.counting_line else '✗'}")
            
        except Exception as e:
            messagebox.showerror("Erro", f"Erro ao salvar: {e}")

    def test_config(self):
        """Testa a configuração"""
        if not os.path.exists(self.config_path):
            messagebox.showwarning("Aviso", "Salve a configuração primeiro!")
            return
        
        result = messagebox.askyesno("Testar Configuração", 
                                   "Executar detector com esta configuração?\n\n"
                                   "Isso pode demorar alguns minutos...")
        
        if result:
            import subprocess
            try:
                subprocess.Popen([
                    'python', 'ultrafast_detector.py', 
                    '--config', self.config_path
                ], cwd=os.path.dirname(os.path.abspath(__file__)))
                
                self.status_var.set("Detector iniciado em segundo plano")
                
            except Exception as e:
                messagebox.showerror("Erro", f"Erro ao executar detector: {e}")

    def run(self):
        """Executa a interface"""
        print("🎨 Interface Tkinter iniciada!")
        print("💡 Selecione um vídeo e configure as áreas clicando e arrastando")
        self.root.mainloop()

def main():
    """Função principal"""
    print("🎨 CONFIGURADOR DRAG & DROP COM TKINTER")
    print("=" * 60)
    print("✅ Interface gráfica robusta e moderna")
    print("✅ Funciona em qualquer sistema")
    print("✅ Drag & drop para seleção de áreas")
    print("✅ Preview em tempo real")
    print("=" * 60)
    
    try:
        app = TkinterConfigurator()
        app.run()
    except Exception as e:
        print(f"❌ Erro na interface: {e}")
        print("💡 Tente usar: python simple_configure.py --interactive")

if __name__ == "__main__":
    main()