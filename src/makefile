# Nexis makefile
# Updated 26/12/2026

CC = gcc

RELEASE_DIR = ../build/release
DEBUG_DIR = ../build/debug

main:
	mkdir -p $(RELEASE_DIR)
	$(CC) common_defs.c options.c input_parser.c nexis.c ./df-containers/df_vector.c nexis_logging.c -o $(RELEASE_DIR)nexis

debug:
	mkdir -p $(DEBUG_DIR)
	$(CC) common_defs.c options.c input_parser.c nexis.c ./df-containers/df_vector.c nexis_logging.c -g -o $(DEBUG_DIR)nexis

clear:
	rm -rf ../build
