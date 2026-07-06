#ifndef FILE_IO
#define FILE_IO

#include "foundation.h"

/* Returns 2 if the file doesn't exist (just create a new one), 1 on success, and 0 on a true failure that **needs seperate error handling** */
int readFromFile(EDLN **head, EDLN **current, const char *targetFile, int *cursor_row, int *cursor_column);
/* A simple function for iterating over the lines and using fprintf for printing them to a file */
int writeToFile(EDLN *head, const char *targetFile);

#endif