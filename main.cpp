#include <iostream>
#include <string>
#include <vector>
#include <thread>
#include <chrono>
#include <atomic>
#include <iomanip>
#include <fstream>
#include <csignal>
#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif
#include <cstdlib>
#include <filesystem>

// Заглушки для настроек
struct Settings {
    int channelCount = 6;
    double frequency = 200.0;
    double interval = 2.5;
    double recordTime = 1800.0;
};

// Глобальные переменные
Settings settings;
std::atomic<bool> isRecording(false);
std::atomic<bool> isTesting(false);
std::atomic<bool> showSettings(false);
std::atomic<double> currentRecordTime(0.0);

// Заглушка для графика
void drawGraph(int channel) {
    std::cout << "ch#" << channel << ": [График из " 
              << settings.frequency * settings.interval << " точек] ";
}

// Верхний хотбар
void drawTopHotbar() {
    std::string fileName = "Файл_данных.bin";
    double remainingTime = settings.recordTime - currentRecordTime;
    
    std::cout << "\n=== Верхний хотбар ===" << std::endl;
    std::cout << "Файл: " << fileName << " | ";
    std::cout << "Время записи: " << std::fixed << std::setprecision(1) 
              << currentRecordTime << "с | ";
    std::cout << "Осталось: " << remainingTime << "с" << std::endl;
}

// Нижний хотбар
void drawBottomHotbar() {
    std::cout << "\n=== Нижний хотбар ===" << std::endl;
    std::cout << "[Тест] [Запись] [Стоп] [Настройки]" << std::endl;
}

// Центральная область с графиками
void drawCentralArea() {
    std::cout << "\n=== Центральная область ===" << std::endl;
    
    int channels = settings.channelCount;
    for (int i = 0; i < channels; i++) {
        drawGraph(i);
        std::cout << std::endl;
    }
}

// Окно настроек
void drawSettingsWindow() {
    std::cout << "\n=== Окно настроек ===" << std::endl;
    std::cout << "1. Количество каналов: " << settings.channelCount 
              << " (6 или 10)" << std::endl;
    std::cout << "2. Частота: " << settings.frequency << " Гц" << std::endl;
    std::cout << "3. Интервал: " << settings.interval << " с" << std::endl;
    std::cout << "4. Время записи: " << settings.recordTime << " с" << std::endl;
}

// Главный интерфейс
void drawInterface() {
    // Очистка экрана (работает на Windows и Linux/Mac)
    #ifdef _WIN32
        system("cls");
    #else
        system("clear");
    #endif
    
    drawTopHotbar();
    drawCentralArea();
    
    if (showSettings) {
        drawSettingsWindow();
    }
    
    drawBottomHotbar();
    std::cout << "\nКоманды: t-тест, r-запись, s-стоп, o-настройки, q-выход" << std::endl;
}

// Обработка ввода
void handleInput() {
    char input;
    std::cin >> input;
    
    switch(input) {
        case 't':
        case 'T':
            isTesting = !isTesting;
            std::cout << "Тест " << (isTesting ? "запущен" : "остановлен") << std::endl;
            break;
            
        case 'r':
        case 'R':
            isRecording = true;
            currentRecordTime = 0.0;
            std::cout << "Запись начата" << std::endl;
            break;
            
        case 's':
        case 'S':
            isRecording = false;
            std::cout << "Запись остановлена" << std::endl;
            break;
            
        case 'o':
        case 'O':
            showSettings = !showSettings;
            std::cout << "Настройки " << (showSettings ? "открыты" : "закрыты") << std::endl;
            break;
            
        case 'q':
        case 'Q':
            std::cout << "Выход из программы" << std::endl;
            exit(0);
            break;
            
        default:
            std::cout << "Неизвестная команда" << std::endl;
    }
}

// PID file support for safe builds
static std::string g_pid_file;
static std::string g_pid_dir;

static void remove_pid_file() {
    if (!g_pid_file.empty()) std::remove(g_pid_file.c_str());
}

static void handle_signal(int) {
    // Ensure pid file removed on signal and exit immediately
    remove_pid_file();
    std::_Exit(1);
}

