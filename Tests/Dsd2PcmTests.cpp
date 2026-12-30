/*
    DeaDBeeF -- the music player
    Copyright (C) 2009-2026 Oleksiy Yakovenko and other contributors

    This software is provided 'as-is', without any express or implied
    warranty.  In no event will the authors be held liable for any damages
    arising from the use of this software.

    Permission is granted to anyone to use this software for any purpose,
    including commercial applications, and to alter it and redistribute it
    freely, subject to the following restrictions:

    1. The origin of this software must not be misrepresented; you must not
     claim that you wrote the original software. If you use this software
     in a product, an acknowledgment in the product documentation would be
     appreciated but is not required.

    2. Altered source versions must be plainly marked as such, and must not be
     misrepresented as being the original software.

    3. This notice may not be removed or altered from any source distribution.
*/

#include "../plugins/ffmpeg/dsd2pcm.h"
#include <cmath>
#include <gtest/gtest.h>
#include <vector>

static const int bitRate = 2822400;
static const int sampleRate = bitRate / 8;

class Dsd2PcmTests : public ::testing::Test {
protected:
    void SetUp () override {
        dsd2pcm_init ();
        dsd2pcm_reset (&state);
    }

    // Returns a tone as DSD, made by a sigma-delta modulator of the second order
    static std::vector<uint8_t> tone (double frequency, double amplitude, int samples) {
        std::vector<uint8_t> res (samples);
        double sum1 = 0, sum2 = 0;
        for (int i = 0; i < samples * 8; i++) {
            const double output = sum2 >= 0 ? 1 : -1;
            sum1 += amplitude * sin (2 * M_PI * frequency * i / bitRate) - output;
            sum2 += sum1 - output;
            if (output > 0) {
                res[i / 8] |= 0x80 >> (i % 8);
            }
        }
        return res;
    }

    // Returns the amplitude of a frequency
    static double amplitude (const std::vector<float> &samples, double frequency) {
        double re = 0, im = 0;
        for (size_t i = 0; i < samples.size (); i++) {
            re += samples[i] * cos (2 * M_PI * frequency * i / sampleRate);
            im += samples[i] * sin (2 * M_PI * frequency * i / sampleRate);
        }
        return 2 * hypot (re, im) / samples.size ();
    }

    std::vector<float> convert (const std::vector<uint8_t> &data) {
        std::vector<float> res (data.size ());
        dsd2pcm_convert (&state, data.size (), data.data (), 1, res.data (), 1);
        return res;
    }

    dsd2pcm_t state;
};

TEST_F(Dsd2PcmTests, test_convert_tone_hasItsFrequencyAndAmplitude) {
    // a tenth of a second has a whole number of periods
    const auto samples = convert (tone (1000, 0.4, sampleRate / 10));
    EXPECT_NEAR(amplitude (samples, 1000), 0.4, 0.004);
    for (double other : { 100., 500., 2000., 3000., 5000., 10000., 18000. }) {
        EXPECT_LT(amplitude (samples, other), 0.001) << other << " Hz";
    }
}

TEST_F(Dsd2PcmTests, test_convert_silence_isSilent) {
    for (float sample : convert (std::vector<uint8_t> (1000, 0x69))) {
        ASSERT_NEAR(sample, 0, 0.001);
    }
}

TEST_F(Dsd2PcmTests, test_convert_inParts_isTheSameAsInOne) {
    const auto data = tone (440, 0.5, 5000);
    const auto expected = convert (data);

    dsd2pcm_reset (&state);
    std::vector<float> samples;
    for (size_t pos = 0, size = 1; pos < data.size (); pos += size, size = size * 2 + 1) {
        size = std::min (size, data.size () - pos);
        const auto part = convert (std::vector<uint8_t> (data.begin () + pos, data.begin () + pos + size));
        samples.insert (samples.end (), part.begin (), part.end ());
    }
    EXPECT_EQ(samples, expected);
}

TEST_F(Dsd2PcmTests, test_convert_interleavedChannels_areSeparate) {
    const auto left = tone (440, 0.4, 5000), right = tone (1000, 0.2, 5000);
    std::vector<uint8_t> data;
    for (size_t i = 0; i < left.size (); i++) {
        data.push_back (left[i]);
        data.push_back (right[i]);
    }
    std::vector<float> samples (data.size ());
    dsd2pcm_t states[2];
    for (int channel = 0; channel < 2; channel++) {
        dsd2pcm_reset (&states[channel]);
        dsd2pcm_convert (&states[channel], left.size (), data.data () + channel, 2, samples.data () + channel, 2);
    }

    const auto expectedLeft = convert (left);
    dsd2pcm_reset (&state);
    const auto expectedRight = convert (right);
    for (size_t i = 0; i < left.size (); i++) {
        ASSERT_EQ(samples[i * 2], expectedLeft[i]);
        ASSERT_EQ(samples[i * 2 + 1], expectedRight[i]);
    }
}
