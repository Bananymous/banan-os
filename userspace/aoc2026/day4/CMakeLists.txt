set(SOURCES
	main.cpp
)

add_executable(aoc2026_day4 ${SOURCES})
banan_include_headers(aoc2026_day4 ban)
banan_link_library(aoc2026_day4 libc)

install(TARGETS aoc2026_day4 OPTIONAL)
