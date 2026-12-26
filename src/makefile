# Nexis makefile
# Updated 26/12/2026

CC = gcc

RELEASE_DIR = ../build/release
DEBUG_DIR = ../build/debug

SOURCE_FILES = 	./df-containers/df_vector.c \
		nexis_logging.c \
		common_defs.c \
		options.c \
		input_parser.c\
		nexis.c\

release:
	mkdir -p $(RELEASE_DIR)
	$(CC) $(SOURCE_FILES) -o $(RELEASE_DIR)/nexis

debug:
	mkdir -p $(DEBUG_DIR)
	$(CC) $(SOURCE_FILES) -g -o $(DEBUG_DIR)/nexis

clear:
	rm -rf ../build
