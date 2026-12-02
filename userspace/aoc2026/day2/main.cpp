#include <inttypes.h>
#include <stdio.h>

using i8  = int8_t;
using i16 = int16_t;
using i32 = int32_t;
using i64 = int64_t;

using u8  = uint8_t;
using u16 = uint16_t;
using u32 = uint32_t;
using u64 = uint64_t;

static i32 char_to_idx(char ch)
{
	const char map[] = "roygbv";
	for (i32 i = 0; map[i]; i++)
		if (ch == map[i])
			return i;
	return -1;
}

i64 part1(FILE* fp)
{
	i64 result = 0;
	for (i32 curr = 0, next; (next = char_to_idx(fgetc(fp))) != -1; curr = next)
		result += (5 + next - curr) % 6 + 1;
	return result;
}

i64 part2(FILE* fp)
{
	u32 counts[7] {};
	for (i32 idx; (idx = char_to_idx(fgetc(fp))) != -1;)
		counts[idx]++;
	counts[6] = counts[0];

	i64 result = 0;
	for (i32 curr = 6, i = 6; i > 0; i--)
	{
		if (counts[i] == 0)
			continue;
		result += counts[i] * 6 - (curr - i);
		curr = i;
	}

	return result;
}

int main(int argc, char** argv)
{
	const char* file_path = "/usr/share/aoc2026/day2_input.txt";

	if (argc >= 2)
		file_path = argv[1];

	FILE* fp = fopen(file_path, "r");
	if (fp == nullptr)
	{
		perror("fopen");
		return 1;
	}

	printf("part1: %" PRId64 "\n", part1(fp));

	fseek(fp, 0, SEEK_SET);

	printf("part2: %" PRId64 "\n", part2(fp));

	fclose(fp);
}
