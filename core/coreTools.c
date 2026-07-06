#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <termios.h>
#include <sys/ioctl.h>

#include "foundation.h"
#include "coreTools.h"

int getGutterOffset(EDLN *head) {
    int count = 0;
    EDLN *temp = head;
    while(temp != NULL) {
        count++;
        temp = temp->next;
    }

    /* We add +1 fo the trailing space after the line number */
    if (count < 10) return 1 + 1;     // e.g. "9 " needs 2 cols
    if (count < 100) return 2 + 1;    // e.g. "99 " needs 3 cols
    if (count < 1000) return 3 + 1;   // e.g. "999 " needs 4 cols
    return 4 + 1;                     // Up to 9999 lines which needs 5 cols
}

void initTerminal(struct termios *original, struct termios *raw) {
    if (tcgetattr(STDIN_FILENO, original) == -1) {
        perror("Failed to get terminal settings: src -> main.c -> initTerminal()");
        exit(1);
    }

    *raw = *original;

    raw->c_lflag &= ~ICANON;
    raw->c_lflag &= ~ECHO;

    raw->c_cc[VMIN] = 0;
    raw->c_cc[VTIME] = 1;

    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, raw) == -1) {
        perror("Failed to set raw terminal settings: src -> main.c -> initTerminal()");
        exit(1);
    }
}

void initLinkedList(EDLN **head) {
    EDLN *first = (EDLN*)malloc(sizeof(EDLN));

    (*head) = first;

    (*head)->capacity = 32;
    (*head)->contents = (char*)malloc((*head)->capacity);

    (*head)->prev = NULL;
    (*head)->next = NULL;
    (*head)->array_pos = 0;
    (*head)->contents[0] = '\0';
}

void newLine(EDLN **currentLine) {
    EDLN *new = (EDLN*)malloc(sizeof(EDLN));

    new->capacity = 32;
    new->contents = (char*)malloc(new->capacity);
    new->array_pos = 0;
    new->contents[0] = '\0';

    EDLN *oldNext = (*currentLine)->next;

    new->prev = (*currentLine);
    new->next = oldNext;

    (*currentLine)->next = new;

    if (oldNext != NULL) {
        oldNext->prev = new;
    }

    (*currentLine) = new;
}

void backSpace(EDLN **currentLine) {
    /* We're at the beginning of the file, let's not do anything on backspace */
    if ((*currentLine)->prev == NULL && (*currentLine)->array_pos == 0) {
        return;
    } else if ((*currentLine)->array_pos > 0) { // Regular deletion
        (*currentLine)->array_pos--;
        (*currentLine)->contents[(*currentLine)->array_pos] = '\0';
    } else { // Deleting an empty line
        EDLN *toDelete = (*currentLine);
        (*currentLine) = toDelete->prev;
        (*currentLine)->next = toDelete->next;

        if ((*currentLine)->next != NULL) {
            toDelete->next->prev = (*currentLine);
        }

        free(toDelete->contents);
        free(toDelete);
    }
}

void refreshEditor(EDLN *head, char *cmdLn, char *cmdOutLn, EditorState *state, EDMODE currentMode) {
    struct winsize w;
    ioctl(STDOUT_FILENO, TIOCGWINSZ, &w);
    int max_rows = w.ws_row;
    int max_text_rows = max_rows - 3; /* -3 accounts for cmdBuffer and cmdOutBuffer along with the status bar */

    int gutter = getGutterOffset(head);
    int digitWidth = gutter - 1;

    write(STDOUT_FILENO, "\x1b[2J", 4);
    write(STDOUT_FILENO, "\x1b[3J", 4);
    write(STDOUT_FILENO, "\x1b[H", 3);

    EDLN *temp = head;
    int currLineNum = 1;
    int printed_rows = 0;
    while(temp != NULL) {
        if (currLineNum >= state->window_top_row) {
            if (printed_rows < max_text_rows) {
                printf("%*d %s\r\n", digitWidth, currLineNum, temp->contents);
                printed_rows++;
            }
        }
        temp = temp->next;
        currLineNum++;
    }

    /* Filling in the empty space with blank lines */
    while (printed_rows < max_text_rows) {
        printf("\r\n");
        printed_rows++;
    }

    if (cmdLn != NULL && cmdOutLn != NULL) {
        printf("%s\r\n", cmdLn);
        printf("%s\r\n", cmdOutLn);
    }

    /* "\x1b[7m" changes the terminal color for the status bar so that it stands out */
    printf("\x1b[7m Working on \"%s\" | ", state->src_file);

    if (currentMode == INSERT) { printf("INSERT"); }
    if (currentMode == COMMAND) { printf("COMMAND"); }
    if (currentMode == FIND) { printf("FIND"); }

    printf(" | ln: %d, col: %d | codemode: %s\x1b[m\r\n",
        state->cursor_row,
        state->cursor_column - 2,
        state->code_mode ? "on" : "off");

    int screen_row = state->cursor_row - state->window_top_row + 1;
    printf("\x1b[%d;%dH", screen_row, state->cursor_column);
    fflush(stdout);
}

