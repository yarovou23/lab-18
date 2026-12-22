#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <locale.h>

#define BUFFER_SIZE 50
#define MAX_MESSAGES 10000
#define MAX_ARCHIVE 20000

typedef struct
{
    int h;
    int m;
    int node;
    int requests;
    int failures;
} Event;

int isDuplicate(Event event,
    Event archive[],
    int archiveCount,
    Event buffer[],
    int bufferCount)
{
    int i;

    for (i = 0; i < archiveCount; i++)
    {
        if (archive[i].node == event.node &&
            archive[i].requests == event.requests)
        {
            return 1;
        }
    }

    for (i = 0; i < bufferCount; i++)
    {
        if (buffer[i].node == event.node &&
            buffer[i].requests == event.requests)
        {
            return 1;
        }
    }

    return 0;
}

void sortEvents(Event events[], int count)
{
    int i, j;

    for (i = 0; i < count - 1; i++)
    {
        for (j = 0; j < count - i - 1; j++)
        {
            if (events[j].failures < events[j + 1].failures)
            {
                Event temp = events[j];
                events[j] = events[j + 1];
                events[j + 1] = temp;
            }
        }
    }
}

int processBuffer(
    Event buffer[],
    int* bufferCount,
    Event archive[],
    int* archiveCount,
    FILE* file,
    int* writtenCount)
{
    int i;

    sortEvents(buffer, *bufferCount);

    for (i = 0; i < *bufferCount; i++)
    {
        if (*archiveCount >= MAX_ARCHIVE)
        {
            printf("Превышена вместимость архива!\n");
            return 0;
        }

        if (fprintf(file, "%02d:%02d %d %d %d\n",
            buffer[i].h,
            buffer[i].m,
            buffer[i].node,
            buffer[i].requests,
            buffer[i].failures) < 0)
        {
            printf("Ошибка записи в архив!\n");
            return 0;
        }

        archive[*archiveCount] = buffer[i];
        (*archiveCount)++;
        (*writtenCount)++;
    }

    if (fflush(file) != 0)
    {
        printf("Ошибка сохранения архива!\n");
        return 0;
    }

    *bufferCount = 0;

    return 1;
}

