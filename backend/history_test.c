#include <stdio.h>
#include <string.h>

#include "history.h"

void remove_newline(char *str)
{
    str[strcspn(str, "\n")] = '\0';
}

int main()
{
    BrowserHistory history;
    int choice;

    char url[URL_SIZE];
    char title[TITLE_SIZE];

    history_init(&history);

    while (1)
    {
        printf("\n========== WEBTRAIL ==========\n");
        printf("1. Visit New Webpage\n");
        printf("2. Back\n");
        printf("3. Forward\n");
        printf("4. Display History\n");
        printf("5. Show Current Page\n");
        printf("6. Exit\n");

        printf("Enter your choice: ");
        scanf("%d", &choice);

        getchar();

        switch (choice)
        {
            case 1:
                printf("Enter webpage title: ");
                fgets(title, TITLE_SIZE, stdin);
                remove_newline(title);

                printf("Enter webpage URL: ");
                fgets(url, URL_SIZE, stdin);
                remove_newline(url);

                if (history_visit(&history, url, title))
                    printf("\nWebpage visited successfully!\n");
                else
                    printf("\nFailed to visit webpage.\n");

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
                if (history_current_url(&history) != NULL)
                {
                    printf("\nCurrent Page: %s\n",
                           history_current_title(&history));

                    printf("URL: %s\n",
                           history_current_url(&history));
                }
                else
                {
                    printf("\nNo webpage visited yet.\n");
                }

                break;

            case 6:
                history_free(&history);

                printf("\nExiting WebTrail...\n");

                return 0;

            default:
                printf("\nInvalid choice!\n");
        }
    }

    return 0;
}