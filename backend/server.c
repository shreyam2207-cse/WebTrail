#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <ctype.h>
#include <winsock2.h>
#include <ws2tcpip.h>

#include "history.h"
#include "tabs.h"

#define PORT 8080
#define REQUEST_SIZE 16384
#define PAGE_SIZE 65536

static TabManager manager;
static char search_term[URL_LENGTH] = "";

void send_all(SOCKET client, const char *data, int length)
{
    int sent = 0;
    while (sent < length)
    {
        int n = send(client, data + sent, length - sent, 0);
        if (n <= 0)
            return;
        sent += n;
    }
}

void add(char *page, size_t size, const char *format, ...)
{
    size_t used = strlen(page);
    if (used >= size - 1)
        return;

    va_list args;
    va_start(args, format);
    vsnprintf(page + used, size - used, format, args);
    va_end(args);
}

void decode(char *text)
{
    char *source = text;
    char *destination = text;

    while (*source)
    {
        if (*source == '+')
        {
            *destination++ = ' ';
            source++;
        }
        else if (*source == '%' && source[1] && source[2])
        {
            char hex[3] = {source[1], source[2], '\0'};
            *destination++ = (char)strtol(hex, NULL, 16);
            source += 3;
        }
        else
        {
            *destination++ = *source++;
        }
    }
    *destination = '\0';
}

void get_field(const char *body, const char *name,
               char *output, size_t output_size)
{
    output[0] = '\0';

    char copy[REQUEST_SIZE];
    snprintf(copy, sizeof(copy), "%s", body);

    char *part = strtok(copy, "&");
    while (part)
    {
        char *equals = strchr(part, '=');
        if (equals)
        {
            *equals = '\0';
            if (strcmp(part, name) == 0)
            {
                snprintf(output, output_size, "%s", equals + 1);
                decode(output);
                return;
            }
        }
        part = strtok(NULL, "&");
    }
}

void escape_html(const char *source, char *destination, size_t size)
{
    size_t used = 0;

    for (size_t i = 0; source && source[i] && used < size - 1; i++)
    {
        const char *replacement = NULL;
        switch (source[i])
        {
            case '&': replacement = "&amp;"; break;
            case '<': replacement = "&lt;"; break;
            case '>': replacement = "&gt;"; break;
            case '"': replacement = "&quot;"; break;
            case '\'': replacement = "&#39;"; break;
            default:
                destination[used++] = source[i];
                continue;
        }

        size_t length = strlen(replacement);
        if (used + length >= size)
            break;

        memcpy(destination + used, replacement, length);
        used += length;
    }
    destination[used] = '\0';
}

int contains_case_insensitive(const char *text, const char *keyword)
{
    if (!keyword || !keyword[0])
        return 1;

    if (!text)
        return 0;

    size_t keyword_length = strlen(keyword);

    for (size_t i = 0; text[i]; i++)
    {
        size_t j = 0;
        while (j < keyword_length && text[i + j] &&
               tolower((unsigned char)text[i + j]) ==
               tolower((unsigned char)keyword[j]))
        {
            j++;
        }

        if (j == keyword_length)
            return 1;
    }
    return 0;
}

void handle_action(const char *body)
{
    char action[40] = "";
    char url[URL_LENGTH] = "";
    char title[TITLE_LENGTH] = "";
    char tab_id_text[20] = "";
    char keyword[URL_LENGTH] = "";

    get_field(body, "action", action, sizeof(action));
    get_field(body, "url", url, sizeof(url));
    get_field(body, "title", title, sizeof(title));
    get_field(body, "tab_id", tab_id_text, sizeof(tab_id_text));
    get_field(body, "keyword", keyword, sizeof(keyword));

    int tab_id = atoi(tab_id_text);
    BrowserHistory *history = tabs_get_active_history(&manager);

    if (strcmp(action, "visit") == 0 && history && url[0])
    {
        if (!title[0])
            snprintf(title, sizeof(title), "%.*s",
                     (int)sizeof(title) - 1, url);

        history_visit(history, title, url);
        search_term[0] = '\0';
    }
    else if (strcmp(action, "back") == 0 && history)
    {
        history_back(history);
        search_term[0] = '\0';
    }
    else if (strcmp(action, "forward") == 0 && history)
    {
        history_forward(history);
        search_term[0] = '\0';
    }
    else if (strcmp(action, "newtab") == 0)
    {
        tabs_create(&manager);
        search_term[0] = '\0';
    }
    else if (strcmp(action, "switchtab") == 0 && tab_id > 0)
    {
        tabs_switch(&manager, tab_id);
        search_term[0] = '\0';
    }
    else if (strcmp(action, "closetab") == 0 && tab_id > 0)
    {
        tabs_close(&manager, tab_id);
        if (manager.tab_count == 0)
            tabs_create(&manager);
        search_term[0] = '\0';
    }
    else if (strcmp(action, "search") == 0)
    {
        snprintf(search_term, sizeof(search_term), "%s", keyword);
    }
}

