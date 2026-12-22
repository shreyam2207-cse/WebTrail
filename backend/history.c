#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "history.h"

/* Initialize browser history */
void history_init(BrowserHistory *history)
{
    history->head = NULL;
    history->current = NULL;
}

/* Create a new history node */
static HistoryNode *create_node(const char *url,
                                const char *title)
{
    HistoryNode *node;

    node = (HistoryNode *)malloc(sizeof(HistoryNode));

    if (node == NULL)
    {
        printf("Memory allocation failed!\n");
        return NULL;
    }

    strncpy(node->url, url, URL_SIZE - 1);
    node->url[URL_SIZE - 1] = '\0';

    strncpy(node->title, title, TITLE_SIZE - 1);
    node->title[TITLE_SIZE - 1] = '\0';

    node->prev = NULL;
    node->next = NULL;

    return node;
}

/* Delete forward history */
static void clear_forward_history(BrowserHistory *history)
{
    HistoryNode *temp;

    if (history->current == NULL)
        return;

    temp = history->current->next;

    while (temp != NULL)
    {
        HistoryNode *next_node = temp->next;

        free(temp);

        temp = next_node;
    }

    history->current->next = NULL;
}

/* Visit a new webpage */
int history_visit(BrowserHistory *history,
                  const char *url,
                  const char *title)
{
    HistoryNode *node;

    node = create_node(url, title);

    if (node == NULL)
        return 0;

    /* First webpage */
    if (history->current == NULL)
    {
        history->head = node;
        history->current = node;
        return 1;
    }

    /* Remove forward history */
    clear_forward_history(history);

    /* Connect new node */
    node->prev = history->current;

    history->current->next = node;

    history->current = node;

    return 1;
}

/* Navigate backward */
int history_back(BrowserHistory *history)
{
    if (history->current == NULL)
        return 0;

    if (history->current->prev == NULL)
        return 0;

    history->current = history->current->prev;

    return 1;
}

/* Navigate forward */
int history_forward(BrowserHistory *history)
{
    if (history->current == NULL)
        return 0;

    if (history->current->next == NULL)
        return 0;

    history->current = history->current->next;

    return 1;
}

/* Get current webpage URL */
const char *history_current_url(BrowserHistory *history)
{
    if (history->current == NULL)
        return NULL;

    return history->current->url;
}

/* Get current webpage title */
const char *history_current_title(BrowserHistory *history)
{
    if (history->current == NULL)
        return NULL;

    return history->current->title;
}

/* Display complete browsing history */
void history_display(BrowserHistory *history)
{
    HistoryNode *temp;

    if (history->head == NULL)
    {
        printf("\nBrowsing history is empty.\n");
        return;
    }

    printf("\n========== BROWSING HISTORY ==========\n");

    temp = history->head;

    while (temp != NULL)
    {
        if (temp == history->current)
            printf("-> CURRENT PAGE: ");
        else
            printf("   ");

        printf("%s | %s\n", temp->title, temp->url);

        temp = temp->next;
    }

    printf("=====================================\n");
}

/* Free complete browsing history */
void history_free(BrowserHistory *history)
{
    HistoryNode *temp;

    temp = history->head;

    while (temp != NULL)
    {
        HistoryNode *next_node = temp->next;

        free(temp);

        temp = next_node;
    }

    history->head = NULL;
    history->current = NULL;
}