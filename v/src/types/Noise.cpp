#include "types/Noise.hpp"

namespace V {
	glm::vec2 Mod289(glm::vec2 x) {
		return x - glm::floor(x * (1.0f / 289.0f)) * 289.0f;
	}

	glm::vec3 Mod289(glm::vec3 x) {
		return x - glm::floor(x * (1.0f / 289.0f)) * 289.0f;
	}

	glm::vec4 Mod289(glm::vec4 x) {
		return x - glm::floor(x * (1.0f / 289.0f)) * 289.0f;
	}

	glm::vec3 Permute(glm::vec3 x, uint seed) {
		const glm::vec3 seed3 = glm::vec3(seed);
		return Mod289(((x * 34.0f) + seed3) * x);
	}

	glm::vec4 Permute(glm::vec4 x, uint seed) {
		const glm::vec4 seed4 = glm::vec4(seed);
		return Mod289(((x * 34.0f) + seed4) * x);
	}

	glm::vec4 TaylorInvSqrt(glm::vec4 r) {
		return 1.79284291400159f - 0.85373472095314f * r;
	}

	float Hash(uint seed, glm::vec2 p) {
		glm::vec3 p3 = glm::fract(glm::vec3(p, seed) * glm::vec3(0.1031f, 0.11369f, 0.13782f));
		const glm::vec3 p3yzx = glm::vec3(p3.y, p3.z, p3.x);
		p3 += glm::dot(p3, p3yzx + 19.19f);
		return glm::fract((p3.x + p3.y) * p3.z);
	}

	float Hash(uint seed, glm::vec3 p) {
		glm::vec3 seedOffset = glm::vec3(
			seed * 0.1031f,
			seed * 0.11369f,
			seed * 0.13787f
		);
		p += seedOffset;

		return glm::fract(glm::sin(glm::dot(p, glm::vec3(127.1f, 311.7f, 74.7f))) * 43758.5453f);
	}
	
	glm::vec3 RandomPoint(uint seed, glm::vec3 cell, glm::vec3 jitter) {
		const glm::vec3 y = glm::vec3(31.34f);
		const glm::vec3 z = glm::vec3(91.17f);
		
		return cell + glm::vec3(
			Hash(seed, cell),
			Hash(seed, cell + y),
			Hash(seed, cell + z)
		) * jitter;
	}

	float Noise::Simplex1D(const float x) {
		const float i = glm::floor(x);
		const float x0 = x - i;
		const float x1 = x0 - 1.0f;

		const glm::vec2 lane = glm::vec2(i, 0.0f);
		const float g0 = Hash(seed, lane) * 2.0f - 1.0f;
		const float g1 = Hash(seed, lane + glm::vec2(1.0f, 0.0f)) * 2.0f - 1.0f;

		float m0 = glm::max(0.5f - x0 * x0, 0.0f);
		float m1 = glm::max(0.5f - x1 * x1, 0.0f);

		m0 *= m0 * m0;
		m1 *= m1 * m1;

		return 100.0f * (m0 * g0 * x0 + m1 * g1 * x1);
	}

