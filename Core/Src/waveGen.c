/* waveGen.c */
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

#include "waveGen.h"


/*--------------------------------------------------------------*/
extern float vol;
static float env;

static float f0;//base frequency

extern Oscillator_t 	op1 ;//our 1st oscillator!
extern Oscillator_t 	vibr_lfo;//LFO osc for vibrato
extern Oscillator_t 	pwm_lfo;

extern Oscillator_t 		filt_lfo;

extern uint8_t currNote;//from MIDI func in main.c
extern float bendFactor;//the Pitchbend variable

extern ADSR_t 			amp_EG;
extern ADSR_t 			filterEG;

extern uint8_t    osc_sel;//oscillator selection


extern DSPfilter 	vcf;
extern float		filterFreq;

/*===============================================================================================================*/

void Synth_Init(void)
{
    // 1. Initialize the fast sine lookup table
    init_sine_lut();

    // 2. Set up global volume and filter defaults
    vol = 1.0f;
    env = 0.0f;

    init_Filter();
    filterFreq = MIN_FREQ * powf(MAX_FREQ / MIN_FREQ, 1) / SAMPLERATE; // Open filter fully
    FilterRes_set(90);  // Default resonance
    RelFltrEG_set(0);   // Start with no release on the filter

    // 3. Initialize global LFO structures
    osc_init(&vibr_lfo, 0.0f, VIBRATO_FREQ);

    pwm_lfo.amp = 0.8f;
    pwm_lfo.freq = 0.3f;

    // (Initialize filt_lfo if needed, e.g., osc_init(&filt_lfo, 0.0f, 1.0f);)

    // 4. Initialize every voice slot cleanly
    for (int i = 0; i < MAX_VOICES; i++) {
        voices[i].note = 0;
        voices[i].velocity = 0.0f;

        // Initialize independent oscillator per voice slot
        // Scaling amplitude to 1.0f since master 'vol' handles the main level
        osc_init(&voices[i].osc, 1.0f, 0.0f);
        voices[i].osc.timbre = global_timbre;
        voices[i].osc.color = global_color;

        // Initialize independent envelopes per voice slot
        ADSR_init(&voices[i].amp_EG);
        ADSR_init(&voices[i].filterEG);

        // Force them into the DONE state so the mixer sees them as free
        voices[i].amp_EG.state_ = DONE;
        voices[i].filterEG.state_ = DONE;
    }
}

/*-------------THIS IS WHERE THE MAGIC HAPPENS!!!-------------------
----(this function will create the samples for the DMA buffer)----*/

void make_sound(uint16_t *buf, uint16_t length) {
    uint16_t pos;
    uint16_t *outp = buf;

    // Pre-calculate global pitch modulation variables to save clock cycles
    // (LFO values are updated elsewhere per sample or per block)
    float vibrato_mod = 1.0f + vibr_lfo.out;

    for (pos = 0; pos < length; pos++) {
        float mixed_sample = 0.0f;
        float total_filter_eg = 0.0f;

        // Iterate through all 4 active voice architectures
        for (int i = 0; i < MAX_VOICES; i++) {
            if (voices[i].note != 0) {

                // 1. Process local volume envelope sample for this voice
                float voice_env = ADSR_computeSample(&voices[i].amp_EG);

                // 2. Accumulate filter envelope data from this voice
                total_filter_eg += ADSR_computeSample(&voices[i].filterEG);

                // 3. Voice Management: If volume envelope hits IDLE state, release the note slot
                if (voices[i].amp_EG.state_ == DONE) {
                    voices[i].note = 0;
                    continue;
                }

                // 4. Update the frequency of this unique voice (incorporating pitch bend & vibrato)
                voices[i].osc.freq = voices[i].base_frequency * bendFactor * vibrato_mod;


                // 5. Run the dedicated Braids macro generator for this specific voice
                float voice_raw = Braids_Process(&voices[i].osc);

                // 6. Scale voice output by its volume envelope and expression velocity
                mixed_sample += voice_raw * voice_env * voices[i].velocity;
            }
        }

        // Apply global volume scaling and mix normalization to prevent headroom clipping
        //mixed_sample = mixed_sample * vol;
        mixed_sample = (mixed_sample / (float)MAX_VOICES) * vol;

        // --- OPTIMIZATION: Update global master filter every 16 samples ---
        if (pos % 16 == 0) {
            // Divide accumulated filter envelopes by active or max voices for stable scaling
            float avg_filter_eg = total_filter_eg / (float)MAX_VOICES;

            float filter_target = (filterFreq * (1.0f + filt_lfo.out)) * (avg_filter_eg * 22.0f);
            if (filter_target < 0.01f) filter_target = 0.01f; // Safety floor
            SetFilterValue(filter_target);
        }

        // 7. Apply Master Filter processing to the summed voice signal
        if (vcf.type) {
            mixed_sample = calcFilterSample(mixed_sample);
        }

        // 8. Dynamic Hard Limiting Protection Stage
        if (mixed_sample > 1.0f)  mixed_sample = 1.0f;
        if (mixed_sample < -1.0f) mixed_sample = -1.0f;

        // 9. Write to your Left and Right 16-bit DMA channels
        *outp++ = (uint16_t)((int16_t)(32767.0f * mixed_sample)); // Left
        *outp++ = (uint16_t)((int16_t)(32767.0f * mixed_sample)); // Right
    }
}
