CC := gcc
CFLAGS := -std=c99 -Wall -Wextra -pedantic
OBJDIR := obj
SOURCES := main.c abb.c avl.c llrb.c lista.c
OBJECTS := $(SOURCES:%.c=$(OBJDIR)/%.o)
TARGET := trabalho

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) -o $@ $(OBJECTS) -lm

%.o: src/%.c | $(OBJDIR)
	$(CC) $(CFLAGS) -Iheaders -c $< -o $(OBJDIR)/$@

$(OBJDIR):
	mkdir -p $(OBJDIR)

clean:
	rm -rf $(OBJDIR) $(TARGET)

.PHONY: all clean
