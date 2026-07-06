#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <unistd.h>
#include <sys/ioctl.h>

#include "handlers.h"
#include "foundation.h"
#include "coreTools.h"
#include "edtools.h"
#include "file_IO.h"

static EditorState state = {
    .cursor_row = 1,
    .cursor_column = 3,
    .window_top_row = 1,
    .code_mode = 1,
    .src_file = ""
};

/* For the command line */
static char cmdBuffer[128] = "~ ";
static int cmdIndex = 2;
static char cmdOutBuffer[128] = "~out: ";

/* A list of allowed commands */
static const char allowedCommands[7][8] = {"quit", "ins", "wr", "wq", "jump", "find", "set"};
/* This flag makes sure that if "wr" or "wq" are used when no changes have been made, the file writing will be skipped */
static int changesMade = 0;

/* For the find function */
static char _searchFlag[32];
static char _target[32];

#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

/* This function and it's logic is written by AI, I had no idea how to make ascii art like this. 
   There's also only one usage for this function in HandleFileLoading() and has nothing to do with the logic of the editor */
void welcome_ASCII_screen() {
    struct winsize w;
    ioctl(STDOUT_FILENO, TIOCGWINSZ, &w);
    int term_width = w.ws_col;

    const char *art[] = {
        "      ___           ___                             ",
        "     /  /\\         /  /\\        ___           ___   ",
        "    /  /:/_       /  /::\\      /  /\\         /  /\\  ",
        "   /  /:/ /\\     /  /:/\\:\\    /  /:/        /  /:/  ",
        "  /  /:/_/::\\   /  /:/~/:/   /__/::\\       /  /:/   ",
        " /__/:/__\\/\\:\\ /__/:/ /:/___ \\__\\/\\:\\__   /  /::\\   ",
        " \\  \\:\\ /~~/:/ \\  \\:\\/:::::/    \\  \\:\\/\\ /__/:/\\:\\  ",
        "  \\  \\:\\  /:/   \\  \\::/~~~~      \\__\\::/ \\__\\/  \\:\\ ",
        "   \\  \\:\\/:/     \\  \\:\\          /__/:/       \\  \\:\\",
        "    \\  \\::/       \\  \\:\\         \\__\\/         \\__\\/",
        "     \\__\\/         \\__\\/                             "
    };
    int art_rows = 11;
    int art_width = 52;

    int left_padding = (term_width - art_width) / 2;
    if (left_padding < 0) left_padding = 0; 

    printf("\n");

    for (int i = 0; i < art_rows; i++) {
        for (int j = 0; j < left_padding; j++) {
            printf(" ");
        }
        printf("%s\n", art[i]);
    }
    
    const char *line1 = "Welcome to the grit-text editor!";
    const char *line2 = "Please use ./grit [filename] to open or create a file";
    
    int pad1 = (term_width - (int)strlen(line1)) / 2;
    int pad2 = (term_width - (int)strlen(line2)) / 2;
    
    if (pad1 < 0) pad1 = 0;
    if (pad2 < 0) pad2 = 0;

    printf("\n");
    for (int j = 0; j < pad1; j++) printf(" ");
    printf("%s\n", line1);

    for (int j = 0; j < pad2; j++) printf(" ");
    printf("%s\n\n", line2);
}

/* This function makes sure that our editor view is lined up properly */
void enforceViewportBounds() {
    struct winsize w;
    ioctl(STDOUT_FILENO, TIOCGWINSZ, &w);
    int max_text_rows = w.ws_row - 3; // -3 accounts for 2 cmd rows + 1 status bar row

    if (state.cursor_row < state.window_top_row) {
        state.window_top_row = state.cursor_row;
    }
    else if (state.cursor_row >= state.window_top_row + max_text_rows) {
        state.window_top_row = state.cursor_row - max_text_rows + 1;
    }
}

