CC = gcc
CFLAGS = -Wall -Wextra -g
CPPFLAGS =
LDFLAGS =

PROGRAMS = mandel mandelmovie
MANDEL_OBJECTS = mandel.o jpegrw.o
MOVIE_OBJECTS = mandelmovie.o
DEPENDENCIES = mandel.d jpegrw.d mandelmovie.d

.PHONY: all clean

all: $(PROGRAMS)

mandel: $(MANDEL_OBJECTS)
	$(CC) $(LDFLAGS) -pthread -o $@ $^ -ljpeg

mandel.o: CFLAGS += -pthread

mandelmovie: $(MOVIE_OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $^

%.o: %.c
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -c $< -o $@

clean:
	rm -f $(MANDEL_OBJECTS) $(MOVIE_OBJECTS) $(PROGRAMS) $(DEPENDENCIES)
