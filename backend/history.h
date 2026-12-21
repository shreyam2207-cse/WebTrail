
#ifndef HISTORY_H
#define HISTORY_H

#define URL_LENGTH 256
#define TITLE_LENGTH 100

typedef struct HistoryNode
{
    char url[URL_LENGTH];
    char title[TITLE_LENGTH];

    struct HistoryNode *prev;
    struct HistoryNode *next;
} HistoryNode;

typedef struct BrowserHistory
{
    HistoryNode *head;
    HistoryNode *current;
} BrowserHistory;

/* Initialize browser history */
void history_init(BrowserHistory *history);

/* Visit a new website */
void history_visit(BrowserHistory *history,
                   const char *title,
                   const char *url);

/* Navigate backward */
int history_back(BrowserHistory *history);

/* Navigate forward */
int history_forward(BrowserHistory *history);

/* Get current website */
HistoryNode *history_current(BrowserHistory *history);

/* Display browsing history */
void history_display(BrowserHistory *history);

/* Delete a history entry */
int history_delete(BrowserHistory *history,
                   const char *url);

/* Free allocated memory */
void history_free(BrowserHistory *history);

#endif
