from main_window import MainWindow
from python_parser import PythonParser

if __name__ == "__main__":
    app = MainWindow(PythonParser())
    app.analyze_self()
    app.mainloop()