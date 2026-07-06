#ifndef EDTOOLS
#define EDTOOLS

#include "foundation.h"

/* Excepts _args to be in the form of "row:column" where row and column are integers as it acts as the jump destination
   ** Returns -2 if the new row is more than how many rows the file contains
   ** Returns -1 if it can't convert _args into integers 
   ** Returns 0 if _args contains negative line numbers 
   ** Returns 1 on success 
   
   NOTE: if the new column is too big for the given line, the cursor will snap to the end of that line */
int jump(EDLN **currentLine, EDLN **head, int *curr_row, int *curr_col, char *_args);

/* By default, finds all occurrences of _targetStr in the current file and the lines will be 'streamed' so to get the potential next line, call find(NULL, other params...);
   Returns NULL if no occurences were found and uses _searchFlag to determine when to stop searching as follows:
   ** "first" to find the first occurrence of _target
   ** "last" to find the last occurrence of _target 
   
   'direction' should be used to determine whether to go back in the found lines with -1 or forward with 1 
   NOTE: The function is case-sensitive so if you try to find "Dog" and a line contains "dog", it won't find a line */
EDLN* find(EDLN *head, int direction, const char *_targetStr, const char *_searchFlag);

#endif