#include "../Health.h"
#include <cassert>
#include <limits>

int main()
{
	Health health;
	health.Reset(50.0f);
	assert(health.Current() == 50.0f && health.Maximum() == 50.0f);
	assert(health.ApplyDamage(10.0f) == 10.0f && health.Current() == 40.0f && !health.IsEmpty());
	assert(health.ApplyDamage(12.0f) == 12.0f && health.Current() == 28.0f);
	assert(health.ApplyDamage(20.0f) == 20.0f && health.Current() == 8.0f);
	assert(health.ApplyDamage(-10.0f) == 0.0f && health.Current() == 8.0f);
	assert(health.ApplyDamage(std::numeric_limits<float>::quiet_NaN()) == 0.0f);
	assert(health.ApplyDamage(35.0f) == 8.0f && health.Current() == 0.0f && health.IsEmpty());
	assert(health.ApplyDamage(10.0f) == 0.0f);
	health.Reset(100.0f);
	assert(health.Current() == 100.0f && !health.IsEmpty());
	health.Reset(-1.0f);
	assert(health.Maximum() == 1.0f);
}