	float Noise::Simplex2D(const glm::vec2& pos) {
		const glm::vec4 C = glm::vec4(
			0.211324865405187f,	    // (3.0-sqrt(3.0))/6.0
			0.366025403784439f,		// 0.5*(sqrt(3.0)-1.0)
			-0.577350269189626f,	// -1.0 + 2.0 * C.x
			0.024390243902439f      // 1.0 / 41.0
		);

		// First corner
		const glm::vec2 Cxx = glm::vec2(C.x, C.x);
		const glm::vec2 Cyy = glm::vec2(C.y, C.y);
		glm::vec2 i = glm::floor(pos + glm::dot(pos, Cyy));
		glm::vec2 x0 = pos - i + glm::dot(i, Cxx);

		// Other corners
		const glm::vec4 x0xyxy = glm::vec4(x0.x, x0.y, x0.x, x0.y);
		const glm::vec4 Cxxzz = glm::vec4(C.x, C.x, C.z, C.z);
		glm::vec2 i1 = glm::vec2(glm::step(x0.y, x0.x), 1.0f - glm::step(x0.y, x0.x));
		glm::vec4 x12 = x0xyxy + Cxxzz;
		x12.x -= i1.x;
		x12.y -= i1.y;

		// Permutations
		i = Mod289(i);
		glm::vec3 p = Permute(Permute(
			i.y + glm::vec3(0.0f, i1.y, 1.0f), seed) +
			i.x + glm::vec3(0.0f, i1.x, 1.0f), seed);

		const glm::vec2 x12xy = glm::vec2(x12.x, x12.y);
		const glm::vec2 x12zw = glm::vec2(x12.z, x12.w);
		glm::vec3 m = glm::max(0.5f - glm::vec3(glm::dot(x0,x0), glm::dot(x12xy,x12xy), glm::dot(x12zw,x12zw)), 0.0f);
		m = m * m;
		m = m * m;

		// Gradients: 41 points uniformly over a line, mapped onto a diamond.
		// The ring size 17*17 = 289 is close to a multiple of 41 (41*7 = 287)

		const glm::vec3 Cwww = glm::vec3(C.w, C.w, C.w);
		glm::vec3 x = 2.0f * glm::fract(p * Cwww) - 1.0f;
		glm::vec3 h = glm::abs(x) - 0.5f;
		glm::vec3 ox = glm::floor(x + 0.5f);
		glm::vec3 a0 = x - ox;

		// Normalise gradients implicitly by scaling m
		// Approximation of: m *= inversesqrt( a0*a0 + h*h );
		m *= 1.79284291400159f - 0.85373472095314f * ( a0*a0 + h*h );

		// Compute final noise value at P
		glm::vec3 g;
		g.x = a0.x * x0.x + h.x * x0.y;
		g.y = a0.y * x12.x + h.y * x12.y;
		g.z = a0.z * x12.z + h.z * x12.w;
		return 130.0f * glm::dot(m, g);
	}

