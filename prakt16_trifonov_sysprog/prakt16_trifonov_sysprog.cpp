#include <iostream>
#include <windows.h>
#include <time.h>
#include <string.h>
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
    int damage = 12000;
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

HANDLE evStart, evPause, evStop;
HANDLE mutexData;
GameData serverData;
DWORD start_time;

double get_time() {
    return (GetTickCount() - start_time) / 1000.0;
}

DWORD WINAPI PlayerFunc(LPVOID param) {
    int id = (int)(INT_PTR)param;
    HANDLE waitStart[] = { evStart, evStop };
    DWORD waitRes = WaitForMultipleObjects(2, waitStart, FALSE, INFINITE);
    if (waitRes == WAIT_OBJECT_0 + 1) return 0;

    int tick_attack = 0;
    int tick_special = 0;

    while (true) {
        for (int i = 0; i < 10; i++) {
            if (WaitForSingleObject(evStop, 0) == WAIT_OBJECT_0) return 0;
            if (WaitForSingleObject(evPause, 0) == WAIT_TIMEOUT) {
                HANDLE waitPause[] = { evPause, evStop };
                if (WaitForMultipleObjects(2, waitPause, FALSE, INFINITE) == WAIT_OBJECT_0 + 1) return 0;
            }
            Sleep(100);
        }

        WaitForSingleObject(mutexData, INFINITE);

        if (serverData.is_over || !serverData.players[id].alive) {
            ReleaseMutex(mutexData);
            break;
        }

        tick_attack++;
        tick_special++;

        if (tick_attack >= serverData.players[id].attackCooldown) {
            tick_attack = 0;
            if (serverData.boss.health > 0) {
                long long dmg = serverData.players[id].damage * (100 - serverData.boss.resist) / 100;
                serverData.boss.health -= dmg;
                serverData.players[id].dmg_done += dmg;
                long long current_hp = serverData.boss.health;
                if (current_hp < 0) current_hp = 0;
                cout << "Время " << get_time() << " сек | " << serverData.players[id].name << " ударил босса на " << dmg << " урон. хп босса: " << current_hp << endl;
            }
        }

        if (tick_special >= serverData.players[id].specialCooldown) {
            tick_special = 0;
            if (serverData.boss.health > 0) {
                long long dmg = serverData.players[id].specialDamage * (100 - serverData.boss.resist) / 100;
                serverData.boss.health -= dmg;
                serverData.players[id].dmg_done += dmg;
                long long current_hp = serverData.boss.health;
                if (current_hp < 0) current_hp = 0;
                cout << "Время " << get_time() << " сек | " << serverData.players[id].name << " спецатака на " << dmg << " урона, хп босса: " << current_hp << endl;
            }
        }

        if (serverData.boss.health <= 0) {
            serverData.is_over = true;
            serverData.winner = 2;
            SetEvent(evStop);
        }

        ReleaseMutex(mutexData);
    }
}

DWORD WINAPI BossFunc(LPVOID param) {
    HANDLE waitStart[] = { evStart, evStop };
    if (WaitForMultipleObjects(2, waitStart, FALSE, INFINITE) == WAIT_OBJECT_0 + 1) return 0;

    int tick_attack = 0;
    int tick_special = 0;

    while (true) {
        for (int i = 0; i < 10; i++) {
            if (WaitForSingleObject(evStop, 0) == WAIT_OBJECT_0) return 0;
            if (WaitForSingleObject(evPause, 0) == WAIT_TIMEOUT) {
                HANDLE waitPause[] = { evPause, evStop };
                if (WaitForMultipleObjects(2, waitPause, FALSE, INFINITE) == WAIT_OBJECT_0 + 1) return 0;
            }
            Sleep(100);
        }

        WaitForSingleObject(mutexData, INFINITE);
        if (serverData.is_over || serverData.boss.health <= 0) {
            ReleaseMutex(mutexData);
            break;
        }

        tick_attack++;
        tick_special++;
        int alive_indices[10];
        int alive_count = 0;
        for (int i = 0; i < serverData.p_count; i++) {
            if (serverData.players[i].alive) {
                alive_indices[alive_count] = i;
                alive_count++;
            }
        }

        if (alive_count == 0) {
            serverData.is_over = true;
            serverData.winner = 1;
            SetEvent(evStop);
            ReleaseMutex(mutexData);
            break;
        }

        if (tick_special >= serverData.boss.specialCooldown) {
            tick_special = 0;
            cout << "Время " << get_time() << " сек | Босс начинает массированную атаку на всех!"<< endl;
            int base_dmg = serverData.boss.specialDamage * (1.0 - 0.05 * (alive_count - 1));
            if (base_dmg < 0) base_dmg = 0;

            for (int i = 0; i < alive_count; i++) {
                int p_idx = alive_indices[i];

                if ((rand() % 100) < serverData.players[p_idx].dodgeChance) {
                    cout << "Время " << get_time() << " сек | " << serverData.players[p_idx].name << " увернулся от масс. атаки!"<< endl;
                    continue;
                }

                int final_dmg = base_dmg - serverData.players[p_idx].defense;
                if (final_dmg < 0) final_dmg = 0;

                serverData.players[p_idx].health -= final_dmg;
                cout << "Время " << get_time() << " сек | " << serverData.players[p_idx].name << " получил  " << final_dmg << " урона от масс. атаки! "<< endl;

                if (serverData.players[p_idx].health <= 0) {
                    serverData.players[p_idx].alive = false;
                    cout << "Время " << get_time() << " сек | " << serverData.players[p_idx].name <<" Умер!" << endl;
                }
            }
        }
        else if (tick_attack >= serverData.boss.attackCooldown) {
            tick_attack = 0;
            int r = rand() % alive_count;
            int target = alive_indices[r];

            if ((rand() % 100) < serverData.players[target].dodgeChance) {
                cout << "Время " << get_time() << " сек | " << serverData.players[target].name << " увернулся от обычной атаки!"<< endl;
            }
            else {
                int final_dmg = serverData.boss.damage - serverData.players[target].defense;
                if (final_dmg < 0) final_dmg = 0;

                serverData.players[target].health -= final_dmg;
                cout << "Время " << get_time() << " сек | Босс ударил " << serverData.players[target].name << " на " << final_dmg << " урона!"<< endl;

                if (serverData.players[target].health <= 0) {
                    serverData.players[target].alive = false;
                    cout << "Время " << get_time() << " сек | " << serverData.players[target].name << " Умер!" << endl;
                }
            }
        }

        bool someone_alive = false;
        for (int i = 0; i < serverData.p_count; i++) {
            if (serverData.players[i].alive) someone_alive = true;
        }
        if (!someone_alive) {
            serverData.is_over = true;
            serverData.winner = 1;
            SetEvent(evStop);
        }
        ReleaseMutex(mutexData);
    }
}

