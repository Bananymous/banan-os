set(SOURCES
	main.cpp
)

add_executable(aoc2026_full ${SOURCES})
banan_include_headers(aoc2026_full ban)
banan_link_library(aoc2026_full libc)

install(TARGETS aoc2026_full OPTIONAL)
