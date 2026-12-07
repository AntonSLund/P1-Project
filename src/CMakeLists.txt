add_executable(p1
    main.c
    tokenization.c
    bigram.c
    inference.c
    interface.c
    collections.c
)

target_link_directories(p1 PUBLIC .)
target_compile_definitions(p1 PRIVATE GIT_HASH="${GIT_HASH}")

if (LINUX)
    target_compile_options(p1 PRIVATE -fsanitize=address -Wall -Wextra -pedantic-errors)
    target_link_options(p1 PRIVATE -fsanitize=address)
elseif (MSVC)
    target_compile_options(p1 PRIVATE /W4)
endif ()

