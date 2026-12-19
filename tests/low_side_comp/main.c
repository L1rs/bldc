// Applies the measurement model to known phase currents and checks that
// foc_low_side_comp recovers them.

#include <math.h>
#include <stdio.h>

#include "foc_low_side_comp.h"

#define TAU		2.5f
#define DELAY	0.5f
#define HALF_T	33.333f // 30 kHz center aligned, us
#define AMPS	80.0f
#define OFFSET	6.0f

int main(void) {
	const float step = 2.0943951f;
	float worst = 0.0f;

	for (int mod = 10; mod <= 95; mod += 5) {
		for (int k = 0; k < 3600; k++) {
			const float ang = (float)k * 1.7453293e-3f;
			float i[3], v[3], low[3], y[3], vmax = -1.0f, vmin = 1.0f;

			for (int j = 0; j < 3; j++) {
				i[j] = AMPS * cosf(ang - (float)j * step);
				v[j] = (float)mod * 0.01f / sqrtf(3.0f) * cosf(ang + 0.1f - (float)j * step);
				vmax = fmaxf(vmax, v[j]);
				vmin = fminf(vmin, v[j]);
			}

			for (int j = 0; j < 3; j++) {
				low[j] = (0.5f - v[j] + (vmax + vmin) / 2.0f) * HALF_T;
				y[j] = i[j] * (1.0f - expf(-fmaxf(low[j] - DELAY, 0.0f) / TAU)) + OFFSET;
			}

			foc_low_side_comp(&y[0], &y[1], &y[2], low[0], low[1], low[2], TAU, DELAY);

			for (int j = 0; j < 3; j++) {
				worst = fmaxf(worst, fabsf(y[j] - i[j]));
			}
		}
	}

	// A pure offset must vanish, also for a closed or negative window
	float a = OFFSET, b = OFFSET, c = OFFSET;
	foc_low_side_comp(&a, &b, &c, 0.0f, 30.0f, -20.0f, TAU, DELAY);
	const float rest = fabsf(a) + fabsf(b) + fabsf(c);

	printf("Worst error: %.2f A of %.0f A, offset residual: %.4f A\n",
			(double)worst, (double)AMPS, (double)rest);

	const int ok = worst < 1.0f && rest < 0.01f;
	printf("%s\n", ok ? "PASSED" : "FAILED");
	return ok ? 0 : 1;
}
