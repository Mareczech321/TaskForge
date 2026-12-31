#define NOMINMAX

#include "../include/TaskManager.h"
#include "../include/Task.h"
#include "../include/json.hpp"
#include "../include/colors.h"

#include <string>
#include <vector>
#include <fstream>
#include <iostream>
#include <filesystem>
#include <sstream>
#include <limits>
#include <tuple>
#include <ctime>
#include <iomanip>
#include <algorithm>

using namespace std;
using json = nlohmann::json;
namespace fs = filesystem;
fstream gConfig;

bool endsWith(const string& fullString, const string& ending);
bool isFileEmpty(std::fstream& file);
bool parseDateToTimeT(const std::string& date_str, std::time_t& out_time);


TaskMNGR::TaskMNGR() {
    if (isFileEmpty(getConfigPath())) {
        resetFilePath();
    }
}

std::string TaskMNGR::getConfigPath() {
    wchar_t* appData = nullptr;
    size_t size = 0;
    fs::path folder = fs::current_path();

    _wdupenv_s(&appData, &size, L"APPDATA");
    if (appData != nullptr) {
        folder = fs::path(appData) / "TaskForge";
        free(appData);
    }

    error_code ec;
    fs::create_directories(folder, ec);
    return (folder / "config.cfg").u8string();
}

