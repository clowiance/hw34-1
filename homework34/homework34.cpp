#include <iostream>
#include <vector>
#include <fstream>
#include <random>
#include <stack>
#include <string>

using namespace std;

enum Priority {
    low,
    medium,
    high
};

string priorityToString(Priority p) {
    switch (p) {
        case low:
            return "лоу";
        case medium:
            return "медiум";
        case high:
            return "хайт";
        default:
            return "шось нема";
        }
}

class Task {
private:
    int id;
    string name;
    string status;
    Priority priority;

    int generate_id() {
        static random_device randD;
        static mt19937 generator(randD());
        uniform_int_distribution<int> final_number(1, 9999);
        return final_number(generator);
    }
public:
    Task() {
        this->id = 0;
        this->priority = low;
    }

    Task(const string& name, Priority priority = low, const string& status = "не почато") {
        this->id = generate_id();
        this->name = name;
        this->status = status;
        this->priority = priority;
    }

    int getId() const {
        return this->id;
    }

    string getName() const {
        return this->name;
    }

    string getStatus() const {
        return this->status;
    }

    Priority getPriority() const {
        return this->priority;
    }

    void setStatus(const string& status) {
        this->status = status;
    }
};

class Logger {
public:
    static void logTask(const Task& task) {
        ofstream file("tasks.txt", ios::app);
        if (file.is_open()) {
            file << "айдiшник: " << task.getId()
                << " | назва: " << task.getName()
                << " | статус: " << task.getStatus()
                << " | прiоритет: " << priorityToString(task.getPriority())
                << endl;
            file.close();
        }
    }

    static void logAction(const string& action) {
        ofstream file("actions.txt", ios::app);
        if (file.is_open()) {
            file << "[ACTION] " << action << endl;
            file.close();
        }
    }
};

class TaskManager {
private:
    vector<Task> tasks;
public:
    void addTask(const Task& task) {
        this->tasks.push_back(task);
        Logger::logTask(task);
        Logger::logAction("додано таску: " + task.getName());
    }

    void removeTask(const string& name) {
        auto it = remove_if(this->tasks.begin(), this->tasks.end(), [&](const Task& t) {
            return t.getName() == name;
            });
        if (it != this->tasks.end()) {
            this->tasks.erase(it, this->tasks.end());
            Logger::logAction("знесено таску: " + name);
        }
    }

    Task* findTask(const string& name) {
        for (auto& task : this->tasks) {
            if (task.getName() == name) {
                return &task;
            }
        }

        return nullptr;
    }

    void filterByStatus(const string& status) const {
        cout << "--- таски з статусом [" << status << "] ---" << endl;
        for (const auto& t : this->tasks) {
            if (t.getStatus() == status) {
                cout << t.getName() << " (айдiшник: " << t.getId() << ")" << endl;
            }
        }
    }

    void filterByPriority(Priority p) const {
        cout << "--- таски з прiоритетом [" << priorityToString(p) << "] ---"  << endl;
        for (const auto& t : this->tasks) {
            if (t.getPriority() == p) {
                cout << t.getName() << " (айдiшник: " << t.getId() << ")" << endl;
            }
        }
    }

    void show() const {
        cout << "поточнi таски:" << endl;
        if (this->tasks.empty()) {
            cout << "(пусто)" << endl;
        }
        for (const auto& t : this->tasks) {
            cout << "- " << t.getName() << " [" << t.getStatus()
                << "] прiоритет: " << priorityToString(t.getPriority()) << "\n";
        }
        cout << "------------------" << endl;
    }
};

class Command {
public:
    virtual void execute() = 0;
    virtual void undo() = 0;
    virtual void redo() = 0;
    virtual ~Command() = default;
};

class AddTaskCommand : public Command {
private:
    TaskManager* manager;
    Task task;
public:
    AddTaskCommand(TaskManager* manager, const string& name, Priority priority = low)
        : task(name, priority) {
        this->manager = manager;
    }

    void execute() override {
        this->manager->addTask(this->task);
    }

    void undo() override {
        this->manager->removeTask(this->task.getName());
    }

    void redo() override {
        this->execute();
    }
};

class RemoveTaskCommand : public Command {
private:
    TaskManager* manager;
    string taskName;
    unique_ptr<Task> backup;
public:
    RemoveTaskCommand(TaskManager* manager, const string& name) {
        this->manager = manager;
        this->taskName = name;
    }

    void execute() override {
        Task* task = this->manager->findTask(this->taskName);
        if (task) {
            this->backup = make_unique<Task>(*task);
            this->manager->removeTask(this->taskName);
        }
    }

    void undo() override {
        if (this->backup) {
            this->manager->addTask(*(this->backup));
        }
    }

    void redo() override {
        this->execute();
    }
};

class ComManager {
private:
    stack<shared_ptr<Command>> undoS;
    stack<shared_ptr<Command>> redoS;
public:
    void executeCommand(shared_ptr<Command> command) {
        command->execute();
        this->undoS.push(command);
        while (!this->redoS.empty()) {
            this->redoS.pop();
        }
    }

    void undo() {
        if (this->undoS.empty()) {
            return;
        }

        auto cmd = this->undoS.top();
        this->undoS.pop();
        cmd->undo();
        this->redoS.push(cmd);
    }

    void redo() {
        if (this->redoS.empty()) {
            return;
        }

        auto cmd = this->redoS.top();
        this->redoS.pop();
        cmd->redo();
        this->undoS.push(cmd);
    }
};

int main() {
	setlocale(LC_ALL, "ua_UK.UTF8");
    TaskManager space;
    ComManager invoker;

    invoker.executeCommand(make_shared<AddTaskCommand>(&space, "таска 1", high));
    invoker.executeCommand(make_shared<AddTaskCommand>(&space, "таска 2", medium));
    invoker.executeCommand(make_shared<AddTaskCommand>(&space, "таска 3", low));

    space.show();

    cout << "скасовано останню дiю" << endl;
    invoker.undo();
    space.show();

    cout << "скасовано останню скасовану дiю в цiлях скасування скасованої скасованостi" << endl;
    invoker.redo();
    space.show();

    space.filterByPriority(high);

    invoker.executeCommand(make_shared<RemoveTaskCommand>(&space, "таска 2"));
    space.show();
}