int main()
{
    setlocale(LC_ALL, "Russian");
    
    Event buffer[BUFFER_SIZE];

    static Event archive[MAX_ARCHIVE];

    int bufferCount = 0;
    int archiveCount = 0;

    int receivedCount = 0;
    int duplicateCount = 0;
    int writtenCount = 0;
    int invalidCount = 0;

    int messageCount;
    int searchThreshold;

    char line[256];

    FILE* file = NULL;

    printf("====================================\n");
    printf("       СЛУЖБА АВТОРИЗАЦИИ API\n");
    printf("====================================\n");


    FILE* oldFile = NULL;

    if (fopen_s(&oldFile, "events_archive.txt", "r") == 0
        && oldFile != NULL)
    {
        while (fgets(line, sizeof(line), oldFile) != NULL)
        {
            Event event;

            if (sscanf_s(line, "%d:%d %d %d %d",
                &event.h,
                &event.m,
                &event.node,
                &event.requests,
                &event.failures) == 5)
            {
                if (archiveCount >= MAX_ARCHIVE)
                {
                    fclose(oldFile);
                    printf("Размер архива превышен!\n");
                    return 1;
                }

                archive[archiveCount] = event;
                archiveCount++;
            }
        }

        fclose(oldFile);
    }

    printf("\nРанее сохранено событий: %d\n",
        archiveCount);


    printf("\nСколько сообщений необходимо получить? ");

    if (scanf_s("%d", &messageCount) != 1 ||
        messageCount < 0 ||
        messageCount > MAX_MESSAGES)
    {
        printf("Неверное количество сообщений!\n");
        return 1;
    }


    printf("\nВведите порог количества запросов для поиска: ");

    if (scanf_s("%d", &searchThreshold) != 1 ||
        searchThreshold < 0)
    {
        printf("Неверное значение порога!\n");
        return 1;
    }


    int ch;

    while ((ch = getchar()) != '\n' && ch != EOF)
    {
    }


    if (fopen_s(&file, "events_archive.txt", "a") != 0
        || file == NULL)
    {
        printf("Не удалось открыть файл архива!\n");
        return 1;
    }


    for (int i = 0; i < messageCount; i++)
    {
        Event event;
        char extra;

        printf("\nСообщение №%d\n", i + 1);

        printf("Введите сообщение (ЧЧ:ММ узел запросы ошибки):\n");

        if (fgets(line, sizeof(line), stdin) == NULL)
        {
            printf("Ошибка ввода данных!\n");
            fclose(file);
            return 1;
        }

        receivedCount++;


        if (sscanf_s(line, "%d:%d %d %d %d %c",
            &event.h,
            &event.m,
            &event.node,
            &event.requests,
            &event.failures,
            &extra, 1) != 5)
        {
            printf("Неверный формат сообщения!\n");
            invalidCount++;
        }
        else if (
            event.h < 0 || event.h > 23 ||
            event.m < 0 || event.m > 59 ||
            event.node <= 0 ||
            event.requests < 0 ||
            event.failures < 0 ||
            event.failures > event.requests)
        {
            printf("Недопустимые значения события!\n");
            invalidCount++;
        }
        else if (isDuplicate(
            event,
            archive,
            archiveCount,
            buffer,
            bufferCount))
        {
            printf("Дубликат события отклонён!\n");
            duplicateCount++;
        }
        else
        {
            buffer[bufferCount] = event;
            bufferCount++;

            printf("Событие принято!\n");
        }


        if ((i + 1) % BUFFER_SIZE == 0)
        {
            printf("\n--- СОХРАНЕНИЕ БУФЕРА ---\n");

            if (!processBuffer(
                buffer,
                &bufferCount,
                archive,
                &archiveCount,
                file,
                &writtenCount))
            {
                fclose(file);
                return 1;
            }

            printf("Буфер успешно сохранён!\n");
        }
    }


    if (bufferCount > 0)
    {
        printf("\n--- СОХРАНЕНИЕ ОСТАВШИХСЯ СОБЫТИЙ ---\n");

        if (!processBuffer(
            buffer,
            &bufferCount,
            archive,
            &archiveCount,
            file,
            &writtenCount))
        {
            fclose(file);
            return 1;
        }
    }

    fclose(file);


    sortEvents(archive, archiveCount);


    if (fopen_s(&file, "events_archive.txt", "w") != 0
        || file == NULL)
    {
        printf("Не удалось обновить файл архива!\n");
        return 1;
    }

    for (int i = 0; i < archiveCount; i++)
    {
        fprintf(file, "%02d:%02d %d %d %d\n",
            archive[i].h,
            archive[i].m,
            archive[i].node,
            archive[i].requests,
            archive[i].failures);
    }

    fclose(file);


    printf("\n====================================\n");
    printf("           РЕЗУЛЬТАТЫ ПОИСКА\n");
    printf("====================================\n");

    int foundCount = 0;

    for (int i = 0; i < archiveCount; i++)
    {
        if (archive[i].requests > searchThreshold)
        {
            printf("\nВремя: %02d:%02d\n",
                archive[i].h,
                archive[i].m);

            printf("Узел: %d\n", archive[i].node);
            printf("Количество запросов: %d\n", archive[i].requests);
            printf("Количество ошибок: %d\n", archive[i].failures);

            foundCount++;
        }
    }

    if (foundCount == 0)
    {
        printf("Подходящие события не найдены.\n");
    }


    printf("\n====================================\n");
    printf("          ИТОГОВАЯ СТАТИСТИКА\n");
    printf("====================================\n");

    printf("Получено сообщений: %d\n", receivedCount);
    printf("Некорректных сообщений: %d\n", invalidCount);
    printf("Количество дубликатов: %d\n", duplicateCount);
    printf("Записано в архив: %d\n", writtenCount);
    printf("Всего записей в архиве: %d\n", archiveCount);
    printf("Найдено по условию поиска: %d\n", foundCount);

    printf("\n====================================\n");
    printf("          КОНЕЦ ОТЧЁТА\n");
    printf("====================================\n");

    printf("\nАрхив сохранён в файле events_archive.txt\n");

    return 0;
}
