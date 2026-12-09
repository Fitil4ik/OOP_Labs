import math
from dataclasses import dataclass


@dataclass
class Field:
    name: str
    type: str = ""
    visibility: str = "+"

    def text(self):
        suffix = f": {self.type}" if self.type else ""
        return f"{self.visibility} {self.name}{suffix}"


@dataclass
class Method:
    name: str
    params: list
    returns: str = ""
    visibility: str = "+"

    def text(self):
        suffix = f": {self.returns}" if self.returns else ""
        return f"{self.visibility} {self.name}({', '.join(self.params)}){suffix}"


@dataclass(frozen=True)
class Relation:
    source: str
    target: str
    kind: str


class ClassInfo:
    HEADER = 30
    LINE = 18
    CHAR_WIDTH = 7.5

    def __init__(self, name, module):
        self.name = name
        self.module = module
        self.is_abstract = False
        self.bases = []
        self.fields: list[Field] = []
        self.methods: list[Method] = []
        self.x = 0.0
        self.y = 0.0

    def add_field(self, field):
        if all(f.name != field.name for f in self.fields):
            self.fields.append(field)

    def add_method(self, method):
        if all(m.name != method.name for m in self.methods):
            self.methods.append(method)

    def field_lines(self):
        return [f.text() for f in self.fields]

    def method_lines(self):
        return [m.text() for m in self.methods]

    @property
    def width(self):
        lines = [self.name] + self.field_lines() + self.method_lines()
        longest = max(len(line) for line in lines)
        return max(160, longest * self.CHAR_WIDTH + 20)

    @property
    def fields_height(self):
        return max(1, len(self.fields)) * self.LINE + 8

    @property
    def height(self):
        methods_height = max(1, len(self.methods)) * self.LINE + 8
        return self.HEADER + self.fields_height + methods_height

    def contains(self, x, y):
        return self.x <= x <= self.x + self.width and self.y <= y <= self.y + self.height

    def center(self):
        return self.x + self.width / 2, self.y + self.height / 2


class Diagram:
    STRENGTH = {"association": 1, "composition": 2, "inheritance": 3}

    def __init__(self, name=""):
        self.name = name
        self.classes: dict[str, ClassInfo] = {}
        self._links = {}

    def add_class(self, cls):
        self.classes[cls.name] = cls

    def add_relation(self, source, target, kind):
        if source == target or source not in self.classes or target not in self.classes:
            return
        old = self._links.get((source, target))
        if old is None or self.STRENGTH[kind] > self.STRENGTH[old]:
            self._links[(source, target)] = kind

    @property
    def relations(self) -> list[Relation]:
        return [Relation(s, t, k) for (s, t), k in self._links.items()]

    def class_at(self, x, y):
        for cls in reversed(list(self.classes.values())):
            if cls.contains(x, y):
                return cls
        return None

    def depth(self, name):
        level = 0
        seen = {name}
        while True:
            parents = [b for b in self.classes[name].bases if b in self.classes and b not in seen]
            if not parents:
                return level
            name = parents[0]
            seen.add(name)
            level += 1

    def layout(self):
        ordered = sorted(self.classes.values(), key=lambda c: self.depth(c.name))
        columns = int(math.sqrt(len(ordered))) + 1
        x = y = 40
        row_height = 0
        for i, cls in enumerate(ordered):
            if i > 0 and i % columns == 0:
                x = 40
                y += row_height + 70
                row_height = 0
            cls.x, cls.y = x, y
            x += cls.width + 50
            row_height = max(row_height, cls.height)