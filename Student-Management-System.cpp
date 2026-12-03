#include <iostream>
#include <string>
#include <sstream>
#include <iomanip>
#include <memory>
#include <cmath>
#include <stdexcept>
#include <cassert>
#include <utility>

struct Student {
    std::string id, firstName, lastName, course;
    int year = 1;
    double gpa = 0;
};

struct Node {
    Student student;
    Node* next;
    explicit Node(const Student& s, Node* n = nullptr) : student(s), next(n) {}
};

void printStudent(const Student& s) {
    std::cout << s.id << " | " << s.lastName << ", " << s.firstName
              << " | " << s.course << " | Year " << s.year << " | GPA "
              << std::fixed << std::setprecision(2) << s.gpa << '\n';
}

// Each structure owns its nodes. Copies are disabled to prevent double deletion.
class DeletedStack {
    Node* top = nullptr;
public:
    DeletedStack() = default;
    DeletedStack(const DeletedStack&) = delete;
    DeletedStack& operator=(const DeletedStack&) = delete;
    ~DeletedStack() { Student s; while (pop(s)) {} }
    void push(const Student& s) { top = new Node(s, top); }
    bool pop(Student& s) {
        if (!top) return false;
        s = top->student;
        Node* old = top; top = top->next; delete old;
        return true;
    }
    const Student* peek() const { return top ? &top->student : nullptr; }
    void displayStack() const {
        if (!top) std::cout << "Deleted stack is empty.\n";
        for (Node* p = top; p; p = p->next) printStudent(p->student);
    }
};

class ServiceQueue {
    Node* front = nullptr;
    Node* rear = nullptr;
public:
    ServiceQueue() = default;
    ServiceQueue(const ServiceQueue&) = delete;
    ServiceQueue& operator=(const ServiceQueue&) = delete;
    ~ServiceQueue() { Student s; while (dequeue(s)) {} }
    bool contains(const std::string& id) const {
        for (Node* p = front; p; p = p->next) if (p->student.id == id) return true;
        return false;
    }
    bool enqueue(const Student& s) {
        if (contains(s.id)) return false;
        Node* n = new Node(s);
        if (rear) rear->next = n; else front = n;
        rear = n;
        return true;
    }
    bool dequeue(Student& s) {
        if (!front) return false;
        s = front->student;
        Node* old = front; front = front->next; delete old;
        if (!front) rear = nullptr;
        return true;
    }
    const Student* peek() const { return front ? &front->student : nullptr; }
    void refresh(const Student& s) {
        for (Node* p = front; p; p = p->next) if (p->student.id == s.id) p->student = s;
    }
    void remove(const std::string& id) {
        Node* previous = nullptr;
        for (Node* p = front; p; previous = p, p = p->next) {
            if (p->student.id != id) continue;
            if (previous) previous->next = p->next; else front = p->next;
            if (rear == p) rear = previous;
            delete p; return;
        }
    }
    void displayQueue() const {
        if (!front) std::cout << "Service queue is empty.\n";
        for (Node* p = front; p; p = p->next) printStudent(p->student);
    }
};

enum class SortKey { Id = 1, LastName = 2, Gpa = 3 };
bool lessStudent(const Student& a, const Student& b, SortKey key) {
    if (key == SortKey::LastName && a.lastName != b.lastName) return a.lastName < b.lastName;
    if (key == SortKey::Gpa && a.gpa != b.gpa) return a.gpa < b.gpa;
    return a.id < b.id; // Deterministic tie breaker.
}

// These algorithms operate on an actual dynamic array, not a library sort.
void bubbleSort(Student* a, int n, SortKey key) {
    for (int end = n - 1; end > 0; --end) {
        bool changed = false;
        for (int j = 0; j < end; ++j) {
            if (lessStudent(a[j + 1], a[j], key)) {
                std::swap(a[j], a[j + 1]); changed = true;
            }
        }
        if (!changed) break;
    }
}
void selectionSort(Student* a, int n, SortKey key) {
    for (int i = 0; i < n - 1; ++i) {
        int smallest = i;
        for (int j = i + 1; j < n; ++j)
            if (lessStudent(a[j], a[smallest], key)) smallest = j;
        if (smallest != i) std::swap(a[i], a[smallest]);
    }
}