static void set_pid_file_to_exedir(char* argv0) {
    std::string exeDir = ".";
#ifdef _WIN32
    char buf[MAX_PATH];
    if (GetModuleFileNameA(NULL, buf, MAX_PATH)) {
        std::string exePath(buf);
        auto pos = exePath.find_last_of("\\/");
        if (pos != std::string::npos) exeDir = exePath.substr(0, pos);
    }
#else
    char buf[4096];
    ssize_t len = readlink("/proc/self/exe", buf, sizeof(buf)-1);
    if (len != -1) {
        buf[len] = '\0';
        std::string exePath(buf);
        auto pos = exePath.find_last_of('/');
        if (pos != std::string::npos) exeDir = exePath.substr(0, pos);
    } else if (argv0) {
        // fallback: use argv[0] directory
        std::string exePath(argv0);
        auto pos = exePath.find_last_of('/');
        if (pos != std::string::npos) exeDir = exePath.substr(0, pos);
    }
#endif
    g_pid_dir = exeDir;
    g_pid_file = exeDir + std::string("/main.pid");
}

// Write pid file robustly with fallbacks and diagnostics
static void write_pid_file_with_fallback(int pid) {
    // Write a startup probe in the exe dir when possible so we can see the function was invoked
    if (!g_pid_dir.empty()) {
        std::string probe = g_pid_dir + std::string("/startup_probe.txt");
        std::ofstream sp(probe, std::ios::trunc);
        if (sp) sp << "startup pid=" << pid << "\n";
    }

    // Try writing to the computed exe-dir pid file first (few attempts)
    if (!g_pid_file.empty()) {
        for (int attempt = 0; attempt < 3; ++attempt) {
            std::ofstream pidf(g_pid_file, std::ios::trunc);
            if (pidf) {
                pidf << pid << std::endl;
                pidf.flush(); pidf.close();
                // Write a small debug file next to the pid file so we can inspect success
                auto p = g_pid_file.find_last_of("/\\");
                std::string dbgPath = (p != std::string::npos) ? g_pid_file.substr(0, p) + std::string("/pid_debug.txt") : std::string("pid_debug.txt");
                std::ofstream dbg(dbgPath, std::ios::trunc);
                if (dbg) dbg << "wrote g_pid_file=" << g_pid_file << " pid=" << pid << " attempt=" << attempt << std::endl;
                return;
            }
            // Log the failed attempt
            if (!g_pid_dir.empty()) {
                std::ofstream attemptLog(g_pid_dir + std::string("/pid_attempts.txt"), std::ios::app);
                if (attemptLog) attemptLog << "attempt=" << attempt << " failed to open g_pid_file=" << g_pid_file << "\n";
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }
    }

    // Fallback: try writing to TEMP
    const char* temp = std::getenv("TEMP");
    if (temp) {
        std::string tpath = std::string(temp) + "\\main.pid";
        std::ofstream pf(tpath, std::ios::trunc);
        if (pf) {
            pf << pid << std::endl;
            pf.flush(); pf.close();
            std::ofstream dbg(std::string(temp) + std::string("\\pid_debug.txt"), std::ios::trunc);
            if (dbg) dbg << "wrote fallback temp pid=" << tpath << " pid=" << pid << std::endl;
            g_pid_file = tpath; // update so remove_pid_file will clean it
            return;
        } else {
            if (!g_pid_dir.empty()) {
                std::ofstream attemptLog(g_pid_dir + std::string("/pid_attempts.txt"), std::ios::app);
                if (attemptLog) attemptLog << "failed to write fallback temp pid at " << temp << "\n";
            }
        }
    }

    // Final fallback: write an error diagnostic in the exe dir (or cwd)
    if (!g_pid_dir.empty()) {
        std::ofstream err(g_pid_dir + std::string("/pid_debug_error.txt"), std::ios::trunc);
        if (err) err << "Failed to write pid to g_pid_file or TEMP. g_pid_file=" << g_pid_file << " pid=" << pid << std::endl;
    } else {
        std::ofstream err("pid_debug_error.txt", std::ios::trunc);
        if (err) err << "Failed to write pid to g_pid_file or TEMP. g_pid_file=" << g_pid_file << " pid=" << pid << std::endl;
    }
}

// Поток для имитации записи
void recordingThread() {
    while (true) {
        if (isRecording && currentRecordTime < settings.recordTime) {
            // Atomically add 0.1 using CAS to be portable across libstdc++ versions
            double prev = currentRecordTime.load();
            while (!currentRecordTime.compare_exchange_weak(prev, prev + 0.1)) {
                // prev updated by compare_exchange_weak on failure; retry
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
        else if (isRecording && currentRecordTime >= settings.recordTime) {
            isRecording = false;
            std::cout << "\nЗапись завершена автоматически!" << std::endl;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
}

// Основная функция
int main(int argc, char* argv[]) {
    // Установка локали для русского языка
    setlocale(LC_ALL, "Russian");

    // Startup inspection: write environment and path info to a file for diagnosis
    {
        std::ofstream insp("startup_inspect.txt", std::ios::app);
        insp << "argv0=" << (argc>0 ? argv[0] : "<null>");
#ifdef _WIN32
        char cwdbuf[MAX_PATH]; if (GetCurrentDirectoryA(MAX_PATH, cwdbuf)) insp << " cwd=" << cwdbuf;
        char buf[MAX_PATH] = {0};
        if (GetModuleFileNameA(NULL, buf, MAX_PATH)) insp << " module=" << buf;
#else
        char cwdbuf[4096]; if (getcwd(cwdbuf, sizeof(cwdbuf))) insp << " cwd=" << cwdbuf;
        char buf[4096]; ssize_t len = readlink("/proc/self/exe", buf, sizeof(buf)-1);
        if (len != -1) { buf[len]='\0'; insp << " module=" << buf; }
#endif
        const char* temp = std::getenv("TEMP");
        insp << " TEMP=" << (temp?temp:"<null>") << std::endl;
        insp.close();
    }
    
    // Write PID file robustly and register cleanup handlers
    set_pid_file_to_exedir(argv[0]);
#ifdef _WIN32
    int pid = (int)GetCurrentProcessId();
#else
    int pid = (int)getpid();
#endif
    write_pid_file_with_fallback(pid);

    std::atexit(remove_pid_file);
    std::signal(SIGINT, handle_signal);
    std::signal(SIGTERM, handle_signal);

    std::cout << "=== Программа для записи данных ===\n" << std::endl;
    std::cout << "PID file path: " << (g_pid_file.empty() ? std::string("<empty>") : g_pid_file) << std::endl;

    // Debug: dump args to file
    {
        std::ofstream arglog("args_debug.txt");
        arglog << "argc=" << argc << std::endl;
        for (int i = 0; i < argc; ++i) arglog << "argv[" << i << "]=" << argv[i] << std::endl;
        arglog.close();
    }
    
    // Поддержка автоматического тестирования: --autotest
    if (argc > 1 && std::string(argv[1]) == "--autotest") {
        // Пишем лог в файл, чтобы обойти возможные проблемы с stdout
        std::ofstream log("autotest_debug.txt");
        log << "AUTOTEST: starting." << std::endl;
        std::cout << "AUTOTEST: starting." << std::endl;
        std::thread recorder(recordingThread);
        recorder.detach();
        isRecording = true;
        currentRecordTime = 0.0;
        // Проверим ~3 секунды (30 * 100ms)
        for (int i = 0; i < 30; ++i) {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            log << "AUTOTEST: t=" << currentRecordTime << "s" << std::endl;
            std::cout << "AUTOTEST: t=" << currentRecordTime << "s" << std::endl;
        }
        isRecording = false;
        log << "AUTOTEST: finished, final t=" << currentRecordTime << "s" << std::endl;
        std::cout << "AUTOTEST: finished, final t=" << currentRecordTime << "s" << std::endl;
        log.close();
        return 0;
    }
    
    // Обычный интерактивный запуск
    std::thread recorder(recordingThread);
    recorder.detach();
    
    // Главный цикл программы
    while (true) {
        drawInterface();
        handleInput();
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    
    return 0;
}