void TaskMNGR::addTask() {
    string fileName, folderPath, confirm, input, description, dueDate, tag;
    vector<string> tags;
    int priority = 0;
	json jsonFile;
	fs::path fullPath;
    vector<Task> tasks;

    if (isFileEmpty(getConfigPath())) {
        std::tie(tasks, fullPath, jsonFile) = loadFile();
        if (fullPath.empty()) {
            Color("File path is invalid.\n", "red", true);
            return;
        }
    }else{
        
        folderPath = getFolderPathFromConfig();
        if (folderPath.empty()) {
            Color("Failed to read from config file.\n", "red");
            return;
        }

        std::tie(tasks, fullPath, jsonFile) = loadFile(folderPath);
        if (fullPath.empty()) {
            Color("File path is invalid.\n", "red", true);
            return;
        }
    }
    if (!fs::exists(fullPath)) {
        Color("File does not exist.\nCreating a new one!\n", "red", true);
        fstream newFile(fullPath, ios::out);
    }

    Color("Enter description of new task:\n> ", "bright_green");
    readLine(description);

    Color("Enter due date of new task:\n> ", "bright_green");
    readLine(dueDate);

    Color("Enter priority of new task (number):\n> ", "bright_green");
    while (!(cin >> priority)) {
        Color("Invalid input. Enter a number:\n> ", "red");
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
    cin.ignore();

    Color("Enter up to 3 tags (comma-separated):\n> ", "bright_green");
    readLine(input);
    istringstream iss(input);
    while (std::getline(iss, tag, ',')) {
        if (!tag.empty()) tags.push_back(tag);
        if (tags.size() == 3) break;
    }

    int newId = 1;
    if (jsonFile.contains("tasks")) {
        for (const auto& item : jsonFile["tasks"]) {
            if (item.contains("id") && item["id"].is_number_integer()) {
                newId = max(newId, static_cast<int>(item["id"]) + 1);
            }
        }
    }

    Task task(newId, description);
    task.setTags(tags);
    task.setDueDate(dueDate);
    task.setPriority(priority);

    jsonFile["tasks"].push_back(task.toJson());

    ofstream fileOut(fullPath);
    if (fileOut) {
        fileOut << setw(4) << jsonFile << "\n";
        Color("Task added successfully.\n", "green");
    }
    else {
        Color("Failed to write to file.\n", "red", true);
    }
}

void TaskMNGR::listTasks(string sort, string order) {
    string folderPath, fileName, confirm;
    json jsonFile;
    fs::path fullPath;
    vector<Task> tasks;

    if (isFileEmpty(getConfigPath())) {
        std::tie(tasks, fullPath, jsonFile) = loadFile();
    }
    else {
        folderPath = getFolderPathFromConfig();
        if (folderPath.empty()) {
            Color("Failed to read from config file.\n", "red");
            return;
        }

        std::tie(tasks, fullPath, jsonFile) = loadFile(folderPath);
    }

    if (tasks.empty() || fullPath.empty()) {
        Color("No tasks found.\n", "red", true);
        return;
    }

    if (!fs::exists(fullPath)) {
        Color("File does not exist.\n", "red", true);
        return;
    }

    if (sort == "due") {
        if (order == "asc" || order == "ascending") {
            std::sort(tasks.begin(), tasks.end(), [](const Task& a, const Task& b) {
                std::time_t ta, tb;
                bool parsedA = parseDateToTimeT(a.getDueDate(), ta);
                bool parsedB = parseDateToTimeT(b.getDueDate(), tb);

                if (!parsedA && !parsedB) return false;
                if (!parsedA) return false;
                if (!parsedB) return true;

                return ta < tb;
                });
        }
        else if (order == "desc" || order == "descending") {
            std::sort(tasks.begin(), tasks.end(), [](const Task& a, const Task& b) {
                std::time_t ta, tb;
                bool parsedA = parseDateToTimeT(a.getDueDate(), ta);
                bool parsedB = parseDateToTimeT(b.getDueDate(), tb);

                if (!parsedA && !parsedB) return false;
                if (!parsedA) return false;
                if (!parsedB) return true;

                return ta > tb;
                });
        }
    }else if (sort == "priority") {
        if (order == "desc" || order == "descending") {
            std::sort(tasks.begin(), tasks.end(), [](const Task& a, const Task& b) {
                return a.getPriority() > b.getPriority();
                });
        }
        if (order == "asc" || order == "ascending") {
            std::sort(tasks.begin(), tasks.end(), [](const Task& a, const Task& b) {
                return a.getPriority() < b.getPriority();
                });
        }
    }else if (sort != "id") {
		Color("Invalid sort option. Use 'due' or 'priority'.\n", "red", true);
    }

    Color("------------------------\n", "yellow");
    for (const auto& task : tasks) {
        cout << "\033[31mID: \033[37m" << task.getId() << '\n';
        cout << "\033[35mDescription: \033[37m" << task.getDescription() << "\n";
        cout << "\033[35mDue date: \033[37m" << task.getDueDate() << "\n";
        cout << "\033[36mPriority: \033[37m" << task.getPriority() << "\n";
        cout << "\033[92mTags: ";
        for (const auto& tag : task.getTags()) {
            Color(tag, "white");
            Color(" | ", "red");
        }
        Color("\n------------------------\n", "yellow");
    }
}

int TaskMNGR::editTask(int id) {
    bool found = false;
    int temp = 0, temp2;
    string tempStr, tag, folderPath, fileName;
    vector<string> tags;
	fs::path fullPath;
	json jsonFile;
    vector<Task> tasks;

    if (isFileEmpty(getConfigPath())) {
        std::tie(tasks, fullPath, jsonFile) = loadFile();
        if (tasks.empty() || fullPath.empty()) {
            return 1;
        }
    }else {   
        folderPath = getFolderPathFromConfig();
        if (folderPath.empty()) {
            Color("Failed to read from config file.\n", "red");
            return 1;
        }

        std::tie(tasks, fullPath, jsonFile) = loadFile(folderPath);
    }

    if (tasks.empty() || fullPath.empty()) {
        Color("No tasks found.\n", "red", true);
        return 1;
    }

    if (!fs::exists(fullPath)) {
        Color("File does not exist.\n", "red", true);
        return 1;
    }

    for (auto& task : tasks) {
        if (task.getId() == id) {
            Color("Task with ID ", "green");
            Color(id, "bright_green");
            Color(" found!\n", "green");
            found = true;

            while (temp < 1 || temp > 4) {
                Color("------------------------\n", "yellow");
                Color("What do you want to change?\n", "red");
                Color("[1] Description\n", "magenta");
                Color("[2] Due Date\n", "magenta");
                Color("[3] Priority\n", "cyan");
                Color("[4] Tags\n> ", "bright_green");

                string choiceInput;
                readLine(choiceInput);
                try {
                    temp = stoi(choiceInput);
                }
                catch (...) {
                    temp = 0;
                }
            }

            switch (temp) {
            case 1:
                Color("Enter new description:\n> ", "magenta");
                readLine(tempStr);
                task.setDescription(tempStr);
                break;

            case 2:
                Color("Enter new due date:\n> ", "magenta");
                readLine(tempStr);
                task.setDueDate(tempStr);
                break;

            case 3:
                Color("Enter new priority:\n> ", "cyan");
                readLine(tempStr);
                try {
                    temp2 = stoi(tempStr);
                    task.setPriority(temp2);
                }
                catch (...) {
                    Color("Invalid priority value.\n", "red");
                }
                break;

            case 4:
                Color("Enter new tags (comma-separated, max 3):\n> ", "bright_green");
                readLine(tempStr);
                tags.clear();
                {
                    istringstream iss(tempStr);
                    while (std::getline(iss, tag, ',')) {
                        if (!tag.empty()) tags.push_back(tag);
                        if (tags.size() == 3) break;
                    }
                    task.setTags(tags);
                }
                break;
            }
        }
    }

    if (!found) {
        Color("No task with that ID was found.\n", "red");
        return 1;
    }

    jsonFile["tasks"] = json::array();
    for (const auto& task : tasks) {
        jsonFile["tasks"].push_back(task.toJson());
    }

    ofstream fileOut(fullPath);
    if (fileOut) {
        fileOut << setw(4) << jsonFile << "\n";
        Color("Task updated successfully.\n", "green");
        return 0;
    }
    else {
        Color("Failed to write changes to file.\n", "red");
        return 1;
    }
}

int TaskMNGR::deleteTask(int id) {
	string folderPath, fileName;
	fs::path fullPath;
	json jsonFile;
    vector<Task> tasks;

    if (isFileEmpty(getConfigPath())) {
        std::tie(tasks, fullPath, jsonFile) = loadFile();

    }
    else {
        
        folderPath = getFolderPathFromConfig();
        if (folderPath.empty()) {
            Color("Failed to read from config file.\n", "red");
            return 1;
        }

        std::tie(tasks, fullPath, jsonFile) = loadFile(folderPath);
    }

    if (tasks.empty() || fullPath.empty()) {
        Color("No tasks found.\n", "red", true);
        return 1;
    }

    if (!fs::exists(fullPath)) {
        Color("File does not exist.\n", "red", true);
        return 1;
    }

    auto it = std::remove_if(tasks.begin(), tasks.end(), [id](const Task& task) {
        return task.getId() == id;
        });

    if (it == tasks.end()) {
        Color("Task with ID ", "red");
        Color(id, "bright_red");
        Color(" not found.\n", "red");
        return 1;
    }

    tasks.erase(it, tasks.end());
    Color("Task deleted successfully.\n", "green");
    
    jsonFile["tasks"].clear();
    for (const auto& task : tasks) {
        jsonFile["tasks"].push_back(task.toJson());
    }

    // Write the updated JSON back to the file
    std::ofstream fileOut(fullPath);
    if (fileOut) {
        fileOut << std::setw(4) << jsonFile << "\n";
        Color("File updated successfully.\n", "green");
    }
    else {
        Color("Failed to write changes to file.\n", "red");
        return 1;
    }

    return 0;
}

void TaskMNGR::searchTasks(const std::string& searchTerm, std::string& type) {
    string confirm, folderPath, fileName;
    json jsonFile;
    fs::path fullPath;
    vector<Task> tasks;

    if (isFileEmpty(getConfigPath())) {
        std::tie(tasks, fullPath, jsonFile) = loadFile();
    }
    else {
        folderPath = getFolderPathFromConfig();
        if (folderPath.empty()) {
            Color("Failed to read from config file.\n", "red");
            return;
        }

        std::tie(tasks, fullPath, jsonFile) = loadFile(folderPath);
    }

    if (tasks.empty() || fullPath.empty()) {
        Color("No tasks found.\n", "red", true);
        return;
    }

    if (!fs::exists(fullPath)) {
        Color("File does not exist.\n", "red", true);
        return;
    }

    if (type == "desc") {
		type = "Description";
    }
    else if (type == "due") {
		type = "Due date";
    }
    else if (type == "tag") {
        type = "tags";
    }
    else if (type == "priority") {
		type = "Priority";
    }

    for (const auto& task : jsonFile["tasks"]) {
        if (type == "id") {
            for (const auto& task2 : tasks) {
                if (task2.getId() == std::stoi(searchTerm)) {
                    cout << "\033[31mID: \033[37m" << task2.getId() << '\n';
                    cout << "\033[35mDescription: \033[37m" << task2.getDescription() << "\n";
                    cout << "\033[35mDue date: \033[37m" << task2.getDueDate() << "\n";
                    cout << "\033[36mPriority: \033[37m" << task2.getPriority() << "\n";
                    cout << "\033[92mTags: ";
                    for (const auto& tag : task2.getTags()) {
                        Color(tag, "white");
                        Color(" | ", "red");
                    }
                    Color("\n------------------------\n", "yellow");
                    return;
                }
            }
        }
        else if (type == "Priority") {
            for (const auto& task2 : tasks) {
                if (task2.getPriority() == std::stoi(searchTerm)) {
                    cout << "\033[31mID: \033[37m" << task2.getId() << '\n';
                    cout << "\033[35mDescription: \033[37m" << task2.getDescription() << "\n";
                    cout << "\033[35mDue date: \033[37m" << task2.getDueDate() << "\n";
                    cout << "\033[36mPriority: \033[37m" << task2.getPriority() << "\n";
                    cout << "\033[92mTags: ";
                    for (const auto& tag : task2.getTags()) {
                        Color(tag, "white");
                        Color(" | ", "red");
                    }
                    Color("\n------------------------\n", "yellow");
                    
                }
            }return;
        }
        else if (type == "tags") {
            for (const auto& task2 : tasks) {
                auto lTags = task2.getTags();
                for (int i = 0; i < lTags.size(); i++){                    
                    if (lTags[i] == searchTerm) {
                        cout << "\033[31mID: \033[37m" << task2.getId() << '\n';
                        cout << "\033[35mDescription: \033[37m" << task2.getDescription() << "\n";
                        cout << "\033[35mDue date: \033[37m" << task2.getDueDate() << "\n";
                        cout << "\033[36mPriority: \033[37m" << task2.getPriority() << "\n";
                        cout << "\033[92mTags: ";
                        for (const auto& tag : task2.getTags()) {
                            Color(tag, "white");
                            Color(" | ", "red");
                        }
                        Color("\n------------------------\n", "yellow");
                    }
                }
            }return;
        }
        else if (task[type] == searchTerm) {
             for (const auto& task2 : tasks) {
                if (task2.getId() == task["id"]){
                    cout << "\033[31mID: \033[37m" << task2.getId() << '\n';
                    cout << "\033[35mDescription: \033[37m" << task2.getDescription() << "\n";
                    cout << "\033[35mDue date: \033[37m" << task2.getDueDate() << "\n";
                    cout << "\033[36mPriority: \033[37m" << task2.getPriority() << "\n";
                    cout << "\033[92mTags: ";
                    for (const auto& tag : task2.getTags()) {
                        Color(tag, "white");
                        Color(" | ", "red");
                    }
                    Color("\n------------------------\n", "yellow");
                }
            }
        }
    }
    return;
}

std::tuple<std::vector<Task>, std::filesystem::path, json> TaskMNGR::loadFile(fs::path folderPath2) {
    string confirm, folderPath, fileName;
    json jsonFile;
    vector<Task> tasks;

    if (isFileEmpty(getConfigPath())) {
        Color("Is the file in the same folder as this .exe file? (Y/N):\n> ", "red");
        readLine(confirm);

        if (confirm == "Y" || confirm == "y") {
            Color("Proceeding...\n", "white");
            folderPath = fs::current_path().u8string();
        }
        else {
            Color("Specify the path:\n> ", "yellow");
            readLine(folderPath);
        }

        Color("Enter the file name:\n> ", "blue");
        readLine(fileName);
        if (!endsWith(fileName, ".json")) {
            fileName += ".json";
        }
    }else {
        
        folderPath = getFolderPathFromConfig();
        if (folderPath.empty()) {
            Color("Failed to read from config file.\n", "red");
            return {};
        }

        Color("Enter the file name:\n> ", "blue");
        readLine(fileName);
        if (!endsWith(fileName, ".json")) {
            fileName += ".json";
        }
    }
    fs::path fullPath = fs::u8path(folderPath) / fs::u8path(fileName);
    string path_string = fullPath.u8string();

    if (!fs::exists(fullPath)) {
        Color("File does not exist.\n", "red");
    }

    if (isFileEmpty(path_string)) {
        return {tasks, fullPath, jsonFile};
    }

    ifstream fileIn(fullPath);
    if (fileIn) {
        try {
            fileIn >> jsonFile;
        }
        catch (const json::parse_error& e) {
            Color("JSON parse error: ", "red", true);
            Color(e.what(), "red", true);
            Color("\n", "red", true);
            return {};
        }
    }
    else {
        Color("Failed to open file.\n", "red", true);
        return {};
    }

    for (const auto& jsonTask : jsonFile["tasks"]) {
        try {
            Task task = Task::fromJson(jsonTask);
            tasks.push_back(task);
        }
        catch (const std::exception& e) {
            std::cerr << "Error parsing task: " << e.what() << "\n";
        }
    }

    return {tasks, fullPath, jsonFile};
}

fstream TaskMNGR::saveFile(fs::path folderPath){
    fs::path defaultPath = fs::u8path(getConfigPath());

    std::ofstream gConfig(defaultPath);
    if (!gConfig.is_open()) {
        Color("Failed to open config file for writing.\n", "red");
        return std::fstream();
    }

    gConfig << folderPath.u8string();
    gConfig.close();
    return std::fstream();
}

fstream TaskMNGR::resetFilePath() {
    fs::path defaultPath = fs::u8path(getConfigPath());

    std::ofstream gConfig(defaultPath);
    if (!gConfig.is_open()) {
        Color("Failed to open config file for writing.\n", "red");
        return std::fstream();
    }

    gConfig << defaultPath.parent_path().u8string();
	gConfig.close();
    return std::fstream();
}

bool isFileEmpty(std::fstream& file) {
    std::streampos currentPos = file.tellg();
    
    file.seekg(0, std::ios::end);
    
    bool empty = (file.tellg() == 0);

    file.seekg(currentPos);

    return empty;
}

bool endsWith(const string& fullString, const string& ending){ //https://www.geeksforgeeks.org/cpp/check-if-string-ends-substring-in-cpp/
    if (ending.size() > fullString.size())
        return false;

    return fullString.compare(fullString.size()
        - ending.size(),
        ending.size(), ending)
        == 0;
}

std::string TaskMNGR::getFolderPathFromConfig() {
    std::ifstream cfg(fs::u8path(getConfigPath()));
    std::string path;
    if (cfg && std::getline(cfg, path)) {
        return path;
    }
    return "";
}

bool TaskMNGR::isFileEmpty(const std::string& filename) {
    std::ifstream file(fs::u8path(filename), std::ios::ate);
    if (!file.is_open()) {
        return true;
    }
    return file.tellg() == 0;
}

bool parseDateToTimeT(const std::string& date_str, std::time_t& out_time) {
    std::tm tm = {};
    const char* formats[] = {
        "%Y-%m-%d", "%d-%m-%Y", "%m-%d-%Y",
        "%Y/%m/%d", "%d/%m/%Y", "%m/%d/%Y",
        "%Y.%m.%d", "%d.%m.%Y", "%m.%d.%Y"
    };

    for (const char* fmt : formats) {
        memset(&tm, 0, sizeof(tm));
        std::istringstream ss(date_str);
        ss >> std::get_time(&tm, fmt);
        if (!ss.fail()) {
            tm.tm_hour = 0; tm.tm_min = 0; tm.tm_sec = 0;
            out_time = std::mktime(&tm);
            if (out_time != -1) return true;
        }
    }

    return false;
}
