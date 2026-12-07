#include <level/gen/NoiseMap.hpp>
#include <util/JavaRandom.hpp>
#include <stddef.h>
#include <vector>

//NoiseMap.read(width, height) of Minecraft Classic 0.0.3a, line by line. rd-161348 has the same code (PerlinNoiseFilter.read),
//so both generators use this one.
void noiseMapRead(int64_t seed, int32_t levels, int32_t width, int32_t height, int32_t* out) {
	JavaRandom random(seed);
	const int32_t fuzz = 16;
	std::vector<int32_t> tmp((size_t)width * (size_t)height);
	int32_t level = levels;
	int32_t result = width >> level;

	int32_t y;
	int32_t x;
	for(y = 0; y < height; y += result) {
		for(x = 0; x < width; x += result) {
			tmp[x + y * width] = (random.nextInt(256) - 128) * fuzz;
		}
	}

	for(result = width >> level; result > 1; result /= 2) {
		y = 256 * (result << level);
		x = result / 2;

		int32_t y1, x1, c, r, d, mu, ml;
		for(y1 = 0; y1 < height; y1 += result) {
			for(x1 = 0; x1 < width; x1 += result) {
				c = tmp[(x1 + 0) % width + (y1 + 0) % height * width];
				r = tmp[(x1 + result) % width + (y1 + 0) % height * width];
				d = tmp[(x1 + 0) % width + (y1 + result) % height * width];
				mu = tmp[(x1 + result) % width + (y1 + result) % height * width];
				ml = (c + d + r + mu) / 4 + random.nextInt(y * 2) - y;
				tmp[x1 + x + (y1 + x) * width] = ml;
			}
		}

		for(y1 = 0; y1 < height; y1 += result) {
			for(x1 = 0; x1 < width; x1 += result) {
				c = tmp[x1 + y1 * width];
				r = tmp[(x1 + result) % width + y1 * width];
				d = tmp[x1 + (y1 + result) % width * width];
				mu = tmp[((x1 + x) & (width - 1)) + ((y1 + x - result) & (height - 1)) * width];
				ml = tmp[((x1 + x - result) & (width - 1)) + ((y1 + x) & (height - 1)) * width];
				int32_t m = tmp[(x1 + x) % width + (y1 + x) % height * width];
				int32_t u = (c + r + m + mu) / 4 + random.nextInt(y * 2) - y;
				int32_t l = (c + d + m + ml) / 4 + random.nextInt(y * 2) - y;
				tmp[x1 + x + y1 * width] = u;
				tmp[x1 + (y1 + x) * width] = l;
			}
		}
	}

	for(y = 0; y < height; ++y) {
		for(x = 0; x < width; ++x) {
			out[x + y * width] = tmp[x % width + y % height * width] / 512 + 128;
		}
	}
}
