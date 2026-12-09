from courses import Course
from people import Teacher


class Department:
    def __init__(self, name: str, head: Teacher):
        self.name: str = name
        self.head = head
        self._courses: list[Course] = []

    def add_course(self, course: Course) -> None:
        self._courses.append(course)


class Faculty:
    def __init__(self, title: str, dean: Teacher):
        self.title: str = title
        self.main_department = Department("Кафедра ОТ", dean)

    def open_course(self, title: str, teacher: Teacher) -> Course:
        course = Course(title, teacher)
        self.main_department.add_course(course)
        return course