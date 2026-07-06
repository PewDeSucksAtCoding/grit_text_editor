#include "edtools.h"
#include <string.h>
#include <stdlib.h>

#include "coreTools.h"

int jump(EDLN **currentLine, EDLN **head, int *curr_row, int *curr_col, char *_args) {
    if (_args == NULL || strchr(_args, ':') == NULL) { return - 1; }

    /* Getting the row */
    char *split_args = strtok(_args, ":");
    if (split_args == NULL) { return -1; }
    int new_row = atoi(split_args);

    /* Getting the column */
    split_args = strtok(NULL, ":");
    if (split_args == NULL) { return -1; }
    int new_col = atoi(split_args);

    if (new_row > 0 && new_col > 0) {
        EDLN *helper = (*head);
        for (int i = 0; i < new_row; i++) {
            if (helper == NULL) { return -2; }

            if (i + 1 == new_row) {
                (*currentLine) = helper;
                (*curr_row) = i + 1;
            } else {
                helper = helper->next;
            }  
        }

        /* Making sure the cursor snaps to the end of the line if the new value for column is too big for the current line */
        if (new_col > (*currentLine)->array_pos) {
            new_col = (*currentLine)->array_pos;
        }
        (*curr_col) = new_col + getGutterOffset(*head);
        
    } else {
        return 0;
    }

    return 1;
}

/* For the find function */
static EDLN *foundMatches[1024];
static int totalMatches = 0;
static int matchIndex = -1;

EDLN* find(EDLN *head, int direction, const char *_targetStr, const char *_searchFlag) {
    /* Resetting the function internally */
    if (head == NULL && direction == 0 && _targetStr == NULL && _searchFlag == NULL) {
        totalMatches = 0;
        matchIndex = -1;
        return NULL;
    }

    if (head != NULL) {
        totalMatches = 0;
        matchIndex = -1;

        EDLN *helper = head;
        while (helper != NULL) {
            if (strstr(helper->contents, _targetStr) != NULL) {
                if (totalMatches < 1024) {
                    foundMatches[totalMatches] = helper;
                    totalMatches++;
                }
            }
            helper = helper->next;
        }

        if (totalMatches == 0) { return NULL; }

        if (_searchFlag && strcmp(_searchFlag, "first") == 0) {
            matchIndex = 0;
            totalMatches = 1; /* Locking the A and D keys to only show the first match */
        } else if (_searchFlag && strcmp(_searchFlag, "last") == 0) {
            matchIndex = totalMatches - 1;
            totalMatches = 1; /* Now locking to the last match */
        } else {
            matchIndex = 0; /* And by default, we start at the beginning for all matches */
        }

        return foundMatches[matchIndex];

    } else {
        if (matchIndex == -1 || totalMatches <= 1) { return NULL; }

        if (direction == 1 && matchIndex < totalMatches - 1) {
            matchIndex++;
        } else if (direction == -1 && matchIndex > 0) {
            matchIndex--;
        }

        return foundMatches[matchIndex];
    }
}