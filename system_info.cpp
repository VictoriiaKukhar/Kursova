#include "system_info.h"
#include <windows.h>
#include <fstream>
#include <iomanip>
#include <ctime>
#include <algorithm>

using namespace std;

// Дані попереднього вимірювання процесора
static unsigned long long previousIdle = 0;
static unsigned long long previousTotal = 0;

// Перетворення системного часу FILETIME у 64-бітне число
static unsigned long long convertTime(FILETIME time)
{
    return ((unsigned long long)time.dwHighDateTime << 32)
           | time.dwLowDateTime;
}

// Отримання завантаження процесора
double getCPUUsage()
{
    FILETIME idleTime, kernelTime, userTime;

    if (!GetSystemTimes(&idleTime, &kernelTime, &userTime))
        return 0;

    unsigned long long idle = convertTime(idleTime);
    unsigned long long kernel = convertTime(kernelTime);
    unsigned long long user = convertTime(userTime);

    unsigned long long total = kernel + user;

    if (previousTotal == 0)
    {
        previousIdle = idle;
        previousTotal = total;
        return 0;
    }

    unsigned long long totalDifference = total - previousTotal;
    unsigned long long idleDifference = idle - previousIdle;

    previousIdle = idle;
    previousTotal = total;

    if (totalDifference == 0)
        return 0;

    double result = 100.0 *
        (totalDifference - idleDifference) / totalDifference;

    return max(0.0, min(100.0, result));
}

// Отримання інформації про оперативну пам'ять
void getRAMInfo(double& usedRAM, double& totalRAM, double& ramUsage)
{
    MEMORYSTATUSEX memory;
    memory.dwLength = sizeof(memory);

    if (GlobalMemoryStatusEx(&memory))
    {
        totalRAM = memory.ullTotalPhys /
                   (1024.0 * 1024 * 1024);

        usedRAM = (memory.ullTotalPhys -
                   memory.ullAvailPhys) /
                   (1024.0 * 1024 * 1024);

        ramUsage = memory.dwMemoryLoad;
    }
}

// Отримання інформації про диск D:
void getDiskInfo(double& freeDisk, double& totalDisk)
{
    ULARGE_INTEGER available, total, free;

    if (GetDiskFreeSpaceExA("D:\\", &available, &total, &free))
    {
        freeDisk = free.QuadPart /
                   (1024.0 * 1024 * 1024);

        totalDisk = total.QuadPart /
                    (1024.0 * 1024 * 1024);
    }
    else
    {
        freeDisk = -1;
        totalDisk = 0;
    }
}

// Оновлення всіх показників одразу
void updateSystemMetrics(SystemMetrics& metrics)
{
    metrics.cpuUsage = getCPUUsage();
    getRAMInfo(metrics.usedRAM, metrics.totalRAM, metrics.ramUsage);
    getDiskInfo(metrics.freeDisk, metrics.totalDisk);
}

// Збереження результатів у CSV
void saveDataToCSV(const SystemMetrics& metrics)
{
    ifstream check("monitor_log.csv");
    bool newFile = !check.good();
    check.close();

    ofstream file("monitor_log.csv", ios::app);

    if (!file.is_open())
        return;

    if (newFile)
        file << "Time,CPU,RAM,DiskFree\n";

    time_t now = time(nullptr);

    file << put_time(localtime(&now), "%H:%M:%S")
         << "," << metrics.cpuUsage
         << "," << metrics.ramUsage
         << "," << metrics.freeDisk << "\n";

    file.close();
}
