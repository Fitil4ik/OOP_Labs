from __future__ import annotations
import os
import tkinter as tk
from tkinter import filedialog, messagebox
from model import ClassInfo, Diagram
from python_parser import Parser
from renderer import Renderer


class MainWindow(tk.Tk):
    def __init__(self, parser: Parser):
        super().__init__()
        self.title("Діаграми класів проєкту")
        self.geometry("1200x750")
        self.parser = parser
        self.diagram = Diagram()
        self.listed = []
        self.dragged: ClassInfo | None = None
        self.grab = (0.0, 0.0)
        self.pan_from = None

        self._build_widgets()
        self.renderer = Renderer(self.canvas)
        self._bind_events()

    def _build_widgets(self):
        bar = tk.Frame(self)
        bar.pack(side=tk.TOP, fill=tk.X)
        buttons = [
            ("Відкрити папку...", self.open_folder),
            ("Аналізувати цей проєкт", self.analyze_self),
            ("Авторозміщення", self.relayout),
            ("Масштаб 100%", self.reset_view),
        ]
        for text, command in buttons:
            tk.Button(bar, text=text, command=command).pack(side=tk.LEFT, padx=3, pady=3)

        self.status = tk.Label(self, anchor="w")
        self.status.pack(side=tk.BOTTOM, fill=tk.X)
        self.listbox = tk.Listbox(self, width=30)
        self.listbox.pack(side=tk.LEFT, fill=tk.Y)
        self.canvas = tk.Canvas(self, bg="white")
        self.canvas.pack(side=tk.LEFT, fill=tk.BOTH, expand=True)

    def _bind_events(self):
        self.canvas.bind("<Configure>", lambda e: self.redraw())
        self.canvas.bind("<ButtonPress-1>", self._press)
        self.canvas.bind("<B1-Motion>", self._drag)
        self.canvas.bind("<ButtonRelease-1>", self._release)
        self.canvas.bind("<MouseWheel>", lambda e: self._zoom(1.1 if e.delta > 0 else 1 / 1.1, e.x, e.y))
        self.canvas.bind("<Button-4>", lambda e: self._zoom(1.1, e.x, e.y))
        self.canvas.bind("<Button-5>", lambda e: self._zoom(1 / 1.1, e.x, e.y))
        self.listbox.bind("<<ListboxSelect>>", self._select_in_list)

    def open_folder(self):
        folder = filedialog.askdirectory(title="Папка проєкту")
        if folder:
            self.load(folder)

    def analyze_self(self):
        self.load(os.path.dirname(os.path.abspath(__file__)))

    def load(self, folder):
        if not os.path.isdir(folder):
            messagebox.showerror("Помилка", f"Папку не знайдено:\n{folder}")
            return
        self.diagram = self.parser.parse_directory(folder)
        self.renderer.selected = None

        self.listbox.delete(0, tk.END)
        self.listed = sorted(self.diagram.classes)
        for name in self.listed:
            self.listbox.insert(tk.END, f"{name}  ({self.diagram.classes[name].module})")
        self.reset_view()

    def relayout(self):
        self.diagram.layout()
        self.redraw()

    def reset_view(self):
        self.renderer.zoom = 1.0
        self.renderer.offset_x = 0.0
        self.renderer.offset_y = 0.0
        self.redraw()

    def redraw(self):
        self.renderer.draw(self.diagram)
        self.status.config(text=(
            f"Проєкт: {self.diagram.name} | Класів: {len(self.diagram.classes)} | "
            f"Зв'язків: {len(self.diagram.relations)} | Масштаб: {round(self.renderer.zoom * 100)}%"
        ))

    def _press(self, event):
        wx, wy = self.renderer.to_world(event.x, event.y)
        cls = self.diagram.class_at(wx, wy)
        self.renderer.selected = cls.name if cls else None
        if cls:
            self.dragged = cls
            self.grab = (wx - cls.x, wy - cls.y)
        else:
            self.dragged = None
            self.pan_from = (event.x - self.renderer.offset_x, event.y - self.renderer.offset_y)
        self.redraw()

    def _drag(self, event):
        if self.dragged:
            wx, wy = self.renderer.to_world(event.x, event.y)
            self.dragged.x = wx - self.grab[0]
            self.dragged.y = wy - self.grab[1]
        elif self.pan_from:
            self.renderer.offset_x = event.x - self.pan_from[0]
            self.renderer.offset_y = event.y - self.pan_from[1]
        else:
            return
        self.redraw()

    def _release(self, event):
        self.dragged = None
        self.pan_from = None

    def _zoom(self, factor, x, y):
        r = self.renderer
        new_zoom = min(2.5, max(0.3, r.zoom * factor))
        wx, wy = r.to_world(x, y)
        r.zoom = new_zoom
        r.offset_x = x - wx * new_zoom
        r.offset_y = y - wy * new_zoom
        self.redraw()

    def _select_in_list(self, event):
        selection = self.listbox.curselection()
        if not selection:
            return
        cls = self.diagram.classes[self.listed[selection[0]]]
        r = self.renderer
        cx, cy = cls.center()
        r.selected = cls.name
        r.offset_x = self.canvas.winfo_width() / 2 - cx * r.zoom
        r.offset_y = self.canvas.winfo_height() / 2 - cy * r.zoom
        self.redraw()