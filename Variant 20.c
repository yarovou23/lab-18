#include <stdio.h>

struct Motorcycle {
    char brand[30];
    int year;
    char date[11];
    double power;
    int damaged;
};


void inputMotorcycle(struct Motorcycle *m) {
    printf("Марка: ");
    scanf("%29s", m->brand);

    printf("Год выпуска: ");
    scanf("%d", &m->year);

    printf("Дата регистрации (ДД.ММ.ГГГГ): ");
    scanf("%10s", m->date);

    printf("Мощность: ");
    scanf("%lf", &m->power);

    printf("Есть повреждения? (1 - да, 0 - нет): ");
    scanf("%d", &m->damaged);
}


void printMotorcycle(struct Motorcycle *m) {
    printf("Марка: %s\n", m->brand);
    printf("Год выпуска: %d\n", m->year);
    printf("Дата регистрации: %s\n", m->date);
    printf("Мощность: %.1f л.с.\n", m->power);
    printf("Повреждения: есть\n");
    printf("-------------------------\n");
}

int main() {
    struct Motorcycle m1, m2, m3;

    struct Motorcycle *m[3];

    struct Motorcycle *temp;

    int i, j;
    int count = 0;

    m[0] = &m1;
    m[1] = &m2;
    m[2] = &m3;

    for (i = 0; i < 3; i++) {
        printf("\nВведите данные мотоцикла %d:\n", i + 1);
        inputMotorcycle(m[i]);
    }

    for (i = 0; i < 3; i++) {
        for (j = i + 1; j < 3; j++) {
            if (m[i]->damaged == 1 &&
                m[j]->damaged == 1 &&
                m[i]->power < m[j]->power) {

                temp = m[i];
                m[i] = m[j];
                m[j] = temp;
            }
        }
    }

    for (i = 0; i < 3; i++) {
        if (m[i]->damaged == 1) {
            count++;
        }
    }

    // Вывод результата
    printf("\nПоврежденные мотоциклы:\n");

    if (count == 0) {
        printf("Поврежденных мотоциклов нет.\n");
    } else {
        for (i = 0; i < 3; i++) {
            if (m[i]->damaged == 1) {
                printMotorcycle(m[i]);
            }
        }
    }

    return 0;
}