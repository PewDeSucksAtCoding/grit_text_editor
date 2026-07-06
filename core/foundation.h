#ifndef FOUNDATION
#define FOUNDATION

/* ** Holds a pointer to the line contents buffer and an array position that always points to the end of a line with an offset of +1 you get the line size in bytes.
   ** 'capacity' is a power-of-two size in bytes of how much text a single line can hold. 
   ** Also holds a pointer to the previous and next line node. */
typedef struct editorLine {
    char *contents; /* This needs to be freed after usage! */
    int array_pos;
    int capacity; // Should be initialized to 32 bytes
    struct editorLine *prev;
    struct editorLine *next;
} EDLN;

/* This is specifically build for the handlers (check handlers.c) so that they can monitor and update the current state of the editor */
typedef struct editorState {
    int cursor_row;
    int cursor_column;
    int window_top_row;
    int code_mode;
    char src_file[128];
} EditorState;

typedef enum EditorMode { INSERT, COMMAND, FIND } EDMODE;

#endif