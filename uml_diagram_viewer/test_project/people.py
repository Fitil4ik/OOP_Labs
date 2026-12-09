from abc import ABC, abstractmethod


class Person(ABC):
    full_name: str
    _email: str
    __id_code: str

    def __init__(self, full_name: str, email: str, id_code: str):
        self.full_name = full_name
        self._email = email
        self.__id_code = id_code

    @property
    def id_code(self) -> str:
        return self.__id_code

    @abstractmethod
    def role(self) -> str:
        pass


class Teacher(Person):
    def __init__(self, full_name: str, email: str, id_code: str, department: str):
        super().__init__(full_name, email, id_code)
        self.department: str = department

    def role(self) -> str:
        return "Викладач"


class Student(Person):
    def __init__(self, full_name: str, email: str, id_code: str, group: str):
        super().__init__(full_name, email, id_code)
        self.group: str = group
        self.grade: float = 0.0

    def role(self) -> str:
        return "Студент"