class StudentSystem {
    Node* head = nullptr;
    int size = 0;
    static int countStudents(const Node* p) {
        return p ? 1 + countStudents(p->next) : 0;
    }
    std::unique_ptr<Student[]> snapshot() const {
        auto a = std::make_unique<Student[]>(size);
        int i = 0;
        for (Node* p = head; p; p = p->next) a[i++] = p->student;
        return a;
    }
public:
    // Bounds recursion depth for the classroom demonstration.
    static constexpr int capacity = 1000;
    DeletedStack deleted;
    ServiceQueue queue;
    StudentSystem() = default;
    StudentSystem(const StudentSystem&) = delete;
    StudentSystem& operator=(const StudentSystem&) = delete;
    ~StudentSystem() {
        while (head) { Node* old = head; head = head->next; delete old; }
    }
    int count() const { return countStudents(head); }
    const Student* linearSearch(const std::string& id) const {
        for (Node* p = head; p; p = p->next) if (p->student.id == id) return &p->student;
        return nullptr;
    }
    bool binarySearch(const std::string& id, Student& result) const {
        auto a = snapshot();
        selectionSort(a.get(), size, SortKey::Id);
        int low = 0, high = size - 1;
        while (low <= high) {
            int mid = low + (high - low) / 2;
            if (a[mid].id == id) { result = a[mid]; return true; }
            if (a[mid].id < id) low = mid + 1; else high = mid - 1;
        }
        return false;
    }
    bool addStudent(const Student& s) {
        if (size >= capacity || linearSearch(s.id)) return false;
        Node** link = &head;
        while (*link) link = &(*link)->next;
        *link = new Node(s); ++size; return true;
    }
    bool updateStudent(const Student& s) {
        for (Node* p = head; p; p = p->next) if (p->student.id == s.id) {
            p->student = s; queue.refresh(s); return true;
        }
        return false;
    }
    bool deleteStudent(const std::string& id) {
        Node** link = &head;
        while (*link && (*link)->student.id != id) link = &(*link)->next;
        if (!*link) return false;
        Node* old = *link;
        deleted.push(old->student);
        queue.remove(id);
        *link = old->next; delete old; --size; return true;
    }
    bool restore() {
        const Student* s = deleted.peek();
        if (!s || !addStudent(*s)) return false;
        Student restored; deleted.pop(restored); return true;
    }
    void sortStudents(SortKey key, int algorithm) {
        auto a = snapshot();
        if (algorithm == 1) bubbleSort(a.get(), size, key);
        else selectionSort(a.get(), size, key);
        int i = 0;
        for (Node* p = head; p; p = p->next) p->student = a[i++];
    }
    void displayStudents() const {
        if (!head) std::cout << "No student records.\n";
        for (Node* p = head; p; p = p->next) printStudent(p->student);
    }
    void statistics() const {
        std::cout << "Total students (recursive count): " << count() << '\n';
        if (!head) return;
        double sum = 0, minimum = head->student.gpa, maximum = minimum;
        int years[6] = {}; // Fixed array: counts for years 1 through 6.
        for (Node* p = head; p; p = p->next) {
            double g = p->student.gpa;
            sum += g;
            if (g < minimum) minimum = g;
            if (g > maximum) maximum = g;
            ++years[p->student.year - 1];
        }
        std::cout << std::fixed << std::setprecision(2)
                  << "Mean GPA: " << sum / size << "\nMinimum GPA: " << minimum
                  << "\nMaximum GPA: " << maximum << '\n';
        for (int i = 0; i < 6; ++i) std::cout << "Year " << i + 1 << ": " << years[i] << '\n';
    }
};

struct EndOfInput {};
std::string readText(const std::string& prompt) {
    for (;;) {
        std::cout << prompt;
        std::string s;
        if (!std::getline(std::cin, s)) throw EndOfInput{};
        auto first = s.find_first_not_of(" \t\r\n");
        if (first != std::string::npos) {
            s = s.substr(first, s.find_last_not_of(" \t\r\n") - first + 1);
            if (s.size() <= 100) return s;
        }
        std::cout << "Enter 1 to 100 nonblank characters.\n";
    }
}
template<typename T> T readNumber(const std::string& prompt, T minimum, T maximum) {
    for (;;) {
        std::istringstream input(readText(prompt));
        T value; char extra;
        if ((input >> value) && !(input >> extra) && std::isfinite(static_cast<double>(value))
            && value >= minimum && value <= maximum) return value;
        std::cout << "Enter a number from " << minimum << " to " << maximum << ".\n";
    }
}
Student readStudent(const std::string& id, double minimum, double maximum) {
    Student s;
    s.id = id;
    s.firstName = readText("First name: ");
    s.lastName = readText("Last name: ");
    s.course = readText("Course: ");
    s.year = readNumber<int>("Year level (1-6): ", 1, 6);
    s.gpa = readNumber<double>("GPA: ", minimum, maximum);
    return s;
}
void searchStudent(const StudentSystem& system) {
    int method = readNumber<int>("1. Linear search  2. Binary search: ", 1, 2);
    std::string id = readText("Student ID: ");
    Student result;
    if (method == 1) {
        const Student* s = system.linearSearch(id);
        if (s) printStudent(*s); else std::cout << "Student not found.\n";
    } else if (system.binarySearch(id, result)) printStudent(result);
    else std::cout << "Student not found.\n";
}
void stackMenu(StudentSystem& system) {
    for (;;) {
        int option = readNumber<int>("\nDELETED STACK\n1. Display\n2. Peek\n3. Pop and restore\n4. Back\nChoice: ", 1, 4);
        if (option == 4) return;
        if (option == 1) system.deleted.displayStack();
        if (option == 2) {
            auto s = system.deleted.peek();
            if (s) printStudent(*s); else std::cout << "Deleted stack is empty.\n";
        }
        if (option == 3) std::cout << (system.restore() ? "Student restored.\n" : "Cannot restore: empty stack, duplicate ID, or capacity reached.\n");
    }
}
void queueMenu(StudentSystem& system) {
    for (;;) {
        int option = readNumber<int>("\nSERVICE QUEUE\n1. Enqueue\n2. Dequeue (serve)\n3. Peek\n4. Display\n5. Back\nChoice: ", 1, 5);
        if (option == 5) return;
        if (option == 1) {
            auto s = system.linearSearch(readText("Student ID: "));
            if (!s) std::cout << "Student not found.\n";
            else std::cout << (system.queue.enqueue(*s) ? "Student queued.\n" : "Student already queued.\n");
        }
        if (option == 2) {
            Student s;
            if (system.queue.dequeue(s)) { std::cout << "Serving: "; printStudent(s); }
            else std::cout << "Service queue is empty.\n";
        }
        if (option == 3) {
            auto s = system.queue.peek();
            if (s) printStudent(*s); else std::cout << "Service queue is empty.\n";
        }
        if (option == 4) system.queue.displayQueue();
    }
}

