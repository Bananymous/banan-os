set(SOURCES
	main.cpp
)

add_executable(aoc2026_day-template ${SOURCES})
banan_include_headers(aoc2026_day-template ban)
banan_link_library(aoc2026_day-template libc)

install(TARGETS aoc2026_day-template OPTIONAL)