void HandleEscapeKeys(char key, EDLN **head, EDLN **currentLine, EDMODE *currentMode) {
    int gutter = getGutterOffset(*head);

    if (isalpha(key)) {
        if ((*currentMode) == COMMAND) return;

        if (key == 'A' && (*currentLine)->prev != NULL) { // ARROW KEY UP
            state.cursor_row--;
            if (state.cursor_column > (*currentLine)->prev->array_pos + gutter + 1) {
                state.cursor_column = (*currentLine)->prev->array_pos + gutter + 1;
            }
            (*currentLine) = (*currentLine)->prev;
        } else if (key == 'B' && (*currentLine)->next != NULL) { // ARROW KEY DOWN
            state.cursor_row++;
            if (state.cursor_column > (*currentLine)->next->array_pos + gutter + 1) {
                state.cursor_column = (*currentLine)->next->array_pos + gutter + 1;
            }
            (*currentLine) = (*currentLine)->next;
        } else if (key == 'C' && state.cursor_column != (*currentLine)->array_pos + gutter + 1) { // ARROW KEY RIGHT
            state.cursor_column++;
        } else if (key == 'D' && state.cursor_column > gutter + 1) { // ARROW KEY LEFT
            state.cursor_column--;
        }
        enforceViewportBounds();
        refreshEditor(*head, NULL, NULL, &state, *currentMode);
    } else {
        (*currentMode) = COMMAND;
        strcpy(cmdOutBuffer, "~out: ");
        enforceViewportBounds();
        refreshEditor(*head, cmdBuffer, cmdOutBuffer, &state, *currentMode);
    }
}

