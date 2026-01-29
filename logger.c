#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
    #include <windows.h>
    #define sleep_sec(s) Sleep((s)*1000)
#else
    #include <unistd.h>
    #define sleep_sec(s) sleep(s)
#endif

// Получить текущее время в строку
void get_time_str(char* buf, size_t len) {
    time_t t = time(NULL);
    struct tm tm_info;
#ifdef _WIN32
    localtime_s(&tm_info, &t);
#else
    localtime_r(&t, &tm_info);
#endif
    strftime(buf, len, "%Y-%m-%d %H:%M:%S", &tm_info);
}

// Удалить старые записи из файла (оставить только последние N строк)
void trim_log(const char* filename, int max_lines) {
    FILE* f = fopen(filename, "r");
    if (!f) return;

    char** lines = (char**)malloc(max_lines * sizeof(char*));
    for (int i = 0; i < max_lines; i++) {
        lines[i] = (char*)malloc(200);
    }

    int total = 0;
    char line[200];
    while (fgets(line, sizeof(line), f)) {
        if (total >= max_lines) {
            // Сдвигаем: удаляем первую строку
            for (int i = 0; i < max_lines - 1; i++) {
                strcpy(lines[i], lines[i+1]);
            }
            strcpy(lines[max_lines - 1], line);
        } else {
            strcpy(lines[total], line);
            total++;
        }
    }
    fclose(f);

    f = fopen(filename, "w");
    for (int i = 0; i < total; i++) {
        fputs(lines[i], f);
        free(lines[i]);
    }
    free(lines);
    fclose(f);
}

int main() {
    FILE* f;
    double temp;
    double hour_sum = 0.0;
    int hour_count = 0;
    double day_sum = 0.0;
    int day_count = 0;

    int last_hour = -1;
    int last_day = -1;

    printf("Запущен логгер температуры...\n");
    printf("Логи: temp_raw.log, temp_hourly.log, temp_daily.log\n");

    while (1) {
        // Читаем температуру
        f = fopen("sensor_data.txt", "r");
        if (f) {
            if (fscanf(f, "%lf", &temp) == 1) {
                char time_str[100];
                get_time_str(time_str, sizeof(time_str));

                // Пишем в raw-лог
                FILE* raw = fopen("temp_raw.log", "a");
                if (raw) {
                    fprintf(raw, "%s | %.1f\n", time_str, temp);
                    fclose(raw);
                    // Оставляем только последние ~1728 записей (24 ч * 60 мин * 6 замеров/мин при 10 сек)
                    trim_log("temp_raw.log", 1728);
                }

                // Добавляем к сумме часа и дня
                hour_sum += temp;
                hour_count++;
                day_sum += temp;
                day_count++;

                // Проверяем, сменился ли час
                time_t t = time(NULL);
                struct tm tm_info;
#ifdef _WIN32
                localtime_s(&tm_info, &t);
#else
                localtime_r(&t, &tm_info);
#endif
                int current_hour = tm_info.tm_hour;
                int current_day = tm_info.tm_yday; // день года (0–365)

                if (last_hour != -1 && current_hour != last_hour) {
                    // Записываем среднюю за час
                    double avg = hour_sum / hour_count;
                    FILE* hourly = fopen("temp_hourly.log", "a");
                    if (hourly) {
                        char date_str[20];
                        strftime(date_str, sizeof(date_str), "%Y-%m-%d %H:00", &tm_info);
                        fprintf(hourly, "%s | %.2f\n", date_str, avg);
                        fclose(hourly);
                        trim_log("temp_hourly.log", 720); // 30 дней * 24 часа
                    }
                    hour_sum = 0.0;
                    hour_count = 0;
                }
                last_hour = current_hour;

                if (last_day != -1 && current_day != last_day) {
                    // Записываем среднюю за день
                    double avg = day_sum / day_count;
                    FILE* daily = fopen("temp_daily.log", "a");
                    if (daily) {
                        char date_str[20];
                        strftime(date_str, sizeof(date_str), "%Y-%m-%d", &tm_info);
                        fprintf(daily, "%s | %.2f\n", date_str, avg);
                        fclose(daily);
                        // Не обрезаем — весь год
                    }
                    day_sum = 0.0;
                    day_count = 0;
                }
                last_day = current_day;
            }
            fclose(f);
        }

        sleep_sec(10); // читаем каждые 10 секунд
    }
    return 0;
}