#include "../ProjectileCollision.h"

#include <cassert>
#include <cmath>

int main()
{
	using ProjectileCollision::FirstHitFraction;
	const auto fastHit = FirstHitFraction({0.0f, 0.0f}, {10.0f, 0.0f},
		{5.0f, 0.0f}, {5.0f, 0.0f}, 0.7f);
	assert(fastHit && std::abs(*fastHit - 0.43f) < 0.001f);

	const auto movingHit = FirstHitFraction({0.0f, 0.0f}, {10.0f, 0.0f},
		{5.0f, 3.0f}, {5.0f, -3.0f}, 0.7f);
	assert(movingHit && *movingHit > 0.0f && *movingHit < 1.0f);
	assert(!FirstHitFraction({0.0f, 0.0f}, {10.0f, 0.0f},
		{5.0f, 3.0f}, {5.0f, 3.0f}, 0.7f));
	assert(FirstHitFraction({0.0f, 0.0f}, {1.0f, 0.0f},
		{0.2f, 0.0f}, {0.2f, 0.0f}, 0.7f) == 0.0f);
}