void HandleInsertModeKeys(char key, EDLN **head, EDLN **currentLine, EDMODE *currentMode) {
    ensureLineSize((*currentLine));
    changesMade = 1;
    int gutter = getGutterOffset(*head);

    if (key == 10) { // ENTER
        if (state.cursor_column - (gutter + 1) < (*currentLine)->array_pos) { // Middle-line enter press is handles separately
            char *contentsToMove;
            int newSize = figureAppropriateNewSize((int)strlen((*currentLine)->contents));

            /* Don't mind if you're reading through the source code */
            if (newSize == -1) {
                strcat(cmdOutBuffer, "DUDE, WHERE THE HELL HAS YOUR ENTER KEY BEEN HIDING???");
                (*currentMode) = COMMAND;
                return;
            }

            contentsToMove = (char*)malloc(newSize);
            strcpy(contentsToMove, &(*currentLine)->contents[state.cursor_column - (gutter + 1)]);
            (*currentLine)->contents[state.cursor_column - (gutter + 1)] = '\0';                 
            (*currentLine)->array_pos = state.cursor_column - (gutter + 1);

            EDLN *newLineNode = (EDLN*)malloc(sizeof(EDLN));
            newLineNode->capacity = newSize;
            newLineNode->contents = (char*)malloc(newLineNode->capacity);
            if (newLineNode->contents == NULL) { exit(1); }

            strcpy(newLineNode->contents, contentsToMove);
            newLineNode->array_pos = strlen(contentsToMove);

            EDLN *nextLine = (*currentLine)->next;
            newLineNode->prev = (*currentLine);
            newLineNode->next = nextLine;
            (*currentLine)->next = newLineNode;

            if (nextLine != NULL) {
                nextLine->prev = newLineNode;
            }

            state.cursor_row++;
            (*currentLine) = newLineNode;
            free(contentsToMove);
            
            // Adjusting the column to match the new line's dynamic gutter size
            state.cursor_column = getGutterOffset(*head) + 1;

            enforceViewportBounds();
            refreshEditor(*head, NULL, NULL, &state, *currentMode);
            return;
        } else { // This is for "normal" enter presses (so at the end of a line)
            newLine(currentLine);
            state.cursor_row++;
            state.cursor_column = getGutterOffset(*head) + 1;
        }
    } else if (key == 127) { // BACKSPACE
        if (state.cursor_column == (gutter + 1) && (*currentLine)->prev != NULL && (*currentLine)->array_pos > 0) { // Deleting a line that still has contents in it is handled separately
            EDLN *toDelete = (*currentLine);
            EDLN *prevLine = toDelete->prev;

            state.cursor_row--;
            state.cursor_column = prevLine->array_pos + getGutterOffset(*head) + 1;

            prevLine->capacity += strlen(toDelete->contents);
            ensureLineSize(prevLine);
            strcat(prevLine->contents, toDelete->contents);
            prevLine->array_pos = strlen(prevLine->contents);

            prevLine->next = toDelete->next;
            if (toDelete->next != NULL) {
                toDelete->next->prev = prevLine;
            }
            (*currentLine) = prevLine;

            free(toDelete->contents);
            free(toDelete);

            enforceViewportBounds();
            refreshEditor(*head, NULL, NULL, &state, *currentMode);
            return;
        }
        else if (state.cursor_column > gutter + 1 && state.cursor_column - (gutter + 1) <= (*currentLine)->array_pos) { // Regular deletion (from the middle of a line or at the end)
            deleteCharacterFromLine(*head, currentLine, state.cursor_column);
            state.cursor_column--;
        } else if (state.cursor_column == gutter + 1 && (*currentLine)->prev != NULL && (*currentLine)->array_pos == 0) { // Deleting an empty line
            state.cursor_column = (*currentLine)->prev->array_pos + getGutterOffset(*head) + 1;
            state.cursor_row--;
            backSpace(currentLine);
        }
    } else if (key == 9) { // TAB KEY
        for (int i = 0; i < 3; i++) {
            if (state.cursor_column - (gutter + 1) < (*currentLine)->array_pos) {
                insertCharacterToLine(*head, currentLine, ' ', state.cursor_column);
            } else {
                (*currentLine)->contents[(*currentLine)->array_pos] = ' ';
                (*currentLine)->array_pos++;
                (*currentLine)->contents[(*currentLine)->array_pos] = '\0';
            }
            state.cursor_column++;
        }
    } else if (key >= 32 && key <= 126) { // PRINTABLE CHARACTERS
        /* HANDLING CODE MODE SPECIAL KEYS */
        if (state.code_mode && key == '*' && (*currentLine)->array_pos > 0
        && (*currentLine)->contents[(*currentLine)->array_pos - 1] == '/'
        && (state.cursor_column - (gutter + 1) > 0)) {
            (*currentLine)->contents[(*currentLine)->array_pos] = '*';
            (*currentLine)->contents[(*currentLine)->array_pos + 1] = '*';
            (*currentLine)->contents[(*currentLine)->array_pos + 2] = '/';
            (*currentLine)->contents[(*currentLine)->array_pos + 3] = '\0';
            (*currentLine)->array_pos += 2;
            state.cursor_column++;
            enforceViewportBounds();
            refreshEditor(*head, NULL, NULL, &state, *currentMode);
            return;
        }

        char pair = 0;
        if (state.code_mode) {
            if (key == '(') pair = ')';
            else if (key == '[') pair = ']';
            else if (key == '{') pair = '}';
            else if (key == '"') pair = '"';
            else if (key == '<') pair = '>';
        }

        if (state.code_mode && pair != 0) {
            if (state.cursor_column - (gutter + 1) < (*currentLine)->array_pos) {
                insertCharacterToLine(*head, currentLine, key, state.cursor_column);
                insertCharacterToLine(*head, currentLine, pair, state.cursor_column + 1);
            } else {
                (*currentLine)->contents[(*currentLine)->array_pos] = key;
                (*currentLine)->contents[(*currentLine)->array_pos + 1] = pair;
                (*currentLine)->contents[(*currentLine)->array_pos + 2] = '\0';
            }
            (*currentLine)->array_pos = strlen((*currentLine)->contents);
            state.cursor_column++;
            enforceViewportBounds();
            refreshEditor(*head, NULL, NULL, &state, *currentMode);
            return;
        }
        /* CODE MODE LOGIC ENDS HERE */

        if (state.cursor_column - (gutter + 1) < (*currentLine)->array_pos) { // Middle-line insertion is handled separately
            insertCharacterToLine(*head, currentLine, key, state.cursor_column);
            state.cursor_column++;
        } else { // "Normal" character insertion at the end of a line
            (*currentLine)->contents[(*currentLine)->array_pos] = key;
            (*currentLine)->array_pos++;
            (*currentLine)->contents[(*currentLine)->array_pos] = '\0';
            (*currentLine)->array_pos = strlen((*currentLine)->contents);
            state.cursor_column++;
        }
    }
    enforceViewportBounds();
    refreshEditor(*head, NULL, NULL, &state, *currentMode);
}

