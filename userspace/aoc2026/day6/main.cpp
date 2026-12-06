#include <BAN/HashMap.h>
#include <BAN/Vector.h>

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>

using i8  = int8_t;
using i16 = int16_t;
using i32 = int32_t;
using i64 = int64_t;

using u8  = uint8_t;
using u16 = uint16_t;
using u32 = uint32_t;
using u64 = uint64_t;

struct Light
{
	u16 conn_count { };
	u16 conns[4]   { };
};

struct Point
{
	i32 x, y;

	bool operator==(const Point& other) const
	{
		return x == other.x && y == other.y;
	}
};

static BAN::HashMap<u16, Light> parse_lights(FILE* fp)
{
	BAN::HashMap<u16, Light> result;

	int id, ret, conns[4];
	while ((ret = fscanf(fp, "%d-%d,%d,%d,%d", &id, &conns[0], &conns[1], &conns[2], &conns[3])) > 0)
	{
		const u32 conn_count = ret - 1;
		ASSERT(conn_count >= 1);

		for (u32 i = 0; i < conn_count; i++)
		{
			auto it = result.find(conns[i]);
			if (it == result.end())
				it = MUST(result.insert(conns[i], {}));
			it->value.conns[it->value.conn_count++] = id;
		}

		auto it = result.find(id);
		if (it == result.end())
			it = MUST(result.insert(id, {}));
		for (u32 i = 0; i < conn_count; i++)
			it->value.conns[it->value.conn_count++] = conns[i];
	}

	return result;
}

static BAN::Vector<BAN::Vector<u16>> parse_grid(FILE* fp)
{
	const auto lights = parse_lights(fp);

	const size_t grid_size = [&lights]() -> size_t {
		for (size_t size = 1; size < 1000; size += 2)
			if (size * size == lights.size())
				return size;
		ASSERT_NOT_REACHED();
	}();

	BAN::Vector<BAN::Vector<u16>> result;
	for (size_t y = 0; y < grid_size; y++)
		MUST(result.push_back({ grid_size, 0 }));

	const auto [corner_id, corner] = [&lights]() {
		for (const auto& light : lights)
			if (light.value.conn_count == 2)
				return light;
		ASSERT_NOT_REACHED();
	}();

	result[0][0] = corner_id;
	result[0][1] = corner.conns[0];

	for (size_t x = 1; x < grid_size - 1; x++)
	{
		const auto light = lights[result[0][x]];

		for (u16 i = 0; i < light.conn_count; i++)
		{
			if (result[0][x - 1] == light.conns[i])
				continue;

			const auto conn = lights[light.conns[i]];
			if (conn.conn_count == 4)
				continue;

			result[0][x + 1] = light.conns[i];
			break;
		}
	}

	for (size_t y = 0; y < grid_size - 1; y++)
	{
		for (size_t x = 0; x < grid_size; x++)
		{
			const auto light = lights[result[y][x]];

			for (u16 i = 0; i < light.conn_count; i++)
			{
				if (y > 0 && result[y - 1][x] == light.conns[i])
					continue;
				if (x > 0 && result[y][x - 1] == light.conns[i])
					continue;
				if (x + 1 < grid_size && result[y][x + 1] == light.conns[i])
					continue;

				result[y + 1][x] = light.conns[i];
				break;
			}
		}
	}

	return result;
}

i64 part1(FILE* fp)
{
	const auto grid = parse_grid(fp);
	return grid[grid.size() / 2][grid.size() / 2];
}

Point part2(FILE* fp)
{
	const auto grid = parse_grid(fp);

	const Point dst[3] {
		{ 47, 30 },
		{ 29, 59 },
		{ 56, 35 },
	};

	Point src[3] {};
	Point target {};
	for (size_t y = 0; y < grid.size(); y++)
		for (size_t x = 0; x < grid.size(); x++)
			if (const u16 id = grid[y][x]; id == 2026 || id <= 3)
				(id == 2026 ? target : src[id - 1]) = {
					.x = static_cast<i32>(x),
					.y = static_cast<i32>(y),
				};

	for (u32 reflect = 0; reflect < 2; reflect++) for (u32 rotation = 0; rotation < 4; rotation++)
	{
		i32 tx = 0, ty = 0;
		const auto transform = [&](Point point) -> Point {
			if (reflect)
				point.y = -point.y;

			switch (rotation)
			{
				case 0: return {  point.x + tx,  point.y + ty };
				case 1: return { -point.y + tx,  point.x + ty };
				case 2: return { -point.x + tx, -point.y + ty };
				case 3: return {  point.y + tx, -point.x + ty };
			}

			ASSERT_NOT_REACHED();
		};

		const Point point = transform(src[0]);
		tx = dst[0].x - point.x;
		ty = dst[0].y - point.y;

		if (transform(src[1]) != dst[1])
			continue;

		if (transform(src[2]) != dst[2])
			continue;

		return transform(target);
	}

	ASSERT_NOT_REACHED();
}

int main(int argc, char** argv)
{
	const char* file_path = "/usr/share/aoc2026/day6_input.txt";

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

	const auto point = part2(fp);
	printf("part2: %" PRIi32 ",%" PRIi32"\n", point.x, point.y);

	fclose(fp);
}
