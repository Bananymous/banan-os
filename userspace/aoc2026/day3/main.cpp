#include <BAN/Math.h>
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

struct Point
{
	u16 x, y;
};

struct Map
{
	BAN::Vector<Point> points;

	u16 w, h;
	BAN::Vector<uint64_t> bitmap;

	bool contains(u16 x, u16 y) const
	{
		if (x >= w || y >= h)
			return false;
		const u32 idx = y * w + x;
		return bitmap[idx / 64] & ((u64)1 << (idx % 64));
	}
};

static const Map parse_input(FILE* fp)
{
	Map result {};

	char buffer[1024];
	while (fgets(buffer, sizeof(buffer), fp))
	{
		u16 x = 0;
		for (; buffer[x] == '#' || buffer[x] == '.'; x++)
			if (buffer[x] == '#')
				MUST(result.points.push_back({ .x = x, .y = result.h }));
		result.w = BAN::Math::max(result.w, x);
		result.h++;
	}

	MUST(result.bitmap.resize((result.w * result.h + 63) / 64, 0));
	for (const auto point : result.points)
	{
		const u32 idx = point.y * result.w + point.x;
		result.bitmap[idx / 64] |= (u64)1 << (idx % 64);
	}

	return result;
}

static i64 solve(FILE* fp, bool allow_diagonal)
{
	const auto map = parse_input(fp);

	i64 result = 0;
	for (size_t i = 0; i < map.points.size(); i++)
	{
		for (size_t j = i + 1; j < map.points.size(); j++)
		{
			const auto p1 = map.points[i];
			const auto p2 = map.points[j];

			if (allow_diagonal)
			{
				if (p1.x >= p2.x)
					continue;
			}
			else
			{
				if (p1.y != p2.y)
					break;
			}

			const u16 dx = p2.x - p1.x;
			const u16 dy = p2.y - p1.y;
			result += map.contains(p1.x - dy, p1.y + dx)
			       && map.contains(p2.x - dy, p2.y + dx);
		}
	}

	return result;
}

i64 part1(FILE* fp)
{
	return solve(fp, false);
}

i64 part2(FILE* fp)
{
	return solve(fp, true);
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
