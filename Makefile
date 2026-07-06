CC = gcc
CFLAGS = -Wall -Wextra -std=gnu99 -Icore -IeditorTools -Ifile_IO -Ihandlers

TARGET = grit

SRCS = core/main.c \
       core/coreTools.c \
       editorTools/edtools.c \
       file_IO/file_IO.c \
       handlers/handlers.c

OBJS = $(SRCS:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)