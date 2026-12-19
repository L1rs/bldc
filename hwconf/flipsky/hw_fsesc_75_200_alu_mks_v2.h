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

#ifndef HW_FSESC_75_200_ALU_MKS_V2_H_
#define HW_FSESC_75_200_ALU_MKS_V2_H_

/*
 * Makerbase MKSESC 75200 V2 running the FSESC_75_200_ALU profile, with
 * corrected current measurement. HW_NAME is the same as for the base profile.
 *
 * The values below were fitted on one unit at foc_f_zv = 30 kHz against a
 * battery BMS. Check them on your own controller before relying on them.
 *
 * I ran this target on my controller (14S, built with GCC 14.2.1). Displayed
 * battery current divided by BMS current:
 *    9000 ERPM, 37 A             1.01
 *   12000 ERPM, 48 A             1.00 - 1.02
 *   full throttle, 56 - 82 A     0.98 - 0.99 (foc_overmod_factor 1.0)
 *   full throttle, 59 - 87 A     0.98 - 1.00 (foc_overmod_factor 1.1)
 */

// Current scale, 0.905 relative to the base profile
#define CURRENT_SHUNT_RES				(0.0005 / 3.0 / 0.905)

// Settling of the low side current amplifiers, see foc_low_side_comp.h
#define HW_LOW_SIDE_SETTLE_TAU_US		2.5f
#define HW_LOW_SIDE_SETTLE_DELAY_US		0.5f

#include "hw_fsesc_75_200_alu.h"

#endif /* HW_FSESC_75_200_ALU_MKS_V2_H_ */
