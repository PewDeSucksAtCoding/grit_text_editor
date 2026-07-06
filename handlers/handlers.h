/* HANDLERS MAKE THE CODE EASIER TO READ AND FOLLOW AND THEY ALSO ELIMATE THE NEED TO PASS VARIABLES (AS A REFERENCE OR COPY) ACROSS MULTIPLE FILES */

#ifndef HANDLERS
#define HANDLERS

#include "foundation.h"

/* Handles the ESC key presses. NOTE: arrow keys also contain the ANSI escape code and are basically indistinguishable from ESC presses but this function handles both correctly */
void HandleEscapeKeys(char key, EDLN **head, EDLN **currentLine, EDMODE *currentMode);
/* Handles all key presses when editing a file in insert mode */
void HandleInsertModeKeys(char key, EDLN **head, EDLN **currentLine, EDMODE *currentMode);
/* Handles all key presses when on command mode */
void HandleCommandModeKeys(char key, EDLN **head, EDLN **currentLine, int *running, EDMODE *currentMode);
/* Loads a the given file at run time (./grit given file) for the editor. Returns 1 on failure and 0 on success */
int HandleFileLoading(char **argv, char *srcFile, EDLN **head, EDLN **currentLine);
/* A separate handling function for the FIND mode + interface */
void HandleFindMode(char key, EDLN *head, EDLN **currentLine, EDMODE *currentMode);

#endif