#include <BAN/HashMap.h>
#include <BAN/Vector.h>

#include <ctype.h>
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
	i32 x, y;
};

struct Equation
{
	BAN::HashMap<u32, i32> scalars;
	Point equal;

	u32 pivot() const
	{
		u32 min_idx = UINT32_MAX;
		for (const auto& [idx, _] : scalars)
			min_idx = BAN::Math::min(idx, min_idx);
		return min_idx;
	}
};

struct ParsedInput
{
	BAN::HashMap<u64, u32> name_to_idx;
	BAN::Vector<Equation> equations;
};

static inline constexpr u64 name_to_u64(const char* name)
{
	u64 result = 0;
	for (size_t i = 0; name[i]; i++)
		result |= static_cast<u64>(name[i]) << (8 * i);
	return result;
}

static ParsedInput parse_input(FILE* fp)
{
	ParsedInput result;

	const auto name_to_idx = [&result](const char* name) {
		const u64 name_u64 = name_to_u64(name);
		auto it = result.name_to_idx.find(name_u64);
		if (it == result.name_to_idx.end())
			it = MUST(result.name_to_idx.insert(name_u64, result.name_to_idx.size()));
		return it->value;
	};

	char buffer[128];
	while (fgets(buffer, sizeof(buffer), fp) && isupper(buffer[0]))
	{
		int x = 0, y = 0;
		char label[3][9];

		Equation equation;

		if      (sscanf(buffer, "%s is at %d,%d", label[0], &x, &y) == 3)
		{
			MUST(equation.scalars.insert(name_to_idx(label[0]),  1));
		}
		else if (sscanf(buffer, "%s is %d,%d from %s", label[0], &x, &y, label[1]) == 4)
		{
			MUST(equation.scalars.insert(name_to_idx(label[0]),  1));
			MUST(equation.scalars.insert(name_to_idx(label[1]), -1));
		}
		else if (sscanf(buffer, "%s is between %s and %s", label[0], label[1], label[2]) == 3)
		{
			MUST(equation.scalars.insert(name_to_idx(label[0]),  2));
			MUST(equation.scalars.insert(name_to_idx(label[1]), -1));
			MUST(equation.scalars.insert(name_to_idx(label[2]), -1));
		}
		else
			ASSERT_NOT_REACHED();

		equation.equal = { .x = x, .y = y };

		MUST(result.equations.push_back(BAN::move(equation)));
	}

	return result;
}

static void transform_to_row_echelon(BAN::Span<Equation> equations, u32 num_columns)
{
	// TODO: optimize this. there is no need to transform the whole matrix

	const auto value_or_zero = [](const BAN::HashMap<u32, i32>& values, u32 key) {
		auto it = values.find(key);
		return (it == values.end()) ? 0 : it->value;
	};

	for (u32 col = 0, row = 0; col < num_columns && row < equations.size(); col++)
	{
		const u32 pivot_idx = [&]() -> u32 {
			for (u32 i = row; i < equations.size(); i++)
				if (equations[i].scalars.contains(col))
					return i;
			return UINT32_MAX;
		}();

		if (pivot_idx == UINT32_MAX)
			continue;

		BAN::swap(equations[row], equations[pivot_idx]);

		const auto& pivot_eq = equations[row];
		const auto pivot_scalar = pivot_eq.scalars[col];

		for (u32 other_idx = 0; other_idx < equations.size(); other_idx++)
		{
			auto& other_eq = equations[other_idx];
			if (&other_eq == &pivot_eq)
				continue;

			const auto other_scalar = value_or_zero(other_eq.scalars, col);
			if (other_scalar == 0)
				continue;

			const auto scalar_lcm = BAN::Math::lcm(other_scalar, pivot_scalar);
			const auto pivot_mult = scalar_lcm / pivot_scalar;
			const auto other_mult = scalar_lcm / other_scalar;

			for (auto& [_, scalar] : other_eq.scalars)
				scalar *= other_mult;

			for (const auto& [col, scalar] : pivot_eq.scalars)
			{
				auto it = other_eq.scalars.find(col);
				if (it == other_eq.scalars.end())
					it = MUST(other_eq.scalars.insert(col, 0));
				it->value -= scalar * pivot_mult;
			}

			for (auto it = other_eq.scalars.begin(); it != other_eq.scalars.end();)
				it = (it->value == 0)
					? other_eq.scalars.remove(it)
					: BAN::next(it, 1);

			other_eq.equal = {
				.x = other_eq.equal.x * other_mult - pivot_eq.equal.x * pivot_mult,
				.y = other_eq.equal.y * other_mult - pivot_eq.equal.y * pivot_mult,
			};
		}

		row++;
	}
}

static Point evaluate_from_row_echelon(u32 idx, BAN::Span<const Equation> equations, int depth = 0)
{
	// TODO: binary search but reduction takes 10x more time than this so idc

	for (const auto& equation : equations)
	{
		if (equation.pivot() != idx)
			continue;

		Point result = equation.equal;

		for (const auto& [var, scalar] : equation.scalars)
		{
			if (var == idx)
				continue;
			const auto resolved = evaluate_from_row_echelon(var, equations, depth + 1);
			result.x -= scalar * resolved.x;
			result.y -= scalar * resolved.y;
		}

		return Point {
			.x = result.x / equation.scalars[idx],
			.y = result.y / equation.scalars[idx],
		};
	}

	ASSERT_NOT_REACHED();
}

Point part1(FILE* fp)
{
	auto input = parse_input(fp);
	transform_to_row_echelon(input.equations.span(), input.name_to_idx.size());
	return evaluate_from_row_echelon(input.name_to_idx[name_to_u64("SHOVEL")], input.equations.span());
}

Point part2(FILE* fp)
{
	auto input = parse_input(fp);
	transform_to_row_echelon(input.equations.span(), input.name_to_idx.size());
	return evaluate_from_row_echelon(input.name_to_idx[name_to_u64("X")], input.equations.span());
}

int main(int argc, char** argv)
{
	const char* file_path = "/usr/share/aoc2026/day7_input.txt";

	if (argc >= 2)
		file_path = argv[1];

	FILE* fp = fopen(file_path, "r");
	if (fp == nullptr)
	{
		perror("fopen");
		return 1;
	}

	const auto p1 = part1(fp);
	printf("part1: %" PRId32 ",%" PRId32 "\n", p1.x, p1.y);

	fseek(fp, 0, SEEK_SET);

	const auto p2 = part2(fp);
	printf("part2: %" PRId32 ",%" PRId32 "\n", p2.x, p2.y);

	fclose(fp);
}
