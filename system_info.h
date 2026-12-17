#ifndef SYSTEM_INFO_H
#define SYSTEM_INFO_H

// Структура з поточними показниками системи
struct SystemMetrics
{
    double cpuUsage = 0;
    double ramUsage = 0;
    double usedRAM = 0;
    double totalRAM = 0;
    double freeDisk = 0;
    double totalDisk = 0;
};

// Отримання завантаження процесора (%)
double getCPUUsage();

// Отримання інформації про оперативну пам'ять
void getRAMInfo(double& usedRAM, double& totalRAM, double& ramUsage);

// Отримання інформації про диск D:
void getDiskInfo(double& freeDisk, double& totalDisk);

// Оновлення всіх показників одразу
void updateSystemMetrics(SystemMetrics& metrics);

// Збереження результатів у файл monitor_log.csv
void saveDataToCSV(const SystemMetrics& metrics);

#endif // SYSTEM_INFO_H
