import ast
import os
from model import ClassInfo, Diagram, Field, Method


def visibility(name):
    if name.startswith("__") and name.endswith("__"):
        return "+"
    if name.startswith("__"):
        return "-"
    if name.startswith("_"):
        return "#"
    return "+"


class Parser:
    extensions = ()
    skip_dirs = {".git", ".venv", "venv", "__pycache__", ".idea", ".vscode"}

    def read_file(self, path) -> list[tuple[ClassInfo, list]]:
        raise NotImplementedError

    def parse_directory(self, folder) -> Diagram:
        diagram = Diagram(os.path.basename(os.path.abspath(folder)))
        found = []
        for root, dirs, files in os.walk(folder):
            dirs[:] = [d for d in dirs if d not in self.skip_dirs]
            for name in sorted(files):
                if name.endswith(self.extensions):
                    for cls, links in self.read_file(os.path.join(root, name)):
                        diagram.add_class(cls)
                        found.append((cls, links))

        for cls, links in found:
            for base in cls.bases:
                diagram.add_relation(cls.name, base, "inheritance")
            for target, kind in links:
                diagram.add_relation(cls.name, target, kind)
        diagram.layout()
        return diagram


class PythonParser(Parser):
    extensions = (".py",)

    def read_file(self, path) -> list[tuple[ClassInfo, list]]:
        try:
            with open(path, encoding="utf-8") as f:
                tree = ast.parse(f.read())
        except (OSError, SyntaxError, UnicodeDecodeError):
            return []
        module = os.path.basename(path)
        return [self._read_class(node, module)
                for node in ast.walk(tree) if isinstance(node, ast.ClassDef)]

    def _read_class(self, node, module):
        cls = ClassInfo(node.name, module)
        links = []
        for base in node.bases:
            name = ast.unparse(base).split(".")[-1]
            cls.bases.append(name)
            if name == "ABC":
                cls.is_abstract = True

        for item in node.body:
            if isinstance(item, ast.AnnAssign) and isinstance(item.target, ast.Name):
                name = item.target.id
                cls.add_field(Field(name, ast.unparse(item.annotation), visibility(name)))
                links += self._names(item.annotation, "association")
            elif isinstance(item, (ast.FunctionDef, ast.AsyncFunctionDef)):
                self._read_method(item, cls, links)
        return cls, links

    def _read_method(self, func, cls, links):
        decorators = [ast.unparse(d) for d in func.decorator_list]
        if any(d.endswith("abstractmethod") for d in decorators):
            cls.is_abstract = True

        params = []
        arg_types = {}
        for i, arg in enumerate(func.args.args):
            if i == 0 and "staticmethod" not in decorators:
                continue
            if arg.annotation:
                arg_types[arg.arg] = arg.annotation
                params.append(f"{arg.arg}: {ast.unparse(arg.annotation)}")
                links += self._names(arg.annotation, "association")
            else:
                params.append(arg.arg)

        returns = ""
        if func.returns:
            returns = ast.unparse(func.returns)
            links += self._names(func.returns, "association")

        if "property" in decorators:
            cls.add_field(Field(func.name, returns, visibility(func.name)))
        else:
            cls.add_method(Method(func.name, params, returns, visibility(func.name)))

        for node in ast.walk(func):
            self._read_self_attribute(node, cls, arg_types, links)

    def _read_self_attribute(self, node, cls, arg_types, links):
        if isinstance(node, ast.Assign):
            targets, value, annotation = node.targets, node.value, None
        elif isinstance(node, ast.AnnAssign):
            targets, value, annotation = [node.target], node.value, node.annotation
        else:
            return

        for target in targets:
            is_self_attr = (isinstance(target, ast.Attribute)
                            and isinstance(target.value, ast.Name)
                            and target.value.id == "self")
            if not is_self_attr:
                continue

            is_call = isinstance(value, ast.Call)
            if annotation is not None:
                type_node = annotation
            elif isinstance(value, ast.Name) and value.id in arg_types:
                type_node = arg_types[value.id]
            else:
                type_node = None

            if type_node is not None:
                type_name = ast.unparse(type_node)
                names = self._names(type_node, "")
            elif is_call:
                type_name = ast.unparse(value.func).split(".")[-1]
                names = [(type_name, "")]
            else:
                type_name, names = "", []

            cls.add_field(Field(target.attr, type_name, visibility(target.attr)))
            kind = "composition" if is_call else "association"
            links += [(name, kind) for name, _ in names]

    @staticmethod
    def _names(annotation, kind):
        return [(n.id, kind) for n in ast.walk(annotation) if isinstance(n, ast.Name)]