#ifndef STUDENT_SYSTEM_TEST
int main() {
    StudentSystem system;
    try {
        std::cout << "STUDENT RECORD MANAGEMENT SYSTEM\nSession-only storage: records clear on exit.\n"
                  << "Configure your institution's numeric GPA range (0 to 100).\n";
        double minimum = readNumber<double>("Minimum allowed GPA (below 100): ", 0, 99.99);
        double maximum;
        do {
            maximum = readNumber<double>("Maximum allowed GPA: ", minimum, 100);
            if (maximum == minimum) std::cout << "Maximum must exceed minimum.\n";
        } while (maximum <= minimum);
        for (;;) {
            std::cout << "\n========================================\n STUDENT RECORD MANAGEMENT SYSTEM\n"
                      << "========================================\n1. Add Student\n2. Display All Students\n"
                      << "3. Search Student\n4. Update Student\n5. Delete Student\n6. Sort Students\n"
                      << "7. Stack Operations\n8. Queue Operations\n9. Student Statistics\n10. Exit\n";
            int choice = readNumber<int>("Enter your choice: ", 1, 10);
            if (choice == 10) break;
            if (choice == 1) {
                std::string id = readText("Student ID (case-sensitive): ");
                if (system.linearSearch(id)) std::cout << "Duplicate ID rejected.\n";
                else if (system.count() >= StudentSystem::capacity) std::cout << "Capacity reached.\n";
                else { system.addStudent(readStudent(id, minimum, maximum)); std::cout << "Student added.\n"; }
            } else if (choice == 2) system.displayStudents();
            else if (choice == 3) searchStudent(system);
            else if (choice == 4) {
                std::string id = readText("Student ID to update (ID stays unchanged): ");
                if (!system.linearSearch(id)) std::cout << "Student not found.\n";
                else { system.updateStudent(readStudent(id, minimum, maximum)); std::cout << "Student updated.\n"; }
            } else if (choice == 5) {
                std::string id = readText("Student ID to delete: ");
                auto s = system.linearSearch(id);
                if (!s) { std::cout << "Student not found.\n"; continue; }
                printStudent(*s);
                if (readNumber<int>("Delete? 1. Yes  2. Cancel: ", 1, 2) == 1) {
                    system.deleteStudent(id); std::cout << "Student moved to deleted stack and removed from service queue.\n";
                }
            } else if (choice == 6) {
                auto key = static_cast<SortKey>(readNumber<int>("Sort by: 1. ID  2. Last name  3. GPA: ", 1, 3));
                int algorithm = readNumber<int>("Algorithm: 1. Bubble sort  2. Selection sort: ", 1, 2);
                system.sortStudents(key, algorithm);
                std::cout << "Sorted ascending (text uses case-sensitive dictionary order).\n";
                system.displayStudents();
            } else if (choice == 7) stackMenu(system);
            else if (choice == 8) queueMenu(system);
            else if (choice == 9) system.statistics();
        }
    } catch (const EndOfInput&) { std::cout << "\nInput ended.\n"; }
    std::cout << "Goodbye. Session records cleared.\n";
    return 0;
}
#endif