void build_page(char *page, size_t page_size)
{
    page[0] = '\0';

    add(page, page_size,
        "<!DOCTYPE html><html><head>"
        "<meta charset='UTF-8'>"
        "<meta name='viewport' content='width=device-width,initial-scale=1'>"
        "<title>WebTrail | Browser Simulator</title>"
        "<link rel='stylesheet' href='/style.css'>"
        "</head><body>");

    add(page, page_size,
        "<header class='header'><div class='brand'>"
        "<div class='logo'>W</div><div>"
        "<h1>WebTrail</h1>"
        "<p>Browser History &amp; Navigation Simulator</p>"
        "</div></div><span class='status'>C Data Structures Project</span>"
        "</header><main class='container'>");

    BrowserTab *active = tabs_get_active(&manager);
    BrowserHistory *history = tabs_get_active_history(&manager);
    HistoryNode *current = history ? history_current(history) : NULL;

    char safe_title[512], safe_url[1024];

    add(page, page_size,
        "<section class='browser-card'>"
        "<div class='section-heading'><h2>Browser Navigation</h2>"
        "<p>Explore your simulated browsing experience</p></div>"
        "<form action='/action' method='POST'>"
        "<div class='navigation-bar'>"
        "<button class='nav-button' name='action' value='back' "
        "type='submit' title='Go Back'>&#8592;</button>"
        "<button class='nav-button' name='action' value='forward' "
        "type='submit' title='Go Forward'>&#8594;</button>"
        "<input class='address-bar' name='url' "
        "placeholder='Enter website URL...'>"
        "<button class='visit-button' name='action' value='visit' "
        "type='submit'>Visit Website</button></div>"
        "<label for='title'>Website Title</label>"
        "<input class='title-input' id='title' name='title' "
        "placeholder='Enter website name...'></form></section>");

    add(page, page_size,
        "<section class='browser-card'>"
        "<div class='section-heading'><h2>Tab Management</h2>"
        "<p>Manage your browsing sessions</p></div>"
        "<form action='/action' method='POST' class='tab-actions'>"
        "<button class='primary-button' name='action' value='newtab' "
        "type='submit'>+ New Tab</button>"
        "<input type='number' name='tab_id' min='1' "
        "placeholder='Tab ID'>"
        "<button class='secondary-button' name='action' value='switchtab' "
        "type='submit'>Switch Tab</button>"
        "<button class='secondary-button' name='action' value='closetab' "
        "type='submit'>Close Tab</button></form>"
        "<div class='tab-display'><p>Open Tabs</p>");

    for (int i = 0; i < manager.tab_count; i++)
    {
        BrowserTab *tab = &manager.tabs[i];
        char safe_tab_title[512];
        escape_html(tab->tab_title, safe_tab_title, sizeof(safe_tab_title));

        add(page, page_size, "<p>Tab %d: %s %s</p>",
            tab->tab_id, safe_tab_title,
            (active && active->tab_id == tab->tab_id) ? "(Active)" : "");
    }

    if (active)
        add(page, page_size, "<h3>Active Tab: %d</h3>", active->tab_id);

    add(page, page_size, "</div></section>");

    add(page, page_size,
        "<section class='browser-card current-page'>"
        "<div class='section-heading'><h2>Current Website</h2>"
        "<p>Your currently selected simulated webpage</p></div>"
        "<div class='website-display'><div class='website-icon'>"
        "&#127760;</div><div>");

    if (current)
    {
        escape_html(current->title, safe_title, sizeof(safe_title));
        escape_html(current->url, safe_url, sizeof(safe_url));
        add(page, page_size, "<h3>%s</h3><p>%s</p>"
            "<p class='website-url'>%s</p>",
            safe_title, safe_title, safe_url);
    }
    else
    {
        add(page, page_size,
            "<h3>Welcome to WebTrail</h3>"
            "<p>Visit a website to begin browsing.</p>");
    }

    add(page, page_size,
        "</div></div></section>"
        "<section class='browser-card'>"
        "<div class='section-heading'><h2>Browsing History</h2>"
        "<p>View the websites visited in your session</p></div>"
        "<form action='/action' method='POST' class='history-search'>"
        "<input name='keyword' placeholder='Search browsing history...'>"
        "<button class='primary-button' name='action' value='search' "
        "type='submit'>Search</button></form>");

    if (search_term[0])
    {
        char safe_search[512];
        escape_html(search_term, safe_search, sizeof(safe_search));
        add(page, page_size,
            "<p class='search-message'>Search results for: <strong>%s</strong></p>",
            safe_search);
    }

    add(page, page_size, "<div class='history-list'>");

    int found = 0;

    for (int i = 0; i < manager.tab_count; i++)
    {
        BrowserHistory *h = &manager.tabs[i].history;

        for (HistoryNode *node = h->head; node; node = node->next)
        {
            if (search_term[0] &&
                !contains_case_insensitive(node->title, search_term) &&
                !contains_case_insensitive(node->url, search_term))
                continue;

            char escaped_title[512], escaped_url[1024];
            escape_html(node->title, escaped_title, sizeof(escaped_title));
            escape_html(node->url, escaped_url, sizeof(escaped_url));

            add(page, page_size,
                "<p><strong>Tab %d:</strong> %s — %s</p>",
                manager.tabs[i].tab_id, escaped_title, escaped_url);
            found = 1;
        }
    }

    if (!found)
    {
        if (search_term[0])
            add(page, page_size,
                "<p>No matching websites found for your search.</p>");
        else
            add(page, page_size,
                "<p>Visit a website to start building your browsing history.</p>");
    }

    add(page, page_size,
        "</div></section></main>"
        "<footer><p>WebTrail | Built with C, Data Structures, HTML &amp; CSS</p>"
        "<p>Educational Browser Navigation Simulator</p>"
        "</footer></body></html>");
}