void HandleCommandModeKeys(char key, EDLN **head, EDLN **currentLine, int *running, EDMODE *currentMode) {
    if (key == 10) {
        char cmd[16] = {0};
        char args[2][32] = {0};

        char *current = strtok(cmdBuffer, " ");
        int tokenCount = 0;
        int argsIndex = 0;
        while (1) {
            current = strtok(NULL, " ");
            if (current == NULL) break;
            tokenCount++;

            if (tokenCount == 1) {
                strcpy(cmd, current);
            } else if (argsIndex <= 1) {
                strcpy(args[argsIndex], current);
                argsIndex++;
            }
        }

        memset(cmdOutBuffer, 0, sizeof(cmdOutBuffer));
        strcpy(cmdOutBuffer, "~out: ");

        if (tokenCount == 0) {
            memset(cmdBuffer, 0, sizeof(cmdBuffer));
            strcpy(cmdBuffer, "~ ");
            cmdIndex = 2;
            enforceViewportBounds();
            refreshEditor(*head, cmdBuffer, cmdOutBuffer, &state, *currentMode);
            return; 
        }
        else if (strcmp(cmd, allowedCommands[0]) == 0) { // QUIT
            *running = 0;
        } else if (strcmp(cmd, allowedCommands[1]) == 0) { // INS
            *currentMode = INSERT;
        } else if (strcmp(cmd, allowedCommands[2]) == 0) { // WR
            if (!changesMade) {
                strcat(cmdOutBuffer, "No changes have been made since last write, skipping writing to file");
                memset(cmdBuffer, 0, sizeof(cmdBuffer));
                strcpy(cmdBuffer, "~ ");
                cmdIndex = 2;
                refreshEditor(*head, cmdBuffer, cmdOutBuffer, &state, *currentMode);
                return;
            }
            if (writeToFile(*head, state.src_file) == 1) {
                changesMade = 0;
                strcat(cmdOutBuffer, "Writing to file was successful");
            } else {
                strcat(cmdOutBuffer, "Writing to file failed");
            }
        } else if (strcmp(cmd, allowedCommands[3]) == 0) { // WQ
            if (writeToFile(*head, state.src_file) == 1) {
                *running = 0;
            } else {
                strcat(cmdOutBuffer, "Writing to file failed, exiting canceled");
            }
        } else if (strcmp(cmd, allowedCommands[4]) == 0) { // JUMP
            if (tokenCount < 2) {
                strcat(cmdOutBuffer, "Missing argument. Valid format: 'jump row:col'");
            } else {
                int returnCode = jump(currentLine, head, &state.cursor_row, &state.cursor_column, args[0]);


                if (returnCode == -2) {
                    strcat(cmdOutBuffer, "Row is too big for this file, please make sure row is smaller than or equal to the last row in your file");
                } else if (returnCode == -1) {
                    strcat(cmdOutBuffer, "Can't convert given argument to a line, please make sure row and column are positive integers in the form of row:column");
                } else if (returnCode == 0) {
                    strcat(cmdOutBuffer, "Neither row or column can be negative or zero, please provide positive integers");
                }
            }
        } else if (strcmp(cmd, allowedCommands[5]) == 0) { // FIND
            if (tokenCount < 3) {
                strcat(cmdOutBuffer, "Missing argument. Valid format: 'find [searchFlag] [target]'");
            } else {
                strcpy(_searchFlag, args[0]);
                strcpy(_target, args[1]);

                EDLN *matchNode = find(*head, 0, _target, _searchFlag);

                if (matchNode == NULL) {
                    strcat(cmdOutBuffer, "No matches found");
                } else {
                    int findRow = 1;
                    EDLN *rowCounter = *head;
                    while (rowCounter != NULL && rowCounter != matchNode) {
                        findRow++;
                        rowCounter = rowCounter->next;
                    }
                    char matchContents[128];
                    strncpy(matchContents, matchNode->contents, 80);
                    matchContents[80] = '\0';
                    if (strlen(matchNode->contents) >= 80) { strcat(matchContents, "..."); }

                    sprintf(cmdOutBuffer, "~out: line %d: %s", findRow, matchContents);
                    memset(cmdBuffer, 0, sizeof(cmdBuffer));
                    strcpy(cmdBuffer, "[A] Prev Match [D] Next Match [C] COMMAND Mode [I] INSERT Mode");
                    *currentMode = FIND;
                }
            }
        } else if (strcmp(cmd, "set") == 0) { // SET (NOTE: only works strictly for the "codemode" and the code looks kind of gross right now but gets the job done)
            memset(cmdOutBuffer, 0, sizeof(cmdOutBuffer));
            strcpy(cmdOutBuffer, "~out: ");
            if (strcmp(args[0], "codemode") == 0) {
                if (strcmp(args[1], "on") == 0) {
                    state.code_mode = 1;
                    strcat(cmdOutBuffer, "codemode is now on");
                } else if (strcmp(args[1], "off") == 0) {
                    state.code_mode = 0;
                    strcat(cmdOutBuffer, "codemode is now off");
                } else {
                    strcat(cmdOutBuffer, "codemode must be 'on' or 'off'");
                }
            } else {
                strcat(cmdOutBuffer, "Unrecognized setting");
            }
        } else { // FOR UNRECOGNIZED COMMANDS
            strcat(cmdOutBuffer, "Command not recognized");
        }

    if ((*currentMode) != FIND) {      
        memset(cmdBuffer, 0, sizeof(cmdBuffer));
        strcpy(cmdBuffer, "~ ");
        cmdIndex = 2; 
    }
    } else if (key == 127) { // Command mode backspace
        if (cmdIndex == 2) return;
        cmdIndex--;
        cmdBuffer[cmdIndex] = '\0';
    } else if (key >= 32 && key <= 126) { // Command mode character insert (to cmdBuffer)
        cmdBuffer[cmdIndex] = key;
        cmdIndex++;
    }

    if ((*currentMode) == INSERT) {
        enforceViewportBounds();
        refreshEditor(*head, NULL, NULL, &state, *currentMode);
    } else {
        enforceViewportBounds();
        refreshEditor(*head, cmdBuffer, cmdOutBuffer, &state, *currentMode);
    }
}

