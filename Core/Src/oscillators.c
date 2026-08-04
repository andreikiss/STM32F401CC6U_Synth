#include "oscillators.h"
#define SINE_LUT_SIZE 1024
float sine_lut[SINE_LUT_SIZE];
bool lut_initialized = false;


Oscillator_t 		op1;
//Oscillator_t 		vibr_lfo;  //with polyphone these are global
//Oscillator_t 		pwm_lfo;//with polyphone these are global

//Oscillator_t 		filt_lfo;   //with polyphone these are global


float pwm=0;
// Initialize the LUT once at startup
void init_sine_lut(void) {
    for (int i = 0; i < SINE_LUT_SIZE; i++) {
        sine_lut[i] = sinf((i / (float)SINE_LUT_SIZE) * _2PI);
    }
    lut_initialized = true;
}
// Fast sine lookup function
float fast_sin(float phase) {
    if (!lut_initialized) init_sine_lut();

    // --- FIX: Use while loops to handle values like -2.5 or 3.7 ---
    while (phase >= 1.0f) phase -= 1.0f;
    while (phase < 0.0f)  phase += 1.0f;

    float idx = phase * (SINE_LUT_SIZE - 1);
    int i = (int)idx;

    // Double safety: clamp index to array bounds
    if (i < 0) i = 0;
    if (i >= SINE_LUT_SIZE - 1) i = SINE_LUT_SIZE - 2;

    float frac = idx - i;
    return sine_lut[i] + frac * (sine_lut[i + 1] - sine_lut[i]);
}
void osc_init(Oscillator_t * op, float_t amp, float_t freq)
{
    op->amp = amp;
    op->freq = freq;
    op->phase = 0;
    op->modPhase = 0;
    op->timbre = 0;
    op->color = 0;
    op->out = 0;
}
float_t BasicTriangle(Oscillator_t * op) // Naive Triangle
{
	while (op->phase < 0) // keep phase in [0, 2pi]
		op->phase += _2PI;
	while (op->phase >= _2PI)
		op->phase -= _2PI;

	if (op->phase < _PI) op->out = op->amp * (-2/_PI * op->phase + 1);
	else op->out =  op->amp * (2/_PI * op->phase - 3);

	op->phase += _2PI * Ts * op->freq; // increment phase
	return op->out;
}
float_t FLTR_Triangle_LFO(Oscillator_t * op) // Naive Triangle
{
	while (op->phase < 0) // keep phase in [0, 2pi]
		op->phase += _2PI;
	while (op->phase >= _2PI)
		op->phase -= _2PI;

	if (op->phase < _PI) op->out = op->amp * (-1/_PI * op->phase + 1);
	else op->out =  op->amp * (1/_PI * op->phase - 1);

	op->phase += _2PI * Ts * op->freq; // increment phase
	return op->out;
}
// Simple Wave-folder for the "Color" macro
float wave_fold(float x, float amount) {
    if (amount <= 0.0f) return x;

    float limit = 1.0f - (amount * 0.8f);
    if (limit < 0.01f) limit = 0.01f; // Prevent division by zero/infinite loops

    // Fast, loop-free floating-point folding using triangular calculation
    float inv_limit = 1.0f / limit;
    float normalized = x * inv_limit;

    // Mirroring calculation mapping values symmetrically across bounds
    float folded = normalized - 4.0f * floorf(normalized * 0.25f + 0.5f);
    folded = 2.0f * fabsf(folded) - 1.0f;
    if (normalized < 0.0f) folded = -folded;

    return folded * limit;
}

float Braids_Process(Oscillator_t * op) {
    op->phase += op->freq * Ts;
    if (op->phase >= 1.0f) op->phase -= 1.0f;

    op->modPhase += (op->freq * 2.0f) * Ts;
    if (op->modPhase >= 1.0f) op->modPhase -= 1.0f;

    // --- OPTIMIZED: Using fast_sin instead of sinf ---
    float mod_signal = fast_sin(op->modPhase);
    float mod_index = op->timbre * 2.0f;

    float raw_out = fast_sin(op->phase + (mod_signal * mod_index));

    float folded_out = wave_fold(raw_out, op->color);
    float final_sig = (raw_out * (1.0f - op->color)) + (folded_out * op->color);

    op->out = final_sig * op->amp;
    return op->out;
}

void osc_set_timbre(uint8_t val) {
    global_timbre = val / 127.0f;
    for(int i = 0; i < MAX_VOICES; i++) {
        voices[i].osc.timbre = global_timbre;
    }
}

void osc_set_color(uint8_t val) {
    global_color = val / 127.0f;
    for(int i = 0; i < MAX_VOICES; i++) {
        voices[i].osc.color = global_color;
    }
}
