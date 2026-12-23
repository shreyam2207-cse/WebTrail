#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

#include "tabs.h"

/* Read a full line, discarding excess characters to protect later prompts. */
static int read_line(const char *prompt, char *buffer, size_t size)
{
    for (;;)
    {
        printf("%s", prompt);
        if (fgets(buffer, (int)size, stdin) == NULL)
            return 0;

        size_t len = strcspn(buffer, "\r\n");
        if (buffer[len] != '\0')
        {
            buffer[len] = '\0';
            return 1;
        }

        /* A line that exactly fits, with newline still in stdin, is valid. */
        int ch = getchar();
        if (ch == '\n' || ch == EOF)
            return 1;
        if (ch == '\r')
        {
            ch = getchar();
            if (ch == '\n' || ch == EOF)
                return 1;
        }

        while (ch != '\n' && ch != EOF)
            ch = getchar();
        printf("Input too long. Maximum %zu characters.\n", size - 1);
    }
}

static int read_int(const char *prompt, int *value)
{
    char buffer[64];
    for (;;)
    {
        char *end;
        if (!read_line(prompt, buffer, sizeof(buffer)))
            return 0;

        errno = 0;
        long number = strtol(buffer, &end, 10);
        char *first_end = end;
        while (*end == ' ' || *end == '\t')
            ++end;

        if (first_end != buffer && *end == '\0' && errno == 0 &&
            number >= INT_MIN && number <= INT_MAX)
        {
            *value = (int)number;
            return 1;
        }

        printf("Please enter a valid integer.\n");
    }
}

static BrowserHistory *require_active(TabManager *manager)
{
    BrowserHistory *history = tabs_get_active_history(manager);
    if (history == NULL)
        printf("\nCreate a tab first!\n");
    return history;
}

static void show_current(BrowserHistory *history)
{
    HistoryNode *page = history_current(history);
    if (page != NULL)
        printf("Current page: %s | %s\n", page->title, page->url);
    else
        printf("Browsing history is empty.\n");
}

static int run_menu(void)
{
    TabManager manager;
    tabs_init(&manager);
    tabs_create(&manager);

    for (;;)
    {
        int choice;
        int tab_id;
        char url[URL_LENGTH];
        char title[TITLE_LENGTH];
        char keyword[URL_LENGTH];
        BrowserHistory *history;

        printf("\n========== WEBTRAIL TAB MANAGER ==========\n"
               "1. Create New Tab\n"
               "2. Switch Tab\n"
               "3. Close Tab\n"
               "4. Display All Tabs\n"
               "5. Visit Webpage in Active Tab\n"
               "6. Back\n"
               "7. Forward\n"
               "8. Display Active Tab History\n"
               "9. Search History\n"
               "10. Delete History Entry\n"
               "11. Exit\n");

        if (!read_int("Enter choice: ", &choice))
            break;

        switch (choice)
        {
            case 1:
                tabs_create(&manager);
                break;

            case 2:
                if (!read_int("Enter tab number: ", &tab_id))
                    goto done;
                tabs_switch(&manager, tab_id);
                break;

            case 3:
                if (!read_int("Enter tab number to close: ", &tab_id))
                    goto done;
                tabs_close(&manager, tab_id);
                break;

            case 4:
                tabs_display(&manager);
                break;

            case 5:
                history = require_active(&manager);
                if (history == NULL)
                    break;
                if (!read_line("Enter webpage title: ", title, sizeof(title)) ||
                    !read_line("Enter webpage URL: ", url, sizeof(url)))
                    goto done;
                if (title[0] == '\0' || url[0] == '\0')
                {
                    printf("Title and URL cannot be empty.\n");
                    break;
                }
                /* Shared history.h specifies title BEFORE url. */
                history_visit(history, title, url);
                tabs_get_active(&manager);
                show_current(history);
                break;

            case 6:
                history = require_active(&manager);
                if (history != NULL)
                {
                    if (!history_back(history))
                        printf("No previous webpage.\n");
                    tabs_get_active(&manager);
                    show_current(history);
                }
                break;

            case 7:
                history = require_active(&manager);
                if (history != NULL)
                {
                    if (!history_forward(history))
                        printf("No next webpage.\n");
                    tabs_get_active(&manager);
                    show_current(history);
                }
                break;

            case 8:
                history = require_active(&manager);
                if (history != NULL)
                {
                    if (history->head == NULL)
                        printf("Browsing history is empty.\n");
                    else
                        history_display(history);
                }
                break;

            case 9:
                if (!read_line("Enter title or URL keyword: ",
                               keyword, sizeof(keyword)))
                    goto done;
                tabs_search_history(&manager, keyword);
                break;

            case 10:
                if (!read_int("Enter tab number: ", &tab_id) ||
                    !read_line("Enter exact URL to delete: ", url, sizeof(url)))
                    goto done;
                tabs_delete_history_entry(&manager, tab_id, url);
                break;

            case 11:
                goto done;

            default:
                printf("\nInvalid choice!\n");
        }
    }

done:
    tabs_free(&manager);
    printf("\nExiting WebTrail...\n");
    return EXIT_SUCCESS;
}

