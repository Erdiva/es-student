add_library(logging STATIC src/log.c)
target_include_directories(logging PUBLIC include PRIVATE include/logging)