	float Noise::Simplex3D(const glm::vec3& pos) {
		const glm::vec2 C = glm::vec2(1.0f / 6.0f, 1.0f / 3.0f);
		const glm::vec3 Cxxx = glm::vec3(C.x);
		const glm::vec3 Cyyy = glm::vec3(C.y);

		// First corner
		glm::vec3 i = glm::floor(pos + glm::dot(pos, Cyyy));
		glm::vec3 x0 = pos - i + glm::dot(i, Cxxx);

		// Other corners
		const glm::vec3 x0yzx = glm::vec3(x0.y, x0.z, x0.x);
		glm::vec3 g = glm::step(x0yzx, x0);
		glm::vec3 l = 1.0f - g;

		const glm::vec3 lzxy = glm::vec3(l.z, l.x, l.y);
		glm::vec3 i1 = glm::min(g, lzxy);
		glm::vec3 i2 = glm::max(g, lzxy);

		glm::vec3 x1 = x0 - i1 + Cxxx;
		glm::vec3 x2 = x0 - i2 + Cyyy;
		glm::vec3 x3 = x0 - 0.5f;

		// Permutations
		i = Mod289(i);
		glm::vec4 p = Permute(Permute(Permute(
			i.z + glm::vec4(0.0f, i1.z, i2.z, 1.0f), seed) +
			i.y + glm::vec4(0.0f, i1.y, i2.y, 1.0f), seed) +
			i.x + glm::vec4(0.0f, i1.x, i2.x, 1.0f), seed);

		// Gradients: 7x7 points over a square, mapped onto an octahedron.
		// The ring size 17*17 = 289 is close to a multiple of 49 (49*6 = 294)
		glm::vec4 j = p - 49.0f * glm::floor(p / 49.0f);

		glm::vec4 x_ = glm::floor(j / 7.0f);
		glm::vec4 y_ = glm::floor(j - 7.0f * x_);

		glm::vec4 x = (x_ * 2.0f + 0.5f) / 7.0f - 1.0f;
		glm::vec4 y = (y_ * 2.0f + 0.5f) / 7.0f - 1.0f;

		glm::vec4 h = 1.0f - glm::abs(x) - glm::abs(y);

		const glm::vec2 xxy = glm::vec2(x.x, x.y);
		const glm::vec2 xzw = glm::vec2(x.z, x.w);
		const glm::vec2 yxy = glm::vec2(y.x, y.y);
		const glm::vec2 yzw = glm::vec2(y.z, y.w);
		glm::vec4 b0 = glm::vec4(xxy, yxy);
		glm::vec4 b1 = glm::vec4(xzw, yzw);

		glm::vec4 s0 = glm::floor(b0) * 2.0f + 1.0f;
		glm::vec4 s1 = glm::floor(b1) * 2.0f + 1.0f;
		glm::vec4 sh = -glm::step(h, glm::vec4(0.0f));

		const glm::vec4 b0xzyw = glm::vec4(b0.x, b0.z, b0.y, b0.w);
		const glm::vec4 b1xzyw = glm::vec4(b1.x, b1.z, b1.y, b1.w);
		const glm::vec4 s0xzyw = glm::vec4(s0.x, s0.z, s0.y, s0.w);
		const glm::vec4 s1xzyw = glm::vec4(s1.x, s1.z, s1.y, s1.w);
		const glm::vec4 shxxyy = glm::vec4(sh.x, sh.x, sh.y, sh.y);
		const glm::vec4 shzzww = glm::vec4(sh.z, sh.z, sh.w, sh.w);
		glm::vec4 a0 = b0xzyw + s0xzyw * shxxyy;
		glm::vec4 a1 = b1xzyw + s1xzyw * shzzww;

		glm::vec3 g0 = glm::vec3(a0.x, a0.y, h.x);
		glm::vec3 g1 = glm::vec3(a0.z, a0.w, h.y);
		glm::vec3 g2 = glm::vec3(a1.x, a1.y, h.z);
		glm::vec3 g3 = glm::vec3(a1.z, a1.w, h.w);

		// Normalise gradients
		glm::vec4 norm = TaylorInvSqrt(glm::vec4(glm::dot(g0, g0), glm::dot(g1, g1), glm::dot(g2, g2), glm::dot(g3, g3)));
		g0 *= norm.x;
		g1 *= norm.y;
		g2 *= norm.z;
		g3 *= norm.w;

		// Mix final noise value
		glm::vec4 m = glm::max(0.6f - glm::vec4(glm::dot(x0, x0), glm::dot(x1, x1), glm::dot(x2, x2), glm::dot(x3, x3)), 0.0f);
		m = m * m;
		m = m * m;

		glm::vec4 px = glm::vec4(glm::dot(x0, g0), glm::dot(x1, g1), glm::dot(x2, g2), glm::dot(x3, g3));
		return 42.0f * glm::dot(m, px);
	}

	float Noise::WorleyVoronoi(const glm::vec2& p) {
		glm::vec2 cell = glm::floor(p);
		glm::vec2 fractional = p - cell;
		float minDist = 99999;

		// Offsets are just random numbers could be anything aslong as not too small or too large
		const glm::vec2 neighbourOffset = glm::vec2(19.19f, 6.77f);
		for (int x = -1; x <= 1; ++x) {
			for (int y = -1; y <= 1; ++y) {
				glm::vec2 neighbour = cell + glm::vec2(x,y);
				glm::vec2 pos = neighbour + glm::vec2(Hash(seed, neighbour), Hash(seed, neighbour + neighbourOffset));
				float d = glm::distance(fractional, pos - cell);
				minDist = glm::min(minDist, d);
			}
		}

		return minDist;
	}

	float Noise::WorleyVoronoi(const glm::vec3& p) {
		glm::vec3 cell = glm::floor(p);
		float minDist = 99999;

		for (int x = -1; x <= 1; ++x) {
			for (int y = -1; y <= 1; ++y) {
				for (int z = -1; z <= 1; ++z) {
					glm::vec3 neighbour = cell + glm::vec3(x,y,z);
					glm::vec3 feature = RandomPoint(seed, neighbour, glm::vec3(1.0f));
					float d = glm::distance(p, feature);
					minDist = glm::min(minDist, d);
				}
			}
		}

		return minDist;
	}

