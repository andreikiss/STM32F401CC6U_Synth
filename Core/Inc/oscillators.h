/* oscillators.h */
/*
* This program is free software; you can redistribute it and/or modify
* it under the terms of the GNU General Public License as published by
* the Free Software Foundation; either version 2 of the License, or
* (at your option) any later version.
*
* This program is distributed in the hope that it will be useful,
* but WITHOUT ANY WARRANTY; without even the implied warranty of
* MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
* GNU General Public License for more details.
*
* You should have received a copy of the GNU General Public License
* along with this program; If not, see <http://www.gnu.org/licenses/>.
*/

#ifndef INC_OSCILLATORS_H_
#define INC_OSCILLATORS_H_
#include <math.h>
#include <stdint.h>
#include <stdbool.h>
#include "CONSTANTS.h"
#include "math_tools.h"

/*-------------------------------------------------------*/
enum timbre { BASIC_SAW = 0, BASIC_SQR, BASIC_TRIANG, BASIC_SINE, MORPHSAW, PULSE, LAST_SOUND };

/*----------------------------------------------------------------------------*/

typedef struct
{
    float amp;
    float freq;
    float phase;     // Normalized 0.0 to 1.0
    float modPhase;  // Phase for the internal modulator
    float timbre;    // MACRO: 0.0 (Pure) -> 1.0 (Complex/FM)
    float color;     // MACRO: 0.0 (Smooth) -> 1.0 (Folded/Harsher)
    float out;
} Oscillator_t;

/* Exported Functions */
void osc_init(Oscillator_t * op, float_t amp, float_t freq);
float Braids_Process(Oscillator_t * op);
void osc_set_timbre(Oscillator_t * op, uint8_t val);
void osc_set_color(Oscillator_t * op, uint8_t val);
float_t BasicTriangle(Oscillator_t * op);
float_t FLTR_Triangle_LFO(Oscillator_t * op);
void init_sine_lut(); // <--- ADD THIS LINE




#endif /* INC_OSCILLATORS_H_ */