int figureAppropriateNewSize(int _size) {

    /* 0 ... 32 */
    if (_size >= 0 && _size <= 32) {
        return 64;
    } 
    /* 32 ... 64 */    
    else if (_size > 32 && _size <= 64) {
        return 128;
    }

    /* 64 ... 128 */
    else if (_size > 64 && _size <= 128) {
        return 256;
    }

    /* 128 ... 256 */
    else if (_size > 128 && _size <= 256) {
        return 512;
    }

    /* 256 ... 512 */
    else if (_size > 256 && _size <= 512) {
        return 1024;
    }

    /* 512 ... 1024 */
    else if (_size >= 512 && _size <= 1024) {
        return 2048;
    }

    /* 1024 ... 2048 */
    else if (_size > 1024 && _size <= 2048) {
        return 4096;
    }

    /* 2048 ... 4096 (You have bigger issues than buffer size limit if you get past this) */
    else if (_size > 2048 && _size <= 4096) {
        return 8192;
    }

    else {
        return -1;
    }
}

void ensureLineSize(EDLN *currentLine) {
    /* +2 for the null-character */
    if (currentLine->array_pos + 2 >= currentLine->capacity) {
        currentLine->capacity *= 2;

        char *newMemSpace = realloc(currentLine->contents, currentLine->capacity);
        if (newMemSpace == NULL) {
            perror("WHAT DID YOU DO, YOU RAN OUT OF SYSTEM MEMORY!!??"); // Valid message if you manage to activate this in a modern system
            exit(1);
        }
        currentLine->contents = newMemSpace;
    }
}

void freeMemory(EDLN *head) {
    EDLN *helper = head;
    while (helper != NULL) {
        EDLN *nextNode = helper->next;
        free(helper->contents);
        free(helper);
        helper = nextNode;
    }
}

void insertCharacterToLine(EDLN *head, EDLN **currentLine, char insertable, int cursor_column) {
    int lineLen = strlen((*currentLine)->contents);
    int targetIndex = cursor_column - (getGutterOffset(head) + 1);

    if (targetIndex < 0) targetIndex = 0;
    if (targetIndex > lineLen) targetIndex = lineLen;

    for (int i = lineLen; i > targetIndex; i--) {
        (*currentLine)->contents[i] = (*currentLine)->contents[i - 1];
    }
    (*currentLine)->contents[targetIndex] = insertable;
    (*currentLine)->contents[lineLen + 1] = '\0';
    (*currentLine)->array_pos = strlen((*currentLine)->contents);
}

void deleteCharacterFromLine(EDLN *head, EDLN **currentLine, int cursor_column) {
    int targetIndex = cursor_column - (getGutterOffset(head) + 1) - 1;

    /* Out of bounds handling */
    if (targetIndex < 0 || targetIndex >= (*currentLine)->array_pos) { return; }

    int currentLength = (*currentLine)->array_pos;
    for (int i = targetIndex; i < currentLength; i++) {
        (*currentLine)->contents[i] = (*currentLine)->contents[i + 1];
    }
    (*currentLine)->contents[currentLength - 1] = '\0';
    (*currentLine)->array_pos = strlen((*currentLine)->contents);
}