#include <stdio.h>
#include <string.h>
#include "tabs.h"

/* Resolve a stable, displayed tab ID to its current array index. */
static int find_tab_index(const TabManager *manager, int tab_id)
{
    for (int i = 0; i < manager->tab_count; ++i)
    {
        if (manager->tabs[i].tab_id == tab_id)
            return i;
    }
    return -1;
}

/* Keep the cached title synchronized with the current history node. */
static void refresh_title(BrowserTab *tab)
{
    HistoryNode *page = history_current(&tab->history);
    snprintf(tab->tab_title, sizeof(tab->tab_title), "%s",
             page != NULL ? page->title : "Empty Tab");
}

void tabs_init(TabManager *manager)
{
    memset(manager, 0, sizeof(*manager));
    manager->active_tab = -1;
}

int tabs_create(TabManager *manager)
{
    if (manager->tab_count >= MAX_TABS)
    {
        printf("\nMaximum number of tabs reached!\n");
        return 0;
    }

    /* Reuse a vacant ID without renumbering the remaining open tabs. */
    int tab_id = 1;
    while (find_tab_index(manager, tab_id) != -1)
        ++tab_id;

    BrowserTab *tab = &manager->tabs[manager->tab_count];
    tab->tab_id = tab_id;
    history_init(&tab->history);
    refresh_title(tab);

    manager->active_tab = manager->tab_count;
    ++manager->tab_count;

    printf("\nNew tab created successfully! (Tab %d)\n", tab_id);
    return 1;
}

int tabs_switch(TabManager *manager, int tab_id)
{
    int index = find_tab_index(manager, tab_id);
    if (index == -1)
    {
        printf("\nInvalid tab number!\n");
        return 0;
    }

    manager->active_tab = index;
    refresh_title(&manager->tabs[index]);
    printf("\nSwitched to Tab %d successfully!\n", tab_id);
    return 1;
}

int tabs_close(TabManager *manager, int tab_id)
{
    int index = find_tab_index(manager, tab_id);
    if (index == -1)
    {
        printf("\nInvalid tab number!\n");
        return 0;
    }

    history_free(&manager->tabs[index].history);

    /* Transfer the remaining history pointers without freeing moved nodes. */
    for (int i = index; i < manager->tab_count - 1; ++i)
        manager->tabs[i] = manager->tabs[i + 1];

    --manager->tab_count;
    /* Clear the now-unused duplicate slot, not the histories it pointed to. */
    memset(&manager->tabs[manager->tab_count], 0, sizeof(BrowserTab));

    if (manager->tab_count == 0)
        manager->active_tab = -1;
    else if (manager->active_tab > index)
        --manager->active_tab;
    else if (manager->active_tab == index && index == manager->tab_count)
        manager->active_tab = manager->tab_count - 1;
    /* If the active tab was closed in the middle, select its right neighbor. */

    printf("\nTab %d closed successfully!\n", tab_id);
    return 1;
}

BrowserTab *tabs_get_active(TabManager *manager)
{
    if (manager->active_tab < 0 ||
        manager->active_tab >= manager->tab_count)
        return NULL;

    BrowserTab *tab = &manager->tabs[manager->active_tab];
    refresh_title(tab);
    return tab;
}

BrowserHistory *tabs_get_active_history(TabManager *manager)
{
    BrowserTab *tab = tabs_get_active(manager);
    return tab != NULL ? &tab->history : NULL;
}

void tabs_display(TabManager *manager)
{
    if (manager->tab_count == 0)
    {
        printf("\nNo open tabs.\n");
        return;
    }

    printf("\n========== OPEN TABS ==========\n");

    for (int i = 0; i < manager->tab_count; ++i)
    {
        BrowserTab *tab = &manager->tabs[i];
        refresh_title(tab);
        printf("Tab %d%s - %s\n", tab->tab_id,
               i == manager->active_tab ? " [ACTIVE]" : "",
               tab->tab_title);
    }

    printf("===============================\n");
}

void tabs_search_history(TabManager *manager, const char *keyword)
{
    int found = 0;
    printf("\n========== SEARCH RESULTS ==========\n");

    if (keyword == NULL || keyword[0] == '\0')
    {
        printf("Enter a non-empty search keyword.\n");
    }
    else
    {
        for (int i = 0; i < manager->tab_count; ++i)
        {
            BrowserTab *tab = &manager->tabs[i];
            for (HistoryNode *node = tab->history.head;
                 node != NULL; node = node->next)
            {
                if (strstr(node->title, keyword) != NULL ||
                    strstr(node->url, keyword) != NULL)
                {
                    printf("Tab %d: %s | %s\n", tab->tab_id,
                           node->title, node->url);
                    found = 1;
                }
            }
        }

        if (!found)
            printf("No matching webpage found.\n");
    }

    printf("====================================\n");
}

int tabs_delete_history_entry(TabManager *manager, int tab_id,
                              const char *url)
{
    int index = find_tab_index(manager, tab_id);
    if (index == -1)
    {
        printf("\nInvalid tab number!\n");
        return 0;
    }
    if (url == NULL || url[0] == '\0')
    {
        printf("\nEnter a non-empty URL.\n");
        return 0;
    }

    BrowserTab *tab = &manager->tabs[index];
    /* Member 1 owns the doubly linked list's deletion and memory logic. */
    int deleted = history_delete(&tab->history, url);
    refresh_title(tab);
    if (deleted)
        printf("\nHistory entry deleted successfully!\n");
    else
        printf("\nURL not found in selected tab history.\n");

    return deleted != 0;
}

void tabs_free(TabManager *manager)
{
    for (int i = 0; i < manager->tab_count; ++i)
        history_free(&manager->tabs[i].history);
    tabs_init(manager);
}
