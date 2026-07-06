/* INCLUDES ALL THE FUNCTION DEFINITIONS THAT MAKE UP THE CORE FUNCTIONALITY OF THE ENTIRE EDITOR */

#ifndef CORETOOLS
#define CORETOOLS

#include <termios.h>
#include "foundation.h"

/* This function is made just to make the cursor adapt correctly to the current line number
   So for example line 9 is going to need less padding that line 145 because the number itself 
   take so much room in the terminal view */
int getGutterOffset(EDLN *head);

/* Modifies the terminal settings so that the program can enter 'raw' mode for the text editor functionality.
   ! IMPORTANT ! INCLUDE "tcsetattr(STDIN_FILENO, TCSAFLUSH, &original);" AT THE currentLine OF YOUR MAIN PROGRAM SO THAT YOUR TERMINAL SETTINGS TO GET BRICKED! */
void initTerminal(struct termios *original, struct termios *raw);

void initLinkedList(EDLN **head);
void newLine(EDLN **currentLine);
void backSpace(EDLN **currentLine);
void refreshEditor(EDLN *head, char *cmdLn, char *cmdOutLn, EditorState *state, EDMODE currentMode);

/* This is for the ensureLineSize function and the dynamic line size design.
   This function takes the size of the currentLine and returns
   an appropriate new size for a new line */
int figureAppropriateNewSize(int _size);
/* If necessary, doubles the currentLine's content size in memory to make new content fit */
void ensureLineSize(EDLN *currentLine);
void freeMemory(EDLN *head);

/* Inserts a new character to the current line if the cursor is not at the end of the current line */
void insertCharacterToLine(EDLN *head, EDLN **currentLine, char insertable, int cursor_column);

/* Deletes a character from the current line if the cursor is not at the end of the current line */
void deleteCharacterFromLine(EDLN *head, EDLN **currentLine, int cursor_column);

#endif