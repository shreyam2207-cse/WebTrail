#ifndef TABS_H
#define TABS_H

#include "history.h"

#define MAX_TABS 10

typedef struct BrowserTab
{
    int tab_id;                       /* One-based ID, stable while open. */
    char tab_title[TITLE_LENGTH];
    BrowserHistory history;
} BrowserTab;

typedef struct TabManager
{
    BrowserTab tabs[MAX_TABS];
    int active_tab;                   /* Zero-based array index, or -1. */
    int tab_count;
} TabManager;

/* Initialize tab manager. */
void tabs_init(TabManager *manager);

/* Create a new active tab. Return 1 on success, 0 on failure. */
int tabs_create(TabManager *manager);

/* Switch to or close a tab by its displayed ID. Return 1 on success. */
int tabs_switch(TabManager *manager, int tab_id);
int tabs_close(TabManager *manager, int tab_id);

/* Get active tab (NULL if no tabs are open). */
BrowserTab *tabs_get_active(TabManager *manager);

/* Convenience access to the active tab's history. */
BrowserHistory *tabs_get_active_history(TabManager *manager);

/* Display all tabs. */
void tabs_display(TabManager *manager);

/* Search history across tabs by a case-sensitive title or URL substring. */
void tabs_search_history(TabManager *manager, const char *keyword);

/* Delete the first matching URL from a selected tab via the history module. */
int tabs_delete_history_entry(TabManager *manager, int tab_id,
                              const char *url);

/* Free all tab histories. */
void tabs_free(TabManager *manager);

#endif
