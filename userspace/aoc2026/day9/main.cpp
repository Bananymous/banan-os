#include <BAN/HashSet.h>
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

enum Direction
{
	DIR_T = 1 << 0,
	DIR_L = 1 << 1,
	DIR_B = 1 << 2,
	DIR_R = 1 << 3,
};

static constexpr inline u8 opposite_dir(u8 dir)
{
	switch (dir)
	{
		case DIR_T: return DIR_B;
		case DIR_B: return DIR_T;
		case DIR_L: return DIR_R;
		case DIR_R: return DIR_L;
	}
	ASSERT_NOT_REACHED();
}

struct Point
{
	u32 x, y;

	constexpr bool operator==(const Point& other) const
	{
		return x == other.x && y == other.y;
	}
};

struct PointHash
{
	constexpr BAN::hash_t operator()(const Point& point) const
	{
		return BAN::hash<u32>()((point.y << 16) | point.x);
	}
};

static constexpr i32 directions[][3] {
	{ DIR_T,  0, -1 },
	{ DIR_B,  0,  1 },
	{ DIR_L, -1,  0 },
	{ DIR_R,  1,  0 },
};

static BAN::Vector<BAN::Vector<u8>> parse_input(FILE* fp)
{
	const auto char_to_cell = [](char ch) {
		switch (ch)
		{
			case '#': return 0;
			case '.': return DIR_T | DIR_B | DIR_L | DIR_R;
			case '|': return DIR_T | DIR_B;
			case '-': return DIR_L | DIR_R;
			case 'F': return DIR_B | DIR_R;
			case '7': return DIR_B | DIR_L;
			case 'L': return DIR_T | DIR_R;
			case 'J': return DIR_T | DIR_L;
		}
		ASSERT_NOT_REACHED();
	};

	BAN::Vector<BAN::Vector<u8>> result;

	char buffer[256];
	while (fgets(buffer, sizeof(buffer), fp))
	{
		const auto line = BAN::StringView(buffer);
		ASSERT(!line.empty() && line.back() == '\n');

		BAN::Vector<u8> row;
		for (size_t i = 0; i < line.size() - 1; i++)
			MUST(row.push_back(char_to_cell(line[i])));
		row.front() &= ~DIR_L;
		row.back()  &= ~DIR_R;

		MUST(result.push_back(BAN::move(row)));
	}

	for (u8& cell : result.front())
		cell &= ~DIR_T;
	for (u8& cell : result.back())
		cell &= ~DIR_B;

	return result;
}

static u8 evaluate_cell(const BAN::Vector<BAN::Vector<u8>>& grid, u32 x, u32 y)
{
	u8 new_cell = grid[y][x];
	for (const auto& [dir, xoff, yoff] : directions)
		if ((new_cell & dir) && !(grid[y + yoff][x + xoff] & opposite_dir(dir)))
			new_cell &= ~dir;
	ASSERT(BAN::Math::popcount(new_cell) >= 2);

	u8 req_mask = 0;
	for (const auto& [dir, xoff, yoff] : directions)
		if ((new_cell & dir) && BAN::Math::popcount(grid[y + yoff][x + xoff]) == 2)
			req_mask |= dir;
	ASSERT(BAN::Math::popcount(req_mask) <= 2);
	if (BAN::Math::popcount(req_mask) == 2)
		new_cell = req_mask;

	return new_cell;
}

static void resolve_simple(BAN::Vector<BAN::Vector<u8>>& grid, BAN::Optional<Point> modified_point = {})
{
	const auto add_point_to_check = [&grid](BAN::HashSet<Point, PointHash>& container, Point point) {
		if (point.y >= grid.size() || point.x >= grid[point.y].size())
			return;
		if (BAN::Math::popcount(grid[point.y][point.x]) <= 2)
			return;
		MUST(container.insert(point));
	};

	BAN::HashSet<Point, PointHash> to_check;

	if (modified_point.has_value())
	{
		const auto [x, y] = *modified_point;
		add_point_to_check(to_check, { x,     y - 1 });
		add_point_to_check(to_check, { x,     y + 1 });
		add_point_to_check(to_check, { x - 1, y     });
		add_point_to_check(to_check, { x + 1, y     });
	}
	else
	{
		for (u32 y = 0; y < grid.size(); y++)
			for (u32 x = 0; x < grid[y].size(); x++)
				if (BAN::Math::popcount(grid[y][x]) > 2)
					MUST(to_check.insert({ x, y }));
	}

	while (!to_check.empty())
	{
		BAN::HashSet<Point, PointHash> next_to_check;

		for (const auto [x, y] : to_check)
		{
			const u8 new_cell = evaluate_cell(grid, x, y);
			if (new_cell == grid[y][x])
				continue;
			grid[y][x] = new_cell;

			for (const auto& [_, xoff, yoff] : directions)
				add_point_to_check(next_to_check, { x + xoff, y + yoff });
		}

		to_check = BAN::move(next_to_check);
	}
}

