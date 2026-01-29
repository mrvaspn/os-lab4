#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#ifdef _WIN32
    #include <windows.h>
    #define sleep_sec(s) Sleep((s)*1000)
#else
    #include <unistd.h>
    #define sleep_sec(s) sleep(s)
#endif

int main() {
    FILE* f;
    srand(time(NULL));

    printf("Запущен имитатор датчика температуры...\n");
    printf("Данные пишутся в sensor_data.txt\n");

    while (1) {
        // Генерируем температуру от 18.0 до 28.0
        double temp = 18.0 + (rand() / (double)RAND_MAX) * 10.0;

        f = fopen("sensor_data.txt", "w");
        if (f) {
            fprintf(f, "%.1f\n", temp);
            fclose(f);
        }

        sleep_sec(5); // ждём 5 секунд
    }
    return 0;
}