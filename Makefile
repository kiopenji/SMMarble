TARGET = SMMarble.exe
SRCS = main.c smm_object.c smm_database.c
OBJS = $(SRCS:.c=.o)
CC = gcc
CFLAGS = -g -Wall -fexec-charset=CP949

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $(TARGET)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	del /f /q $(OBJS) $(TARGET)