int HandleFileLoading(char **argv, char *srcFile, EDLN **head, EDLN **currentLine) {
    if (argv[1] == NULL) {
        welcome_ASCII_screen();
        return 1;
    } else {
        strcpy(state.src_file, argv[1]);
        if (strstr(state.src_file, ".") == NULL) {
            strcat(state.src_file, ".txt");
        }
        strcpy(srcFile, state.src_file);
    }

    int returnCode = readFromFile(head, currentLine, state.src_file, &state.cursor_row, &state.cursor_column);
    if (returnCode == 0) {
        printf("Error reading target file\r\n");
        return 1;
    }

    enforceViewportBounds();
    refreshEditor(*head, NULL, NULL, &state, INSERT);
    return 0;
}

void HandleFindMode(char key, EDLN *head, EDLN **currentLine, EDMODE *currentMode) {
    EDLN *matchNode = NULL;

    if (key == 'a' || key == 'A') {
        matchNode = find(NULL, -1, _target, _searchFlag);
    } else if (key == 'd' || key == 'D') {
        matchNode = find(NULL, 1, _target, _searchFlag);
    } else if (key == 'c' || key == 'C' || key == 'i' || key == 'I') {
        find(NULL, 0, NULL, NULL);
        memset(cmdBuffer, 0, sizeof(cmdBuffer));
        memset(cmdOutBuffer, 0, sizeof(cmdOutBuffer));
        strcpy(cmdBuffer, "~ ");
        strcpy(cmdOutBuffer, "~out: ");
        cmdIndex = 2;

        if (key == 'c' || key == 'C') {
            *currentMode = COMMAND; 
            enforceViewportBounds();
            refreshEditor(head, cmdBuffer, cmdOutBuffer, &state, *currentMode);
        } else { 
            *currentMode = INSERT;
            enforceViewportBounds();
            refreshEditor(head, NULL, NULL, &state, *currentMode);
        }
        return;
    }

    if (matchNode != NULL) {
        *currentLine = matchNode;
        memset(cmdOutBuffer, 0, sizeof(cmdOutBuffer));

        char matchContents[128];
        strncpy(matchContents, matchNode->contents, 80);
        matchContents[80] = '\0';
        if (strlen(matchNode->contents) >= 80) { strcat(matchContents, "..."); }

        int rowInFile = 1;
        EDLN *helper = head;
        while (helper != NULL && helper != matchNode) {
            rowInFile++;
            helper = helper->next;
        }

        sprintf(cmdOutBuffer, "~out: line %d: %s", rowInFile, matchContents);
        state.cursor_row = rowInFile;
        state.cursor_column = getGutterOffset(head) + 1;
    }

    enforceViewportBounds();
    refreshEditor(head, cmdBuffer, cmdOutBuffer, &state, *currentMode);
}