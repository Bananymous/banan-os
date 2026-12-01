set(SOURCES
	main.cpp
)

add_executable(aoc2026_day1 ${SOURCES})
banan_include_headers(aoc2026_day1 ban)
banan_link_library(aoc2026_day1 libc)

install(TARGETS aoc2026_day1 OPTIONAL)
