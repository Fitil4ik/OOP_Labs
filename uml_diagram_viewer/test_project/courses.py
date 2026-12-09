from people import Student, Teacher


class Syllabus:
    def __init__(self, hours: int = 36):
        self.hours: int = hours
        self.topics: list = []

    def add_topic(self, topic: str) -> None:
        self.topics.append(topic)


class Course:
    def __init__(self, title: str, teacher: Teacher):
        self.title: str = title
        self.teacher = teacher
        self.syllabus = Syllabus()
        self._students: list[Student] = []

    def enroll(self, student: Student) -> None:
        self._students.append(student)