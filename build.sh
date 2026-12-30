#!/usr/bin/env bash
gcc -g -ggdb -fsanitize=address,undefined -o test.x86_64 test.c toml.c
