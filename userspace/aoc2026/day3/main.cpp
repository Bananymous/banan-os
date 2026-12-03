#include <BAN/StringView.h>
#include <BAN/Vector.h>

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

static BAN::Vector<BAN::Vector<bool>> parse_input(FILE* fp)
{
	BAN::Vector<BAN::Vector<bool>> result;

	char buffer[1024];
	while (fgets(buffer, sizeof(buffer), fp))
	{
		auto line = BAN::StringView(buffer);
		ASSERT(line.back() == '\n');

		line = line.substring(0, line.size() - 1);
		if (line.empty())
			break;

		BAN::Vector<bool> row(line.size());
		for (size_t i = 0; i < line.size(); i++)
			row[i] = (line[i] == '#');
		MUST(result.push_back(BAN::move(row)));
	}

	return result;
}

i64 part1(FILE* fp)
{
	const auto grid = parse_input(fp);
	const u32 h = grid.size(), w = grid[0].size();

	i64 result = 0;
	for (u32 y = 0; y < h; y++)
	{
		for (u32 x = 0; x < w; x++)
		{
			if (!grid[y][x])
				continue;

			const u32 max_w = BAN::Math::min(h - y, w - x);
			for (u32 w = 1; w < max_w; w++)
				result += grid[y][x + w] && grid[y + w][x] && grid[y + w][x + w];
		}
	}

	return result;
}

i64 part2(FILE* fp)
{
	const auto grid = parse_input(fp);
	const u32 h = grid.size(), w = grid[0].size();

	i64 result = 0;
	for (u32 y = 0; y < h; y++)
	{
		for (u32 x = 0; x < w; x++)
		{
			if (!grid[y][x])
				continue;

			for (u32 dy = 0; y + dy < h && dy <= x; dy++)
				for (u32 dx = 1; x + dx < w && y + dy + dx < h; dx++)
					result += grid[y + dy][x + dx] && grid[y + dx][x - dy] && grid[y + dy + dx][x + dx - dy];
		}
	}

	return result;
}

int main(int argc, char** argv)
{
	const char* file_path = "/usr/share/aoc2026/day3_input.txt";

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
