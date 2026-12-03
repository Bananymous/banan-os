set(SOURCES
	main.cpp
)

add_executable(aoc2026_day3 ${SOURCES})
banan_include_headers(aoc2026_day3 ban)
banan_link_library(aoc2026_day3 libc)

install(TARGETS aoc2026_day3 OPTIONAL)
