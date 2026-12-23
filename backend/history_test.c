#include <stdio.h>
#include <string.h>

#include "history.h"

void remove_newline(char *str)
{
    str[strcspn(str, "\n")] = '\0';
}

static int delete_test(const char *name, int passed)
{
    printf("%s: %s\n", name, passed ? "PASS" : "FAIL");

    return passed;
}

static void run_delete_tests(void)
{
    BrowserHistory history;
    HistoryNode *head_before;
    HistoryNode *current_before;
    int passed;

    passed = 1;

    /* Delete the first entry */
    history_init(&history);
    history_visit(&history, "First", "http://first.example");
    history_visit(&history, "Second", "http://second.example");
    history_visit(&history, "Third", "http://third.example");

    passed &= delete_test(
        "Delete first entry",
        history_delete(&history, "http://first.example") &&
        history.head != NULL &&
        strcmp(history.head->url, "http://second.example") == 0 &&
        history.head->prev == NULL &&
        history.current != NULL &&
        strcmp(history.current->url, "http://third.example") == 0);
    history_free(&history);

    /* Delete a middle entry */
    history_init(&history);
    history_visit(&history, "First", "http://first.example");
    history_visit(&history, "Second", "http://second.example");
    history_visit(&history, "Third", "http://third.example");

    passed &= delete_test(
        "Delete middle entry",
        history_delete(&history, "http://second.example") &&
        history.head != NULL &&
        history.head->next != NULL &&
        strcmp(history.head->next->url, "http://third.example") == 0 &&
        history.head->next->prev == history.head &&
        history.current != NULL &&
        strcmp(history.current->url, "http://third.example") == 0);
    history_free(&history);

    /* Delete the last entry */
    history_init(&history);
    history_visit(&history, "First", "http://first.example");
    history_visit(&history, "Second", "http://second.example");
    history_visit(&history, "Third", "http://third.example");

    passed &= delete_test(
        "Delete last entry",
        history_delete(&history, "http://third.example") &&
        history.current != NULL &&
        strcmp(history.current->url, "http://second.example") == 0 &&
        history.current->next == NULL);
    history_free(&history);

    /* Delete the current middle entry */
    history_init(&history);
    history_visit(&history, "First", "http://first.example");
    history_visit(&history, "Second", "http://second.example");
    history_visit(&history, "Third", "http://third.example");
    history_back(&history);

    passed &= delete_test(
        "Delete current entry",
        history_delete(&history, "http://second.example") &&
        history.current != NULL &&
        strcmp(history.current->url, "http://third.example") == 0 &&
        history.current->prev != NULL &&
        strcmp(history.current->prev->url, "http://first.example") == 0);
    history_free(&history);

    /* Delete the only entry */
    history_init(&history);
    history_visit(&history, "Only", "http://only.example");

    passed &= delete_test(
        "Delete only entry",
        history_delete(&history, "http://only.example") &&
        history.head == NULL &&
        history.current == NULL);
    history_free(&history);

    /* Delete a nonexistent URL */
    history_init(&history);
    history_visit(&history, "First", "http://first.example");
    history_visit(&history, "Second", "http://second.example");
    head_before = history.head;
    current_before = history.current;

    passed &= delete_test(
        "Delete nonexistent URL",
        history_delete(&history, "http://missing.example") == 0 &&
        history.head == head_before &&
        history.current == current_before &&
        history.head->next == current_before &&
        history.head->next->prev == history.head &&
        history.current->next == NULL);
    history_free(&history);

    /* Delete with a NULL history pointer */
    passed &= delete_test(
        "Delete with NULL history",
        history_delete(NULL, "http://example.com") == 0);

    /* Delete with a NULL URL */
    history_init(&history);
    history_visit(&history, "First", "http://first.example");
    history_visit(&history, "Second", "http://second.example");
    head_before = history.head;
    current_before = history.current;

    passed &= delete_test(
        "Delete with NULL URL",
        history_delete(&history, NULL) == 0 &&
        history.head == head_before &&
        history.current == current_before &&
        history.head->next == current_before &&
        history.head->next->prev == history.head &&
        history.current->next == NULL);
    history_free(&history);

    printf("\nDelete tests: %s\n", passed ? "PASS" : "FAIL");
}

int main()
{
    BrowserHistory history;
    int choice;

    char url[URL_LENGTH];
    char title[TITLE_LENGTH];

    history_init(&history);

    while (1)
    {
        printf("\n========== WEBTRAIL ==========\n");
        printf("1. Visit New Webpage\n");
        printf("2. Back\n");
        printf("3. Forward\n");
        printf("4. Display History\n");
        printf("5. Show Current Page\n");
        printf("6. Run Delete Tests\n");
        printf("7. Exit\n");

        printf("Enter your choice: ");
        scanf("%d", &choice);

        getchar();

        switch (choice)
        {
            case 1:
                printf("Enter webpage title: ");
                fgets(title, TITLE_LENGTH, stdin);
                remove_newline(title);

                printf("Enter webpage URL: ");
                fgets(url, URL_LENGTH, stdin);
                remove_newline(url);

                history_visit(&history, title, url);
                printf("\nWebpage visit requested.\n");

                break;

            case 2:
                if (history_back(&history))
                    printf("\nMoved Back successfully!\n");
                else
                    printf("\nNo previous webpage available.\n");

                break;

            case 3:
                if (history_forward(&history))
                    printf("\nMoved Forward successfully!\n");
                else
                    printf("\nNo next webpage available.\n");

                break;

            case 4:
                history_display(&history);
                break;

            case 5:
                if (history_current(&history) != NULL)
                {
                    printf("\nCurrent Page: %s\n",
                           history_current(&history)->title);

                    printf("URL: %s\n",
                           history_current(&history)->url);
                }
                else
                {
                    printf("\nNo webpage visited yet.\n");
                }

                break;

            case 6:
                run_delete_tests();
                break;

            case 7:
                history_free(&history);

                printf("\nExiting WebTrail...\n");

                return 0;

            default:
                printf("\nInvalid choice!\n");
        }
    }

    return 0;
}