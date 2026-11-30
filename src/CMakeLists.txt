add_executable(p1 main.c
        tokenization.c
        bigram.c
        inference.c
        interface.c)

target_link_directories(p1 PUBLIC .)
if (LINUX)
    target_compile_options(p1 PRIVATE -fsanitize=address -Wall -Wextra -pedantic-errors)
    target_link_options(p1 PRIVATE -fsanitize=address)
elseif (WIN32)
    target_compile_options(p1 PRIVATE /W4)
endif ()