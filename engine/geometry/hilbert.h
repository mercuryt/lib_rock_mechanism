#pragma once
#include <array>
#include <cassert>
#include <cstdint>

// 3D Hilbert index (Skilling's transpose algorithm, "Programming the Hilbert curve", 2004).
// `order` is the number of bits per axis; the curve covers a (2^order)^3 cube and
// returns indices in [0, 2^(3*order)). Coordinates must be < 2^order.
// Consecutive indices are always face-adjacent cells.
constexpr uint64_t hilbertIndex3D(uint32_t x, uint32_t y, uint32_t z, int order)
{
	assert(order <= 15);
	std::array<uint64_t, 3> X{x, y, z};
	const uint32_t M = 1u << (order - 1);

	// Inverse undo excess work.
	for(uint32_t Q = M; Q > 1; Q >>= 1)
	{
		const uint32_t P = Q - 1;
		for(int i = 0; i < 3; ++i)
		{
			if(X[i] & Q)
				X[0] ^= P; // invert low bits of X[0]
			else
			{
				const uint32_t t = (X[0] ^ X[i]) & P; // exchange low bits of X[0] and X[i]
				X[0] ^= t;
				X[i] ^= t;
			}
		}
	}
	// Gray encode.
	for(int i = 1; i < 3; ++i)
		X[i] ^= X[i - 1];
	uint32_t t = 0;
	for(uint32_t Q = M; Q > 1; Q >>= 1)
		if(X[2] & Q)
			t ^= Q - 1;
	for(int i = 0; i < 3; ++i)
		X[i] ^= t;

	// Interleave the transposed bits into one index, most significant first.
	uint64_t index = 0;
	for(int bit = order - 1; bit >= 0; --bit)
		for(int i = 0; i < 3; ++i)
			index = (index << 1) | ((X[i] >> bit) & 1u);
	return index;
}