static bool is_closed_loop(const BAN::Vector<BAN::Vector<u8>>& grid, Point point)
{
	BAN::HashSet<Point, PointHash> visited;
	MUST(visited.insert(point));

	for (;;)
	{
		const auto cell = grid[point.y][point.x];
		if (BAN::Math::popcount(cell) != 2)
			return false;

		bool should_continue = false;
		for (const auto& [dir, xoff, yoff] : directions)
		{
			if (!(cell & dir))
				continue;

			const auto next = Point {
				.x = point.x + xoff,
				.y = point.y + yoff,
			};

			if (visited.contains(next))
				continue;
			MUST(visited.insert(next));

			point = next;

			should_continue = true;
			break;
		}

		if (!should_continue)
			return true;
	}
}

static void resolve_full(BAN::Vector<BAN::Vector<u8>>& grid)
{
	resolve_simple(grid);

	for (;;)
	{
		bool everything_done = true;
		bool something_changed = false;

		for (u32 y = 0; y < grid.size(); y++)
		{
			for (u32 x = 0; x < grid[y].size(); x++)
			{
				const auto cell = grid[y][x];

				const auto popcount = BAN::Math::popcount(cell);
				if (popcount > 2)
					everything_done = false;
				if (popcount != 3)
					continue;

				i32 forced_dir = 0;
				for (const auto& [dir, xoff, yoff] : directions)
					if ((cell & dir) && BAN::Math::popcount(grid[y + yoff][x + xoff]) == 2 && (grid[y + yoff][x + xoff] & opposite_dir(dir)))
						forced_dir = dir;
				if (forced_dir == 0)
					continue;

				i32 invalid_dir = 0;
				for (const auto& [dir, xoff, yoff] : directions)
				{
					if (dir == forced_dir || !(cell & dir))
						continue;

					grid[y][x] = dir | forced_dir;

					const auto evaluated = evaluate_cell(grid, x + xoff, y + yoff);
					if (BAN::Math::popcount(evaluated) != 2)
					{
						grid[y][x] = cell;
						continue;
					}

					const auto temp = grid[y + yoff][x + xoff];
					grid[y + yoff][x + xoff] = evaluated;
					if (is_closed_loop(grid, { x, y }))
						invalid_dir = dir;
					grid[y + yoff][x + xoff] = temp;

					grid[y][x] = cell;
				}

				if (invalid_dir == 0)
					continue;

				for (const auto& [dir, xoff, yoff] : directions)
				{
					if (dir == forced_dir || dir == invalid_dir || !(cell & dir))
						continue;

					grid[y][x] = dir | forced_dir;
					resolve_simple(grid, Point { x, y });

					something_changed = true;
					break;
				}
			}
		}

		if (everything_done == 0)
			return;
		ASSERT(something_changed);
	}
}

static i64 get_print_cost(const BAN::Vector<BAN::Vector<u8>>& grid)
{
	const auto cell_to_cost = [](u8 cell) {
		switch (cell)
		{
			case DIR_T | DIR_B: return 2;
			case DIR_L | DIR_R: return 3;
			case DIR_B | DIR_R: return 5;
			case DIR_B | DIR_L: return 7;
			case DIR_T | DIR_R: return 11;
			case DIR_T | DIR_L: return 13;
		}
		return 0;
	};

	i64 cost = 0;
	for (u32 y = 0; y < grid.size(); y++)
		for (u32 x = 0; x < grid[y].size(); x++)
			cost += (1 + y + 1000 * x) * cell_to_cost(grid[y][x]);
	return cost;
}

i64 part1(FILE* fp)
{
	auto grid = parse_input(fp);
	resolve_simple(grid);
	return get_print_cost(grid);
}

i64 part2(FILE* fp)
{
	auto grid = parse_input(fp);
	resolve_full(grid);
	return get_print_cost(grid);
}

int main(int argc, char** argv)
{
	const char* file_path = "/usr/share/aoc2026/day9_input.txt";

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
