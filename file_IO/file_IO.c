#include "file_IO.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>

#include "coreTools.h"

int readFromFile(EDLN **head, EDLN **current, const char *targetFile, int *cursor_row, int *cursor_column) {
    FILE *File;
    File = fopen(targetFile, "r");

    if (File == NULL) {
        if (errno == ENOENT) { return 2; }
        return 0;
    }

    char *lineBuffer = NULL;
    size_t lineBuffCap = 0;
    ssize_t lineLen;

    /* getline has no limits to how much it reads from a file so it works for the dynamic line size design */
    while((lineLen = getline(&lineBuffer, &lineBuffCap, File)) != -1) {
        /* Stripping newlines or carriage returns */
        if (lineLen > 0 && lineBuffer[lineLen - 1] == '\n') {
            lineBuffer[lineLen - 1] = '\0';
            lineLen--;
        }
        if (lineLen > 0 && lineBuffer[lineLen - 1] == '\r') {
            lineBuffer[lineLen - 1] = '\0';
            lineLen--;
        }

        int neededCap = figureAppropriateNewSize((int)lineLen);
        if (neededCap == -1) neededCap = ((int)lineLen + 32);

        if ((*head)->array_pos != 0 || strlen((*head)->contents) != 0) {
            EDLN *newNode = (EDLN*)malloc(sizeof(EDLN));

            if (newNode == NULL) {
                free(lineBuffer);
                fclose(File);
                return 0;
            }

            newNode->capacity = neededCap;
            newNode->contents = (char*)malloc(newNode->capacity);
            strcpy(newNode->contents, lineBuffer);
            newNode->array_pos = (int)lineLen;

            newNode->next = NULL;
            newNode->prev = (*current);
            (*current)->next = newNode;
            (*current) = newNode;

            (*cursor_row)++;
        } else {
            if (neededCap > (*head)->capacity) {
                (*head)->capacity = neededCap;
                (*head)->contents = realloc((*head)->contents, (*head)->capacity);
            }
            strcpy((*head)->contents, lineBuffer);
            (*head)->array_pos = (int)lineLen;
        }
    }

    if ((*current)->array_pos > 0) {
        (*cursor_column) = (*current)->array_pos + getGutterOffset(*head) + 1;
    } else {
        (*cursor_column) = getGutterOffset(*head) + 1;
    }

    free(lineBuffer); /* lineBuffer gets allocated by getline() and needs to be freed */
    fclose(File);
    return 1;
}

int writeToFile(EDLN *head, const char *targetFile) {
    FILE *File;
    File = fopen(targetFile, "w");

    if (File == NULL) { return 0; }

    EDLN *helper = head;
    while(helper != NULL) {
        fprintf(File, "%s\n", helper->contents);
        helper = helper->next;
    }

    fclose(File);
    return 1;
}