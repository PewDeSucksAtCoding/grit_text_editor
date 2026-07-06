#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>

#include "foundation.h"
#include "coreTools.h"
#include "handlers.h"

int main(int argc, char *argv[]) {
    (void)argc; /* We don't need to use argc so we cast it as void */

    char srcFile[128];

    EDLN *head = NULL;
    initLinkedList(&head);
    EDLN *currentLine = head;

    int returnCode = HandleFileLoading(argv, srcFile, &head, &currentLine);
    if (returnCode == 1) { exit(1); }

    struct termios original; /* This is for storing the system's original terminal settings */
    struct termios raw; /* And this is for our text editor */
    EDMODE currentMode = INSERT;

    initTerminal(&original, &raw);
    
    int running = 1;
    char c;
    while (running) {
        if (read(STDIN_FILENO, &c, 1) == 1) {
            if (c == 27) { // ANSI ESCAPE KEYS
                if (read(STDIN_FILENO, &c, 1) == 0 || c != '[') {
                    HandleEscapeKeys(27, &head, &currentLine, &currentMode);
                } else {
                    read(STDIN_FILENO, &c, 1);
                    HandleEscapeKeys(c, &head, &currentLine, &currentMode);
                }

            } else if (currentMode == INSERT) { // INSERT MODE
                HandleInsertModeKeys(c, &head, &currentLine, &currentMode);
                
            } else if (currentMode == COMMAND) { // COMMAND MODE
                HandleCommandModeKeys(c, &head, &currentLine, &running, &currentMode);

            } else if (currentMode == FIND) { // FIND MODE
                HandleFindMode(c, head, &currentLine, &currentMode);
            }
        }
    }

    freeMemory(head);
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &original);
    return 0;
}