	float Noise::CellValueVoronoi(const glm::vec2& p) {
		// Offsets are just random numbers could be anything aslong as not too small or too large
		const glm::vec2 neighbourOffset = glm::vec2(19.19f, 6.77f);
		
		glm::vec2 cell = glm::floor(p);
		glm::vec2 fractional = p - cell;

		glm::vec2 nearestCell = cell;
		float minDist = 99999;

		for (int x = -1; x <= 1; ++x) {
			for (int y = -1; y <= 1; ++y) {
				glm::vec2 neighbour = cell + glm::vec2(x,y);
				glm::vec2 pos = neighbour + glm::vec2(Hash(seed, neighbour), Hash(seed, neighbour + neighbourOffset));
				float d = glm::distance(fractional, pos - cell);
				
				// Could just use an if but since its likely that I would need to do convert this to a GPU version
				// at some point this saves me having to figure that out
				float select = (float)(d < minDist);
				
				minDist = glm::min(minDist, d);
				nearestCell = glm::mix(nearestCell, neighbour, select);
			}
		}

		const uint goldenRatio = 0x9e3779b1u;
		return Hash(seed ^ goldenRatio, nearestCell);
	}

	float Noise::CellValueVoronoi(const glm::vec3& p) {
		glm::vec3 cell = glm::floor(p);
		glm::vec3 nearestCell = cell;
		float minDist = 99999;

		for (int x = -1; x <= 1; ++x) {
			for (int y = -1; y <= 1; ++y) {
				for (int z = -1; z <= 1; ++z) {
					glm::vec3 neighbour = cell + glm::vec3(x,y,z);
					glm::vec3 feature = RandomPoint(seed, neighbour, glm::vec3(1.0f));
					float d = glm::distance(p, feature);
					
					// Could just use an if but since its likely that I would need to do convert this to a GPU version
					// at some point this saves me having to figure that out
					float select = (float)(d < minDist);

					minDist = glm::min(minDist, d);
					nearestCell = glm::mix(nearestCell, neighbour, select);
				}
			}
		}

		const uint goldenRatio = 0x9e3779b1u;
		return Hash(seed ^ goldenRatio, nearestCell);;
	}

	float Noise::SampleSimplex(const glm::vec2& p) {
		float total = 0.0f;
		float frequency = 1.0f;
		float amplitude = 1.0f;
		float maxValue = 0.0f;
		
		glm::vec2 scaledPoint = p * scale;
		for (uint i = 0; i < octaves; ++i) {
			total += Simplex2D(scaledPoint * frequency) * amplitude;
			maxValue += amplitude;
			amplitude *= persistence;
			frequency *= lacunarity;
		}

		return total / maxValue;
	}

	float Noise::SampleSimplex(const glm::vec3& p) {
		float total = 0.0f;
		float frequency = 1.0f;
		float amplitude = 1.0f;
		float maxValue = 0.0f;
		
		glm::vec3 scaledPoint = p * scale;
		for (uint i = 0; i < octaves; ++i) {
			total += Simplex3D(scaledPoint * frequency) * amplitude;
			maxValue += amplitude;
			amplitude *= persistence;
			frequency *= lacunarity;
		}

		return total / maxValue;
	}

	float Noise::SampleWarpedSimplex(const glm::vec2& p, const float warpStrength) {
		glm::vec2 warp = glm::vec2(
			Simplex2D(p + glm::vec2(7.11f, 17.5f)),
			Simplex2D(p + glm::vec2(3.19f, 11.29f))
		);

		return SampleSimplex(p + warp * warpStrength);
	}

	float Noise::SampleWarpedSimplex(const glm::vec3& p, const float warpStrength) {
		glm::vec3 warp = glm::vec3(
			Simplex3D(p + glm::vec3(7.11f, 17.5f, 3.19f)),
			Simplex3D(p + glm::vec3(13.11f, 3.17f, 11.67f)),
			Simplex3D(p + glm::vec3(5.7f, 2.13f, 13.19f))
		);

		return SampleSimplex(p + warp * warpStrength);
	}
}