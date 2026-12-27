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

#include <gtest/gtest.h>
#include <string>
#include "../plugins/alsa/alsaformat.h"

static std::string
formats_to_try (int bps, int is_float, int is_dop = 0) {
    alsa_sample_format_t formats[ALSA_MAX_SAMPLE_FORMATS];
    int count = alsa_sample_formats_to_try (bps, is_float, is_dop, formats);
    std::string res;
    for (int i = 0; i < count; i++) {
        res += (i ? " " : "") + std::to_string (formats[i].bps) + (formats[i].is_float ? "f" : "");
    }
    return res;
}

TEST(AlsaFormatTests, formatsToTry_32bit_otherFormatWith32BitsThenHighestBelow) {
    EXPECT_EQ (formats_to_try (32, 1), "32f 32 24 16 8");
    EXPECT_EQ (formats_to_try (32, 0), "32 32f 24 16 8");
}

TEST(AlsaFormatTests, formatsToTry_fewerBits_moreBitsBeforeFewer) {
    EXPECT_EQ (formats_to_try (24, 0), "24 32 32f 16 8");
    EXPECT_EQ (formats_to_try (16, 0), "16 24 32 32f 8");
    EXPECT_EQ (formats_to_try (8, 0), "8 16 24 32 32f");
}

TEST(AlsaFormatTests, formatsToTry_dop_onlyIntegersOfAtLeast24Bits) {
    EXPECT_EQ (formats_to_try (24, 0, 1), "24 32");
    EXPECT_EQ (formats_to_try (32, 0, 1), "32 24");
}

TEST(AlsaFormatTests, formatsToTry_unknownNumberOfBits_onlyKnownFormats) {
    EXPECT_EQ (formats_to_try (20, 0), "24 32 32f 16 8");
}
