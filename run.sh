#!/usr/bin/env bash
valgrind -d --leak-check=full --show-leak-kinds=all --track-origins=yes ./test.x86_64
