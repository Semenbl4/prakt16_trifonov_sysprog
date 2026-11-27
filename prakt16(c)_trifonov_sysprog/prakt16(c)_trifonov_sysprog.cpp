#include <iostream>
#include <windows.h>
#include <string>

using namespace std;

struct Bayum {
    long long health = 2200000;
    int resist = 44;
    int damage = 73843;
    int specialDamage = 150000;
    int attackCooldown = 5;
    int specialCooldown = 10;
};

struct Player {
    long long health = 500000;
    int damage = 120000;
    int specialDamage = 30000;
    int attackCooldown = 2;
    int specialCooldown = 5;
    int defense = 20;
    int dodgeChance = 15;
    char name[64];
    long long dmg_done = 0;
    bool alive = true;
};

struct GameData {
    int p_count;
    Bayum boss;
    Player players[10];
    bool is_over;
    int winner;
};

int main() {
    setlocale(LC_ALL, "Russian");

    int n = 0;
    while (n < 1 || n > 10) {
        cout << "Введите число игроков (1-10): ";
        cin >> n;
    }

    HANDLE evStart = CreateEventA(NULL, TRUE, FALSE, "Local\\RaidEventStart");
    HANDLE evPause = CreateEventA(NULL, TRUE, TRUE, "Local\\RaidEventPause");
    HANDLE evStop = CreateEventA(NULL, TRUE, FALSE, "Local\\RaidEventStop");

    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    ZeroMemory(&pi, sizeof(pi));

    string cmdStr = "prakt16_trifonov_sysprog.exe " + to_string(n);
    char cmd[256];
    strcpy_s(cmd, sizeof(cmd), cmdStr.c_str());

    if (!CreateProcessA(NULL, cmd, NULL, NULL, FALSE, CREATE_NEW_CONSOLE, NULL, NULL, &si, &pi)) {
        cout << "Ошибка: не удалось запустить prakt16_trifonov_sysprog!" << endl;
        CloseHandle(evStart);
        CloseHandle(evPause);
        CloseHandle(evStop);
        return 1;
    }

    int menu = 0;
    while (menu != 5) {
        cout << "\nМеню" << endl;
        cout << "1. Старт" << endl;
        cout << "2. Пауза" << endl;
        cout << "3. Продолжить" << endl;
        cout << "4. Стоп" << endl;
        cout << "5. Выход" << endl;
        cout << "Введите цифру: ";
        cin >> menu;

        if (menu == 1) {
            cout << "Отправлен сигнал: Старт" << endl;
            SetEvent(evStart);
        }
        else if (menu == 2) {
            cout << "Отправлен сигнал: Пауза" << endl;
            ResetEvent(evPause);
        }
        else if (menu == 3) {
            cout << "Отправлен сигнал: Продолжить" << endl;
            SetEvent(evPause);
        }
        else if (menu == 4) {
            cout << "Отправлен сигнал: Стоп боя" << endl;
            SetEvent(evStop);
        }
        else if (menu == 5) {
            SetEvent(evStop);
        }
    }

    WaitForSingleObject(pi.hProcess, INFINITE);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);

    CloseHandle(evStart);
    CloseHandle(evPause);
    CloseHandle(evStop);
}