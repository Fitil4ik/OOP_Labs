import math
from model import ClassInfo, Diagram


class Renderer:
    def __init__(self, canvas):
        self.canvas = canvas
        self.zoom = 1.0
        self.offset_x = 0.0
        self.offset_y = 0.0
        self.selected = None

    def to_screen(self, x, y):
        return x * self.zoom + self.offset_x, y * self.zoom + self.offset_y

    def to_world(self, x, y):
        return (x - self.offset_x) / self.zoom, (y - self.offset_y) / self.zoom

    def draw(self, diagram: Diagram):
        self.canvas.delete("all")
        for rel in diagram.relations:
            self._draw_relation(diagram.classes[rel.source], diagram.classes[rel.target], rel.kind)
        for cls in diagram.classes.values():
            self._draw_class(cls)

    def _draw_class(self, cls: ClassInfo):
        z = self.zoom
        x1, y1 = self.to_screen(cls.x, cls.y)
        x2, y2 = self.to_screen(cls.x + cls.width, cls.y + cls.height)
        header_bottom = y1 + cls.HEADER * z
        fields_bottom = header_bottom + cls.fields_height * z
        selected = cls.name == self.selected
        border = "blue" if selected else "black"

        self.canvas.create_rectangle(x1, y1, x2, y2, fill="white",
                                     outline=border, width=2 if selected else 1)
        self.canvas.create_rectangle(x1, y1, x2, header_bottom, outline=border,
                                     fill="lavender" if cls.is_abstract else "lightblue")
        self.canvas.create_line(x1, fields_bottom, x2, fields_bottom, fill=border)

        size = max(6, int(9 * z))
        style = "bold italic" if cls.is_abstract else "bold"
        self.canvas.create_text((x1 + x2) / 2, (y1 + header_bottom) / 2, text=cls.name,
                                font=("Arial", size + 1, style))
        self._draw_lines(cls.field_lines(), x1, header_bottom, size)
        self._draw_lines(cls.method_lines(), x1, fields_bottom, size)

    def _draw_lines(self, lines, left, top, size):
        y = top + 13 * self.zoom
        for text in lines:
            self.canvas.create_text(left + 8 * self.zoom, y, text=text, anchor="w",
                                    font=("Courier New", size))
            y += ClassInfo.LINE * self.zoom

    def _draw_relation(self, source, target, kind):
        sx, sy = self.to_screen(*self.edge_point(source, *target.center()))
        ex, ey = self.to_screen(*self.edge_point(target, *source.center()))
        self.canvas.create_line(sx, sy, ex, ey)

        angle = math.atan2(ey - sy, ex - sx)
        size = 12 * self.zoom
        if kind == "inheritance":
            left, right = self._wings(ex, ey, angle, size)
            self.canvas.create_polygon(ex, ey, *left, *right, fill="white", outline="black")
        elif kind == "composition":
            self._diamond(sx, sy, angle, size)
        else:
            left, right = self._wings(ex, ey, angle, size)
            self.canvas.create_line(*left, ex, ey, *right)

    @staticmethod
    def _wings(x, y, angle, size):
        spread = math.pi / 6
        left = (x - size * math.cos(angle - spread), y - size * math.sin(angle - spread))
        right = (x - size * math.cos(angle + spread), y - size * math.sin(angle + spread))
        return left, right

    def _diamond(self, x, y, angle, size):
        dx, dy = math.cos(angle), math.sin(angle)
        mx, my = x + dx * size / 2, y + dy * size / 2
        px, py = -dy * size / 4, dx * size / 4
        self.canvas.create_polygon(x, y, mx + px, my + py, x + dx * size, y + dy * size,
                                   mx - px, my - py, fill="black", outline="black")

    @staticmethod
    def edge_point(cls: ClassInfo, tx, ty):
        cx, cy = cls.center()
        dx, dy = tx - cx, ty - cy
        if dx == 0 and dy == 0:
            return cx, cy
        kx = (cls.width / 2) / abs(dx) if dx else math.inf
        ky = (cls.height / 2) / abs(dy) if dy else math.inf
        k = min(kx, ky)
        return cx + dx * k, cy + dy * k