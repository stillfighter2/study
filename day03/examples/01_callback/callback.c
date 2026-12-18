#include <stdio.h>

typedef int (*Operation)(int, int);

typedef void (*AlarmCallback)(int temperature, void *user_data);

typedef struct {
    int threshold;
    AlarmCallback callback;
    void *user_data;
} Monitor;

typedef struct {
    int alarm_count;
} Statistics;

static int add(int a, int b)
{
    return a + b;
}

static int multiply(int a, int b)
{
    return a * b;
}

static void register_alarm(
    Monitor *monitor,
    AlarmCallback callback,
    void *user_data
)
{
    monitor->callback = callback;
    monitor->user_data = user_data;
}

static void print_alarm(int temperature, void *user_data)
{
    Statistics *stats = user_data;

    if (stats == NULL) {
        return;
    }

    ++stats->alarm_count;

    printf(
        "[ALARM] temperature=%d count=%d\n",
        temperature,
        stats->alarm_count
    );
}

static void check_temperature(
    const Monitor *monitor,
    int temperature
)
{
    printf("[SAMPLE] temperature=%d\n", temperature);

    if (temperature >= monitor->threshold &&
        monitor->callback != NULL) {
        monitor->callback(temperature, monitor->user_data);
    }
}

int main(void)
{
    Operation op = add;

    printf("add=%d\n", op(3, 5));

    op = multiply;

    printf("multiply=%d\n", op(3, 5));

    Monitor monitor = {
        .threshold = 80,
        .callback = NULL,
        .user_data = NULL
    };

    Statistics stats = {0};

    register_alarm(&monitor, print_alarm, &stats);

    check_temperature(&monitor, 65);
    check_temperature(&monitor, 80);
    check_temperature(&monitor, 91);

    register_alarm(&monitor, NULL, NULL);

    check_temperature(&monitor, 95);

    printf("total alarms=%d\n", stats.alarm_count);

    return 0;
}