int main(int argc, char* argv[]) {
    setlocale(LC_ALL, "Russian");
    srand((unsigned)time(NULL));

    int count = 1;
    if (argc > 1) {
        count = atoi(argv[1]);
    }

    serverData.p_count = count;
    serverData.boss = Bayum();
    serverData.is_over = false;
    serverData.winner = 0;

    for (int i = 0; i < count; i++) {
        serverData.players[i] = Player();
        string nameStr = "Gamer_" + to_string(i + 1);
        strcpy_s(serverData.players[i].name, 64, nameStr.c_str());
    }

    evStart = CreateEventA(NULL, TRUE, FALSE, "Local\\RaidEventStart");
    evPause = CreateEventA(NULL, TRUE, TRUE, "Local\\RaidEventPause");
    evStop = CreateEventA(NULL, TRUE, FALSE, "Local\\RaidEventStop");
    mutexData = CreateMutexA(NULL, FALSE, "Local\\RaidMutexData");

    HANDLE waitEvents[] = { evStart, evStop };
    DWORD w = WaitForMultipleObjects(2, waitEvents, FALSE, INFINITE);
    if (w == WAIT_OBJECT_0 + 1) {
        cout << "Получен сигнал СТОП" << endl;
        return 0;
    }

    start_time = GetTickCount();
    cout << "Бой начался! Спавн потоков." << endl;

    HANDLE threads[11];
    int thread_count = 0;

    threads[thread_count++] = CreateThread(NULL, 0, BossFunc, NULL, 0, NULL);
    for (int i = 0; i < serverData.p_count; i++) {
        threads[thread_count++] = CreateThread(NULL, 0, PlayerFunc, (LPVOID)(INT_PTR)i, 0, NULL);
    }

    WaitForSingleObject(evStop, INFINITE);
    cout << "Бой завершен!" << endl;
    if (serverData.winner == 2) cout << "Игроки победили! Босс Баум поражен." << endl;
    else if (serverData.winner == 1) cout << "Босс победил! Весь рейд поражен." << endl;
    else cout << "Бой прерван досрочно." << endl;
    Player temp_players[10];
    for (int i = 0; i < serverData.p_count; i++) {
        temp_players[i] = serverData.players[i];
    }

    for (int i = 0; i < serverData.p_count - 1; i++) {
        for (int j = 0; j < serverData.p_count - i - 1; j++) {
            if (temp_players[j].dmg_done < temp_players[j + 1].dmg_done) {
                Player b = temp_players[j];
                temp_players[j] = temp_players[j + 1];
                temp_players[j + 1] = b;
            }
        }
    }

    cout << "\nСтатистика: Топ 3 игрока по урону" << endl;
    int limit = serverData.p_count;
    if (limit > 3) limit = 3;
    for (int i = 0; i < limit; i++) {
        cout << i + 1 << ". " << temp_players[i].name << " Нанесено урона: " << temp_players[i].dmg_done << endl;
    }
    for (int i = 0; i < thread_count; i++) {
        WaitForSingleObject(threads[i], INFINITE);
        CloseHandle(threads[i]);
    }
    CloseHandle(evStart);
    CloseHandle(evPause);
    CloseHandle(evStop);
    CloseHandle(mutexData);

    cout << "Бой окончен! Для закрытия нажмите Enter" << endl;
    cin.get();
}