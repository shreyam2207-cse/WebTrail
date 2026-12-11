
#ifndef TABS_H
#define TABS_H

#include "history.h"

#define MAX_TABS 10

typedef struct BrowserTab
{
    int tab_id;
    char tab_title[TITLE_LENGTH];
    BrowserHistory history;
} BrowserTab;

typedef struct TabManager
{
    BrowserTab tabs[MAX_TABS];
    int active_tab;
    int tab_count;
} TabManager;

/* Initialize tab manager */
void tabs_init(TabManager *manager);

/* Create a new tab */
int tabs_create(TabManager *manager);

/* Switch active tab */
int tabs_switch(TabManager *manager, int tab_id);

/* Close a tab */
int tabs_close(TabManager *manager, int tab_id);

/* Get active tab */
BrowserTab *tabs_get_active(TabManager *manager);

/* Display all tabs */
void tabs_display(TabManager *manager);

/* Search history across tabs */
void tabs_search_history(TabManager *manager,
                         const char *keyword);

/* Free all tab histories */
void tabs_free(TabManager *manager);

#endif