void send_response(SOCKET client, const char *content,
                   const char *content_type)
{
    char header[512];
    int length = (int)strlen(content);

    int header_length = snprintf(
        header, sizeof(header),
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: %s; charset=UTF-8\r\n"
        "Content-Length: %d\r\n"
        "Connection: close\r\n\r\n",
        content_type, length);

    send_all(client, header, header_length);
    send_all(client, content, length);
}

void handle_client(SOCKET client)
{
    char request[REQUEST_SIZE];
    int total = 0;
    memset(request, 0, sizeof(request));

    while (total < REQUEST_SIZE - 1)
    {
        int received = recv(client, request + total,
                            REQUEST_SIZE - 1 - total, 0);
        if (received <= 0)
            return;

        total += received;
        request[total] = '\0';

        char *header_end = strstr(request, "\r\n\r\n");
        if (!header_end)
            continue;

        int header_length = (int)(header_end + 4 - request);
        int content_length = 0;
        char *length_header = strstr(request, "Content-Length:");

        if (length_header)
            content_length = atoi(length_header + 15);

        if (total >= header_length + content_length)
            break;
    }

    char *header_end = strstr(request, "\r\n\r\n");
    if (!header_end)
        return;

    char *body = header_end + 4;

    if (strncmp(request, "POST /action ", 13) == 0)
        handle_action(body);

    if (strncmp(request, "GET /style.css ", 15) == 0)
    {
        FILE *file = fopen("frontend/style.css", "rb");
        if (!file)
        {
            send_response(client, "CSS file not found", "text/plain");
            return;
        }

        char css[REQUEST_SIZE];
        size_t bytes = fread(css, 1, sizeof(css) - 1, file);
        fclose(file);
        css[bytes] = '\0';

        send_response(client, css, "text/css");
        return;
    }

    if (strncmp(request, "GET / ", 6) == 0 ||
        strncmp(request, "POST /action ", 13) == 0)
    {
        char *page = malloc(PAGE_SIZE);
        if (!page)
            return;

        build_page(page, PAGE_SIZE);
        send_response(client, page, "text/html");
        free(page);
        return;
    }

    send_response(client, "Not Found", "text/plain");
}

int main(void)
{
    WSADATA wsa;

    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
    {
        printf("Winsock initialization failed.\n");
        return 1;
    }

    SOCKET server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket == INVALID_SOCKET)
    {
        printf("Socket creation failed.\n");
        WSACleanup();
        return 1;
    }

    struct sockaddr_in address;
    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    if (bind(server_socket, (struct sockaddr *)&address,
              sizeof(address)) == SOCKET_ERROR)
    {
        printf("Bind failed. Error: %d\n", WSAGetLastError());
        closesocket(server_socket);
        WSACleanup();
        return 1;
    }

    if (listen(server_socket, 5) == SOCKET_ERROR)
    {
        printf("Listen failed.\n");
        closesocket(server_socket);
        WSACleanup();
        return 1;
    }

    tabs_init(&manager);
    if (manager.tab_count == 0)
        tabs_create(&manager);

    printf("WebTrail server running at http://localhost:%d\n", PORT);
    printf("Press Ctrl+C to stop.\n");

    while (1)
    {
        SOCKET client = accept(server_socket, NULL, NULL);
        if (client != INVALID_SOCKET)
        {
            handle_client(client);
            closesocket(client);
        }
    }

    tabs_free(&manager);
    closesocket(server_socket);
    WSACleanup();
    return 0;
}
