# Nexis makefile
# Updated 26/12/2026

CC = gcc

RELEASE_DIR = ../build/release
DEBUG_DIR = ../build/debug

SOURCE_FILES = 	nexis_logging.c \
		common_defs.c \
		options.c \
		input_parser.c\
		nexis.c

INCLUDE = -I../include
LIBS = -L../lib -ldf_vector

release:
	mkdir -p $(RELEASE_DIR)
	$(CC) $(SOURCE_FILES) $(INCLUDE) $(LIBS) -o $(RELEASE_DIR)/nexis

debug:
	mkdir -p $(DEBUG_DIR)
	$(CC) $(SOURCE_FILES) $(INCLUDE) $(LIBS) -g -o $(DEBUG_DIR)/nexis

clear:
	rm -rf ../build
