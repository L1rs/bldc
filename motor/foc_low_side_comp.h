/*
	Copyright 2026 L1rs

	This file is part of the VESC firmware.

	The VESC firmware is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    The VESC firmware is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program.  If not, see <http://www.gnu.org/licenses/>.
    */

#ifndef FOC_LOW_SIDE_COMP_H_
#define FOC_LOW_SIDE_COMP_H_

/*
 * Low side shunt compensation for slow current amplifiers.
 *
 * After the low side FET takes over the current, the amplifier output needs
 * some time to settle. Near full modulation the low side window of the highest
 * phase is shorter than that time, so this phase reads too low. On top of that
 * all three amplifiers can share a common offset under load.
 *
 * Model for each phase:
 *   y = i * (1 - exp(-(w - delay) / tau)) + d
 * where w is the time between low side turn-on and the ADC hold (center of V0),
 * d is the common offset, and i0 + i1 + i2 = 0.
 *
 * With q = 1 / (1 - exp(-(w - delay) / tau)) this gives:
 *   d = sum(y * q) / sum(q),  i = (y - d) * q
 *
 * When the window of a phase gets too short its reading only contributes to d,
 * and its current follows from the other two phases without a hard switchover.
 */

// low_us: Time between low side turn-on and center of V0 in microseconds
static inline float foc_low_side_comp_gain(float low_us, float tau_us, float delay_us) {
	float z = (low_us - delay_us) / tau_us;

	// Window too short for a usable reading. Written so that NaN ends up here too.
	if (!(z > 0.05f)) {
		z = 0.05f;
	}

	// exp(z) - 1
	const float p = z * (1.0f + z * (1.0f / 2.0f + z * (1.0f / 6.0f +
			z * (1.0f / 24.0f + z * (1.0f / 120.0f)))));

	return 1.0f + 1.0f / p;
}

static inline void foc_low_side_comp(float *i0, float *i1, float *i2,
		float low0_us, float low1_us, float low2_us, float tau_us, float delay_us) {
	const float q0 = foc_low_side_comp_gain(low0_us, tau_us, delay_us);
	const float q1 = foc_low_side_comp_gain(low1_us, tau_us, delay_us);
	const float q2 = foc_low_side_comp_gain(low2_us, tau_us, delay_us);
	const float d = (*i0 * q0 + *i1 * q1 + *i2 * q2) / (q0 + q1 + q2);

	*i0 = (*i0 - d) * q0;
	*i1 = (*i1 - d) * q1;
	*i2 = (*i2 - d) * q2;
}

#endif /* FOC_LOW_SIDE_COMP_H_ */
