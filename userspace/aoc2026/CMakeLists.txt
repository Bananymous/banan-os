set(AOC2026_PROJECTS
	day1
	day2
	day3
	day4
	day5
	day6
	day7
	day8
	day9
	full
)

set(BANAN_AOC2026_BIN   ${CMAKE_INSTALL_BINDIR}/aoc2026)
set(BANAN_AOC2026_INPUT ${BANAN_SHARE}/aoc2026)

set(CMAKE_INSTALL_BINDIR ${BANAN_AOC2026_BIN})

add_custom_target(aoc2026)

file(GLOB_RECURSE input_files "input/*")
foreach(file ${input_files})
	install(FILES ${file} DESTINATION ${BANAN_AOC2026_INPUT})
endforeach()

foreach(AOC2026_PROJECT ${AOC2026_PROJECTS})
	add_subdirectory(${AOC2026_PROJECT})
	add_dependencies(aoc2026 aoc2026_${AOC2026_PROJECT})

	target_link_options(aoc2026_${AOC2026_PROJECT} PRIVATE -nolibc)
	target_compile_options(aoc2026_${AOC2026_PROJECT} PRIVATE -g -O2 -Wall -Wextra -Werror)
endforeach()

add_dependencies(userspace aoc2026)
