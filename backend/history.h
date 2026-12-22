#ifndef HISTORY_H
#define HISTORY_H

#define URL_SIZE 200
#define TITLE_SIZE 100

typedef struct HistoryNode
{
    char url[URL_SIZE];
    char title[TITLE_SIZE];

    struct HistoryNode *prev;
    struct HistoryNode *next;

} HistoryNode;

typedef struct
{
    HistoryNode *head;
    HistoryNode *current;

} BrowserHistory;

void history_init(BrowserHistory *history);

int history_visit(BrowserHistory *history,
                  const char *url,
                  const char *title);

int history_back(BrowserHistory *history);

int history_forward(BrowserHistory *history);

const char *history_current_url(BrowserHistory *history);

const char *history_current_title(BrowserHistory *history);

void history_display(BrowserHistory *history);

void history_free(BrowserHistory *history);

#endif