/* Optional non-interactive regression tests, run with --self-test. */
#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL (%s:%d): %s\n", __FILE__, __LINE__, #condition); \
        tabs_free(&manager); \
        return EXIT_FAILURE; \
    } \
} while (0)

static int current_is(BrowserHistory *history, const char *title)
{
    HistoryNode *node = history_current(history);
    return node != NULL && strcmp(node->title, title) == 0;
}

static int run_self_test(void)
{
    TabManager manager;
    tabs_init(&manager);
    CHECK(manager.tab_count == 0);
    CHECK(manager.active_tab == -1);
    CHECK(tabs_get_active(&manager) == NULL);
    CHECK(!tabs_switch(&manager, 1));
    CHECK(!tabs_close(&manager, 1));

    CHECK(tabs_create(&manager));
    CHECK(tabs_create(&manager));
    CHECK(tabs_create(&manager));
    CHECK(manager.tab_count == 3);
    CHECK(tabs_get_active(&manager)->tab_id == 3);
    CHECK(tabs_get_active_history(&manager)->head == NULL);
    CHECK(tabs_switch(&manager, 1));

    BrowserHistory *first = tabs_get_active_history(&manager);
    history_visit(first, "Google", "https://google.com");
    history_visit(first, "YouTube", "https://youtube.com");
    history_visit(first, "Example", "https://example.com");
    CHECK(current_is(first, "Example"));

    CHECK(tabs_switch(&manager, 2));
    BrowserHistory *second = tabs_get_active_history(&manager);
    history_visit(second, "Wikipedia", "https://wikipedia.org");
    CHECK(second != first);
    CHECK(current_is(second, "Wikipedia"));
    CHECK(tabs_switch(&manager, 1));
    CHECK(current_is(first, "Example"));
    CHECK(history_back(first));
    CHECK(current_is(first, "YouTube"));
    CHECK(history_forward(first));
    CHECK(current_is(first, "Example"));
    CHECK(current_is(second, "Wikipedia"));
    CHECK(strcmp(tabs_get_active(&manager)->tab_title, "Example") == 0);

    /* Search output is also exercised by a scripted menu test. */
    tabs_search_history(&manager, "Google");
    tabs_search_history(&manager, "wikipedia.org");
    tabs_search_history(&manager, "nonexistent");

    CHECK(tabs_delete_history_entry(&manager, 1, "https://youtube.com"));
    CHECK(first->head != NULL && first->head->next != NULL);
    CHECK(strcmp(first->head->next->title, "Example") == 0);
    CHECK(first->head->next->prev == first->head);
    CHECK(!tabs_delete_history_entry(&manager, 1, "https://youtube.com"));
    CHECK(!tabs_delete_history_entry(&manager, 99, "https://example.com"));
    CHECK(history_back(first));
    CHECK(current_is(first, "Google"));
    CHECK(history_forward(first));
    CHECK(current_is(first, "Example"));

    CHECK(tabs_delete_history_entry(&manager, 1, "https://example.com"));
    CHECK(current_is(first, "Google"));
    CHECK(tabs_delete_history_entry(&manager, 1, "https://google.com"));
    CHECK(first->head == NULL && first->current == NULL);
    CHECK(current_is(second, "Wikipedia"));

    CHECK(tabs_switch(&manager, 3));
    CHECK(tabs_close(&manager, 2));
    CHECK(manager.tab_count == 2);
    CHECK(tabs_get_active(&manager)->tab_id == 3);
    CHECK(tabs_close(&manager, 3));
    CHECK(tabs_get_active(&manager)->tab_id == 1);
    CHECK(tabs_create(&manager));
    CHECK(tabs_create(&manager));
    CHECK(tabs_switch(&manager, 2));
    CHECK(tabs_close(&manager, 2));
    CHECK(tabs_get_active(&manager)->tab_id == 3);
    CHECK(!tabs_switch(&manager, 2));

    while (manager.tab_count < MAX_TABS)
    {
        CHECK(tabs_create(&manager));
        CHECK(tabs_get_active_history(&manager)->head == NULL);
    }
    CHECK(!tabs_create(&manager));
    CHECK(manager.tab_count == MAX_TABS);
    tabs_display(&manager);

    while (manager.tab_count > 0)
        CHECK(tabs_close(&manager, manager.tabs[0].tab_id));
    CHECK(tabs_get_active(&manager) == NULL);
    CHECK(manager.active_tab == -1);

    CHECK(tabs_create(&manager));
    history_visit(tabs_get_active_history(&manager), "Final", "https://final.test");
    tabs_free(&manager);
    CHECK(manager.tab_count == 0 && manager.active_tab == -1);
    tabs_free(&manager);

    printf("\nAll tab management self-tests passed.\n");
    return EXIT_SUCCESS;
}

int main(int argc, char *argv[])
{
    if (argc == 2 && strcmp(argv[1], "--self-test") == 0)
        return run_self_test();
    if (argc != 1)
    {
        fprintf(stderr, "Usage: %s [--self-test]\n", argv[0]);
        return EXIT_FAILURE;
    }
    return run_menu();
}
