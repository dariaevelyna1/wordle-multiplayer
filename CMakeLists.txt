cmake_minimum_required(VERSION 3.27)
project(wordle C)

set(CMAKE_C_STANDARD 11)

add_executable(wordle main.c
        server.c
        game.h
        game.c)
