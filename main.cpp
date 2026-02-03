#include <iostream>
#include <string>
#include <vector>
#include <thread>
#include <chrono>
#include <atomic>
#include <iomanip>

// Заглушки для классов и структур
struct Settings {
    int channelCount = 6;
    double frequency = 200.0;
    double interval = 2.5;
    double recordTime = 1800.0;
};

class Graph {
private:
    int channelId;
public:
    Graph(int id) : channelId(id) {}
    
    void update(const Settings& settings) {
        int points = static_cast<int>(settings.frequency * settings.interval);
        // Заглушка для обновления графика
        std::cout << "Обновление графика канала " << channelId 
                  << " с " << points << " точками\n";
    }
    
    void draw() {
        // Заглушка для отрисовки графика
        std::cout << "[График канала " << channelId << "]\n";
    }
};

class Hotbar {
public:
    static void drawTop(const std::string& filename, double currentTime, double remainingTime) {
        // Верхний хотбар
        std::cout << "╔══════════════════════════════════════════════════════╗\n";
        std::cout << "║ Файл: " << std::left << std::setw(20) << filename 
                  << " Время: " << std::setw(6) << currentTime 
                  << "с Осталось: " << std::setw(6) << remainingTime << "с ║\n";
        std::cout << "╚══════════════════════════════════════════════════════╝\n";
    }
    
    static void drawBottom(bool settingsVisible) {
        // Нижний хотбар
        std::cout << "\n╔══════════════════════════════════════════════════════╗\n";
        std::cout << "║ [Тест]  [Запись]  [Стоп]  ";
        if (settingsVisible) {
            std::cout << "[Настройки ▼]";
        } else {
            std::cout << "[Настройки  ]";
        }
        std::cout << " ║\n";
        std::cout << "╚══════════════════════════════════════════════════════╝\n";
    }
};

class SettingsWindow {
private:
    Settings& settings;
public:
    SettingsWindow(Settings& s) : settings(s) {}
    
    void draw() {
        std::cout << "\n╔════════════════════ Настройки ════════════════════╗\n";
        std::cout << "║ 1. Количество каналов: " << settings.channelCount << " (6/10)      ║\n";
        std::cout << "║ 2. Частота (Гц): " << settings.frequency << "           ║\n";
        std::cout << "║ 3. Интервал (с): " << settings.interval << "           ║\n";
        std::cout << "║ 4. Время записи (с): " << settings.recordTime << "     ║\n";
        std::cout << "╚══════════════════════════════════════════════════════╝\n";
    }
    
    void changeSetting(int option, double value) {
        switch(option) {
            case 1: settings.channelCount = static_cast<int>(value); break;
            case 2: settings.frequency = value; break;
            case 3: settings.interval = value; break;
            case 4: settings.recordTime = value; break;
        }
    }
};

class Program {
private:
    Settings settings;
    std::vector<Graph> graphs;
    SettingsWindow settingsWindow;
    
    std::atomic<bool> isRecording{false};
    std::atomic<bool> isTesting{false};
    std::atomic<bool> showSettings{false};
    
    std::string currentFilename = "recording.dat";
    double currentTime = 0.0;
    
public:
    Program() : settingsWindow(settings) {
        // Создаем графики для каналов
        for (int i = 0; i < 10; i++) {
            graphs.emplace_back(i);
        }
    }
    
    void drawInterface() {
        system("cls"); // Очистка экрана (для Windows)
        // system("clear"); // Для Linux/Mac
        
        // Верхний хотбар
        double remainingTime = settings.recordTime - currentTime;
        Hotbar::drawTop(currentFilename, currentTime, remainingTime);
        
        std::cout << "\nЦЕНТРАЛЬНАЯ ОБЛАСТЬ:\n";
        std::cout << "══════════════════════════════════════════════════════\n";
        
        // Отображение графиков в зависимости от настроек
        int channelsToShow = settings.channelCount == 6 ? 6 : 10;
        
        // Специальный порядок для 10 каналов
        if (channelsToShow == 10) {
            std::vector<int> order = {0, 1, 2, 3, 6, 7, 8, 9, 4, 5};
            for (int i = 0; i < 10; i++) {
                graphs[order[i]].draw();
            }
        } else {
            for (int i = 0; i < 6; i++) {
                graphs[i].draw();
            }
        }
        
        // Окно настроек (если открыто)
        if (showSettings) {
            settingsWindow.draw();
        }
        
        // Нижний хотбар
        Hotbar::drawBottom(showSettings);
        
        std::cout << "\nКоманды: T - Тест, R - Запись, S - Стоп, O - Настройки, 1-4 - Изменить настройку, Q - Выход\n";
        if (showSettings) {
            std::cout << "В режиме настроек: введите номер настройки и значение (например: '2 100' для частоты 100 Гц)\n";
        }
    }
    
    void updateGraphs() {
        for (auto& graph : graphs) {
            graph.update(settings);
        }
    }
    
    void processCommand(char cmd) {
        switch(cmd) {
            case 't':
            case 'T':
                isTesting = !isTesting;
                std::cout << (isTesting ? "Тест запущен\n" : "Тест остановлен\n");
                break;
                
            case 'r':
            case 'R':
                if (!isRecording) {
                    isRecording = true;
                    currentTime = 0.0;
                    std::cout << "Запись начата\n";
                    // Запуск потока для имитации записи
                    std::thread([this]() {
                        while (isRecording && currentTime < settings.recordTime) {
                            std::this_thread::sleep_for(std::chrono::seconds(1));
                            currentTime += 1.0;
                        }
                        if (currentTime >= settings.recordTime) {
                            isRecording = false;
                            std::cout << "Запись завершена по времени\n";
                        }
                    }).detach();
                }
                break;
                
            case 's':
            case 'S':
                isRecording = false;
                std::cout << "Запись остановлена\n";
                break;
                
            case 'o':
            case 'O':
                showSettings = !showSettings;
                break;
                
            case 'q':
            case 'Q':
                isRecording = false;
                isTesting = false;
                std::cout << "Выход из программы\n";
                exit(0);
                break;
        }
    }
    
    void changeSetting(int option, double value) {
        settingsWindow.changeSetting(option, value);
        updateGraphs();
    }
    
    void run() {
        char command;
        
        while (true) {
            drawInterface();
            
            if (showSettings) {
                int option;
                double value;
                std::cout << "Введите номер настройки и значение: ";
                if (std::cin >> option >> value) {
                    changeSetting(option, value);
                }
                std::cin.clear();
                std::cin.ignore(10000, '\n');
            } else {
                std::cout << "Введите команду: ";
                std::cin >> command;
                processCommand(command);
                std::cin.ignore(10000, '\n');
            }
            
            // Имитация обновления графиков
            if (isRecording || isTesting) {
                updateGraphs();
            }
            
            // Небольшая пауза для предотвращения мерцания
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
    }
};

int main() {
    // Настройка локализации для русских символов
    setlocale(LC_ALL, "Russian");
    
    std::cout << "=== ПРОГРАММА ЗАПИСИ И ВИЗУАЛИЗАЦИИ ДАННЫХ ===\n";
    std::cout << "Заглушка интерфейса по техническому заданию\n\n";
    
    Program program;
    program.run();
    
    return 0;
}