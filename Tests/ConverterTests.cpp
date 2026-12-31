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

// The conversion with the converter plugin, which is compiled by converterplugin.c. The encoders are shell commands.

// (the headers of the player define macros "min" and "max", so they come last)
#include <algorithm>
#include <csignal>
#include <cstring>
#include <dirent.h>
#include <fstream>
#include <gtest/gtest.h>
#include <iterator>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>
#include "conf.h"
#include "logger.h"
#include "plugins.h"
#include <deadbeef/deadbeef.h>
#include "../plugins/converter/converter.h"
extern "C" {
#include "../shared/platformprocess.h"
}

extern "C" DB_plugin_t *
converter_load (DB_functions_t *api);

extern "C" int
converter_test_encoder_cmdline (const char *encoder, char *enc, size_t size, const char *input, const char *output);

extern "C" int
converter_win_format_command (const char *encoder, const char *escaped_in, const char *escaped_out, char *enc, size_t size);

extern DB_functions_t *deadbeef;

typedef std::vector<std::string> Strings;

// A decoder of silence, or of samples with the same value
static struct {
    int bps;
    int is_float;
    int frames;
    float value;
    int *abort_at_end; // set to 1 at the end of the file
} _source;

typedef struct {
    DB_fileinfo_t info;
    int position;
} test_fileinfo_t;

static DB_fileinfo_t *
_decoder_open (uint32_t hints) {
    return (DB_fileinfo_t *)calloc (1, sizeof (test_fileinfo_t));
}

static int
_decoder_init (DB_fileinfo_t *info, DB_playItem_t *it) {
    info->fmt.bps = _source.bps;
    info->fmt.is_float = _source.is_float;
    info->fmt.channels = 2;
    info->fmt.samplerate = 44100;
    info->fmt.channelmask = 3;
    return 0;
}

static void
_decoder_free (DB_fileinfo_t *info) {
    free (info);
}

static int
_decoder_read (DB_fileinfo_t *info, char *buffer, int size) {
    test_fileinfo_t *file = (test_fileinfo_t *)info;
    const int samplesize = info->fmt.channels * info->fmt.bps / 8;
    int frames = size / samplesize;
    if (frames > _source.frames - file->position) {
        frames = _source.frames - file->position;
        if (_source.abort_at_end) {
            *_source.abort_at_end = 1;
        }
    }
    memset (buffer, 0, frames * samplesize);
    if (_source.is_float) {
        for (int i = 0; i < frames * info->fmt.channels; i++) {
            ((float *)buffer)[i] = _source.value;
        }
    }
    file->position += frames;
    return frames * samplesize;
}

static DB_decoder_t _decoder;

static DB_plugin_t *
_plug_get_for_id (const char *id) {
    return &_decoder.plugin;
}

// Reading files: all reads after this number of bytes fail
static int64_t _readable_bytes;
static int _length_is_known;

static size_t
_failing_fread (void *ptr, size_t size, size_t nmemb, DB_FILE *stream) {
    const size_t bytes = std::min ((int64_t)(size * nmemb), _readable_bytes);
    _readable_bytes -= bytes;
    return bytes ? plug_get_api ()->fread (ptr, 1, bytes, stream) / size : 0;
}

static int64_t
_fgetlength (DB_FILE *stream) {
    return _length_is_known ? plug_get_api ()->fgetlength (stream) : -1;
}

// Writing tags: the text "tag" at the end of the file, and what the output file contained at that moment
static std::string _output_path;
static std::string _output_while_tagging;

static std::string
_read_file (const std::string &path) {
    std::ifstream file (path, std::ios::binary);
    if (!file) {
        return "(no file)";
    }
    return std::string (std::istreambuf_iterator<char> (file), std::istreambuf_iterator<char> ());
}

static int
_junk_rewrite_tags (DB_playItem_t *it, uint32_t flags, int id3v2_version, const char *id3v1_encoding) {
    _output_while_tagging = _read_file (_output_path);
    std::ofstream (plug_get_api ()->pl_find_meta (it, ":URI"), std::ios::binary | std::ios::app) << "tag";
    return 0;
}

// A DSP plugin which changes nothing, and has no output for less than 100 frames
static int
_dsp_process (ddb_dsp_context_t *ctx, float *samples, int frames, int maxframes, ddb_waveformat_t *fmt, float *ratio) {
    return frames < 100 ? 0 : frames;
}

class ConverterTests : public ::testing::Test {
protected:
    void SetUp () override {
        ddb_logger_init ();
        conf_init ();
        conf_enable_saving (0);
        _saved_api = deadbeef;
        // the player ignores it too: an encoder which ends early would end the program
        _saved_handler = signal (SIGPIPE, SIG_IGN);
        ASSERT_NE (mkdtemp (_folder), nullptr);

        _source = {};
        _source.bps = 16;
        _source.frames = 5000;
        _readable_bytes = INT64_MAX;
        _length_is_known = 1;
        _output_while_tagging.clear ();
        _decoder.open = _decoder_open;
        _decoder.init = _decoder_init;
        _decoder.free = _decoder_free;
        _decoder.read = _decoder_read;

        _api = *plug_get_api ();
        _api.plug_get_for_id = _plug_get_for_id;
        _api.fread = _failing_fread;
        _api.fgetlength = _fgetlength;
        _api.junk_rewrite_tags = _junk_rewrite_tags;
        _converter = (ddb_converter_t *)converter_load (&_api);

        _preset.title = (char *)"Test";
        _preset.ext = (char *)"out";
        _settings.output_bps = -1;
        _settings.encoder_preset = &_preset;

        write ("source.in", "source");
        write ("new.out", "old");
        _output_path = path ("new.out");
    }

    void TearDown () override {
        deadbeef = _saved_api;
        signal (SIGPIPE, _saved_handler);
        for (const std::string &name : files ()) {
            unlink (path (name).c_str ());
        }
        EXPECT_EQ (rmdir (_folder), 0);
        conf_free ();
        ddb_logger_free ();
    }

    std::string path (const std::string &name) {
        return std::string (_folder) + "/" + name;
    }

    void write (const std::string &name, const std::string &data) {
        std::ofstream (path (name), std::ios::binary | std::ios::trunc) << data;
    }

    std::string read (const std::string &name) {
        return _read_file (path (name));
    }

    Strings files () {
        Strings names;
        DIR *dir = opendir (_folder);
        while (struct dirent *entry = dir ? readdir (dir) : nullptr) {
            const std::string name = entry->d_name;
            if (name != "." && name != "..") {
                names.push_back (name);
            }
        }
        if (dir) {
            closedir (dir);
        }
        std::sort (names.begin (), names.end ());
        return names;
    }

    int convert (int method, const char *encoder, const char *source = "source.in", const char *output = "new.out") {
        _preset.method = method;
        _preset.encoder = (char *)encoder;
        DB_playItem_t *it = _api.pl_item_alloc_init (path (source).c_str (), "test");
        _api.plt_set_item_duration (NULL, it, _source.frames / 44100.f);
        int res = _converter->convert2 (&_settings, it, path (output).c_str (), &_abort);
        _api.pl_item_unref (it);
        return res;
    }

    // After a failure the old file is there, and nothing else
    void expectOldFile () {
        EXPECT_EQ (read ("source.in"), "source");
        EXPECT_EQ (read ("new.out"), "old");
        EXPECT_EQ (files (), Strings ({ "new.out", "source.in" }));
    }

    static int bits (const std::string &wav) {
        return wav.size () > 35 ? (unsigned char)wav[34] : -1;
    }

    static int formatTag (const std::string &wav) {
        return wav.size () > 35 ? (unsigned char)wav[20] | (unsigned char)wav[21] << 8 : -1;
    }

    static size_t headerSize (const std::string &wav) {
        return formatTag (wav) == 0xfffe ? 68 : 44;
    }

    DB_functions_t _api;
    ddb_converter_t *_converter = nullptr;
    ddb_encoder_preset_t _preset = {};
    ddb_converter_settings_t _settings = {};
    int _abort = 0;

private:
    char _folder[64] = "/tmp/ddb_converter_test_XXXXXX";
    DB_functions_t *_saved_api = nullptr;
    void (*_saved_handler) (int) = SIG_DFL;
};

#pragma mark - Replacing the output file

TEST_F (ConverterTests, encoder_with_pipe_replaces_old_file) {
    EXPECT_EQ (convert (DDB_ENCODER_METHOD_PIPE, "cat > %o"), 0);
    EXPECT_EQ (read ("new.out").size (), 44 + 5000 * 4);
    EXPECT_EQ (files (), Strings ({ "new.out", "source.in" }));
}

TEST_F (ConverterTests, encoder_with_file_replaces_old_file) {
    EXPECT_EQ (convert (DDB_ENCODER_METHOD_FILE, "cp %i %o"), 0);
    EXPECT_EQ (read ("new.out").size (), 44 + 5000 * 4);
    EXPECT_EQ (files (), Strings ({ "new.out", "source.in" }));
}

TEST_F (ConverterTests, wave_file_without_encoder_replaces_old_file) {
    EXPECT_EQ (convert (DDB_ENCODER_METHOD_FILE, ""), 0);
    EXPECT_EQ (read ("new.out").size (), 44 + 5000 * 4);
    EXPECT_EQ (files (), Strings ({ "new.out", "source.in" }));
}

TEST_F (ConverterTests, encoder_gets_path_with_same_file_name) {
    EXPECT_EQ (convert (DDB_ENCODER_METHOD_FILE, "basename %o > %o"), 0);
    EXPECT_EQ (read ("new.out"), "new.out\n");
}

TEST_F (ConverterTests, failed_encoder_keeps_old_file) {
    EXPECT_NE (convert (DDB_ENCODER_METHOD_PIPE, "cat > %o; exit 1"), 0);
    expectOldFile ();
    EXPECT_NE (convert (DDB_ENCODER_METHOD_FILE, "cp %i %o; exit 1"), 0);
    expectOldFile ();
    EXPECT_NE (convert (DDB_ENCODER_METHOD_FILENAME, "cp %i %o; exit 1"), 0);
    expectOldFile ();
}

TEST_F (ConverterTests, crashed_encoder_keeps_old_file) {
    EXPECT_NE (convert (DDB_ENCODER_METHOD_PIPE, "cat > %o; kill -9 $$"), 0);
    expectOldFile ();
}

TEST_F (ConverterTests, encoder_which_makes_no_file_keeps_old_file) {
    EXPECT_NE (convert (DDB_ENCODER_METHOD_PIPE, "cat > /dev/null; : %o"), 0);
    expectOldFile ();
}

// The encoder has got only a part of the data, and doesn't know that
TEST_F (ConverterTests, encoder_which_reads_only_a_part_keeps_old_file) {
    _source.frames = 1000000;
    EXPECT_NE (convert (DDB_ENCODER_METHOD_PIPE, "head -c 10 > %o"), 0);
    expectOldFile ();
}

TEST_F (ConverterTests, cancelled_conversion_keeps_old_file) {
    for (int method : { DDB_ENCODER_METHOD_PIPE, DDB_ENCODER_METHOD_FILE }) {
        for (const char *encoder : { "cat > %o", "" }) {
            _abort = 0;
            _source.abort_at_end = &_abort;
            EXPECT_NE (convert (method, encoder), 0) << method << encoder;
            expectOldFile ();
        }
    }
}

TEST_F (ConverterTests, missing_decoder_keeps_old_file) {
    _api.plug_get_for_id = [](const char *id) -> DB_plugin_t * { return NULL; };
    EXPECT_NE (convert (DDB_ENCODER_METHOD_PIPE, "cat > %o"), 0);
    expectOldFile ();
}

TEST_F (ConverterTests, tags_are_written_before_old_file_is_replaced) {
    _preset.tag_apev2 = 1;
    EXPECT_EQ (convert (DDB_ENCODER_METHOD_FILE, "echo new > %o"), 0);
    EXPECT_EQ (_output_while_tagging, "old");
    EXPECT_EQ (read ("new.out"), "new\ntag");
}

TEST_F (ConverterTests, other_files_of_encoder_are_kept) {
    EXPECT_EQ (convert (DDB_ENCODER_METHOD_FILE, "echo new > %o; echo correction > %o.more"), 0);
    EXPECT_EQ (read ("new.out"), "new\n");
    EXPECT_EQ (read ("new.out.more"), "correction\n");
    EXPECT_EQ (files (), Strings ({ "new.out", "new.out.more", "source.in" }));
}

TEST_F (ConverterTests, encoder_without_output_name_succeeds) {
    EXPECT_EQ (convert (DDB_ENCODER_METHOD_FILE, "cat %i > /dev/null"), 0);
    expectOldFile ();
}

TEST_F (ConverterTests, long_file_name_is_converted) {
    const std::string name = std::string (251, 'n') + ".out";
    EXPECT_EQ (convert (DDB_ENCODER_METHOD_PIPE, "cat > %o", "source.in", name.c_str ()), 0);
    EXPECT_EQ (read (name).size (), 44 + 5000 * 4);
}

// The last read gives nothing when the length is a multiple of the block size
TEST_F (ConverterTests, dsp_without_output_for_last_block_is_no_error) {
    DB_dsp_t plugin = {};
    plugin.process = _dsp_process;
    ddb_dsp_context_t dsp = {};
    dsp.plugin = &plugin;
    dsp.enabled = 1;
    ddb_dsp_preset_t preset = {};
    preset.chain = &dsp;
    _settings.dsp_preset = &preset;
    for (int frames : { 4000, 4050 }) {
        _source.frames = frames;
        EXPECT_EQ (convert (DDB_ENCODER_METHOD_PIPE, "cat > %o"), 0) << frames;
        EXPECT_EQ (read ("new.out").size (), 44 + 4000 * 4) << frames;
    }
}

#pragma mark - The sample format

/// The commands have the name of an encoder as an argument which the shell ignores, but the fake encoder is "cat"
class ConverterFormatTests : public ConverterTests {
protected:
    enum { PCM = 1, FLOAT = 3, EXTENSIBLE = 0xfffe };

    void expectFormat (const std::string &encoder, int bits, int tag) {
        const std::string command = ": " + encoder + "; cat > %o";
        ASSERT_EQ (convert (DDB_ENCODER_METHOD_PIPE, command.c_str ()), 0);
        const std::string wav = read ("new.out");
        EXPECT_EQ (this->bits (wav), bits) << encoder;
        EXPECT_EQ (formatTag (wav), tag) << encoder;
        EXPECT_EQ (wav.size (), headerSize (wav) + _source.frames * 2 * bits / 8) << encoder;
    }

    void setSource (int bps, int is_float) {
        _source.bps = bps;
        _source.is_float = is_float;
    }
};

TEST_F (ConverterFormatTests, float_becomes_24_bit_for_encoders_which_do_not_take_it) {
    setSource (32, 1);
    expectFormat ("flac -o %o -5 --ignore-chunk-sizes -", 24, EXTENSIBLE);
    expectFormat ("flac --ignore-chunk-sizes --no-padding --ogg -o %o -8 -", 24, EXTENSIBLE);
    expectFormat ("ttaenc -e -o %o -", 24, EXTENSIBLE);
    expectFormat ("mpcenc --standard - %o", 24, PCM);
}

TEST_F (ConverterFormatTests, encoder_is_found_in_other_command_lines) {
    setSource (32, 1);
    expectFormat ("nice /usr/local/bin/flac -", 24, EXTENSIBLE);
    expectFormat ("\"/Program Files/FLAC.EXE\" -", 24, EXTENSIBLE);
    expectFormat ("ffmpeg -i - -c:a flac %o", 24, EXTENSIBLE);
    expectFormat ("flac2 metaflac my.flac flac.sh", 32, FLOAT);
}

TEST_F (ConverterFormatTests, float_is_kept_for_other_encoders) {
    setSource (32, 1);
    expectFormat ("opusenc --bitrate 128 - %o", 32, FLOAT);
    expectFormat ("oggenc -q 6 -o %o -", 32, FLOAT);
    expectFormat ("lame -q4 -V2 - %o", 32, FLOAT);
    expectFormat ("faac -q 200 -w -o %o -", 32, FLOAT);
    expectFormat ("wavpack -i - -o %o", 32, FLOAT);
    expectFormat ("ffmpeg -i - -acodec alac %o", 32, FLOAT);
    ASSERT_EQ (convert (DDB_ENCODER_METHOD_FILE, ""), 0);
    EXPECT_EQ (formatTag (read ("new.out")), FLOAT);
}

TEST_F (ConverterFormatTests, integer_formats_are_kept_when_encoder_takes_them) {
    setSource (16, 0);
    expectFormat ("flac -", 16, PCM);
    expectFormat ("mpcenc -", 16, PCM);
    setSource (24, 0);
    expectFormat ("flac -", 24, EXTENSIBLE);
    expectFormat ("mpcenc -", 24, PCM);
    setSource (32, 0);
    expectFormat ("flac -", 32, EXTENSIBLE);
    expectFormat ("mpcenc -", 32, PCM);
    expectFormat ("lame -", 32, EXTENSIBLE);
}

TEST_F (ConverterFormatTests, integer_32_bit_becomes_24_bit_for_encoders_which_do_not_take_it) {
    setSource (32, 0);
    expectFormat ("oggenc -", 24, EXTENSIBLE);
    expectFormat ("opusenc -", 24, EXTENSIBLE);
    expectFormat ("ttaenc -", 24, EXTENSIBLE);
}

TEST_F (ConverterFormatTests, chosen_format_is_not_changed) {
    setSource (16, 0);
    _settings.output_bps = 32;
    _settings.output_is_float = 1;
    expectFormat ("flac -", 32, FLOAT);
}

TEST_F (ConverterFormatTests, float_samples_above_1_are_clipped) {
    setSource (32, 1);
    const struct {
        float value;
        std::string sample;
    } samples[] = {
        { 0.5f, std::string ("\x00\x00\x40", 3) },
        { 1.f, "\xff\xff\x7f" },
        { 1.5f, "\xff\xff\x7f" },
        { -1.f, std::string ("\x00\x00\x80", 3) },
        { -1.5f, std::string ("\x00\x00\x80", 3) },
    };
    for (const auto &sample : samples) {
        _source.value = sample.value;
        expectFormat ("flac -", 24, EXTENSIBLE);
        const std::string wav = read ("new.out");
        ASSERT_GT (wav.size (), 74u);
        EXPECT_EQ (wav.substr (68, 6), sample.sample + sample.sample) << sample.value;
    }
}

#pragma mark - The source file

TEST_F (ConverterTests, source_is_never_the_output) {
    ASSERT_EQ (symlink ("source.in", path ("link.in").c_str ()), 0);
    ASSERT_EQ (link (path ("source.in").c_str (), path ("hardlink.in").c_str ()), 0);
    EXPECT_NE (convert (DDB_ENCODER_METHOD_PIPE, "cat > %o", "source.in", "source.in"), 0);
    EXPECT_NE (convert (DDB_ENCODER_METHOD_PIPE, "cat > %o", "source.in", "./source.in"), 0);
    EXPECT_NE (convert (DDB_ENCODER_METHOD_PIPE, "cat > %o", "source.in", "link.in"), 0);
    EXPECT_NE (convert (DDB_ENCODER_METHOD_PIPE, "cat > %o", "link.in", "source.in"), 0);
    convert (DDB_ENCODER_METHOD_PIPE, "cat > %o", "source.in", "hardlink.in");
    EXPECT_EQ (read ("source.in"), "source");
}

TEST_F (ConverterTests, moved_source_replaces_old_file) {
    EXPECT_EQ (convert (DDB_ENCODER_METHOD_FILENAME, "mv %i %o"), 0);
    EXPECT_EQ (read ("new.out"), "source");
    EXPECT_EQ (files (), Strings ({ "new.out" }));
}

TEST_F (ConverterTests, moved_source_is_not_lost_after_cancel) {
    _abort = 1;
    EXPECT_EQ (convert (DDB_ENCODER_METHOD_FILENAME, "mv %i %o"), 0);
    EXPECT_EQ (read ("new.out"), "source");
}

TEST_F (ConverterTests, moved_source_is_moved_back_after_failure) {
    EXPECT_NE (convert (DDB_ENCODER_METHOD_FILENAME, "mv %i %o; exit 1"), 0);
    expectOldFile ();
}

#pragma mark - Copying

class ConverterCopyTests : public ConverterTests {
protected:
    void SetUp () override {
        ConverterTests::SetUp ();
        _preset.ext = (char *)"in";
        _settings.bypass_conversion_on_same_format = 1;
        _data = std::string (10000, 'd');
        write ("source.in", _data);
    }

    int copy () {
        return convert (DDB_ENCODER_METHOD_PIPE, "exit 1");
    }

    std::string _data;
};

TEST_F (ConverterCopyTests, copy_replaces_old_file) {
    EXPECT_EQ (copy (), 0);
    EXPECT_EQ (read ("new.out"), _data);
    EXPECT_EQ (files (), Strings ({ "new.out", "source.in" }));
}

TEST_F (ConverterCopyTests, read_error_keeps_old_file) {
    for (int64_t bytes : { 0, 4096, 5000, 9999 }) {
        _readable_bytes = bytes;
        EXPECT_NE (copy (), 0) << bytes;
        EXPECT_EQ (read ("new.out"), "old") << bytes;
        EXPECT_EQ (files (), Strings ({ "new.out", "source.in" })) << bytes;
    }
}

TEST_F (ConverterCopyTests, source_without_known_length_is_copied) {
    _length_is_known = 0;
    EXPECT_EQ (copy (), 0);
    EXPECT_EQ (read ("new.out"), _data);
}

TEST_F (ConverterCopyTests, cancelled_copy_keeps_old_file) {
    _abort = 1;
    EXPECT_NE (copy (), 0);
    EXPECT_EQ (read ("new.out"), "old");
    EXPECT_EQ (files (), Strings ({ "new.out", "source.in" }));
}

TEST_F (ConverterCopyTests, tags_are_written_before_old_file_is_replaced) {
    _preset.tag_apev2 = 1;
    _settings.rewrite_tags_after_copy = 1;
    EXPECT_EQ (copy (), 0);
    EXPECT_EQ (_output_while_tagging, "old");
    EXPECT_EQ (read ("new.out"), _data + "tag");
}

#pragma mark - File names in the command line of the encoder

// The command lines are run by the shell. "args" writes each of its arguments to a file.
class ConverterCommandTests : public ConverterTests {
protected:
    std::string run (const char *encoder, const std::string &input, const std::string &output) {
        char enc[PLATFORM_CMDLINE_MAX];
        if (converter_test_encoder_cmdline (encoder, enc, sizeof (enc), input.c_str (), output.c_str ())) {
            return "(no command)";
        }
        const std::string command = "args() { for a; do printf '<%s>' \"$a\"; done > '" + path ("args") + "'; }\n" + enc;
        unlink (path ("args").c_str ());
        platform_process_t *process = platform_process_start (command.c_str ());
        if (!process || platform_process_finish (process) != 0) {
            return "(failed)";
        }
        return read ("args");
    }

    // Each name runs "touch" when the shell reads it as a part of the command
    Strings names () {
        const std::string touch = "touch " + path ("run");
        return { "a b.wav", "a;" + touch + ";.wav", "a&" + touch + "&.wav", "$(" + touch + ").wav", "`" + touch + "`.wav",
                 "';" + touch + ";'.wav", "\";" + touch + ";\".wav", "it's \"a\" $HOME \\ * (1).wav" };
    }

    void expectArguments (const char *encoder, const std::string &before_in, const std::string &after_in, const std::string &before_out, const std::string &after_out) {
        for (const std::string &name : names ()) {
            const std::string in = "/in/" + name;
            const std::string out = "/out/" + name;
            EXPECT_EQ (run (encoder, in, out), "<" + before_in + in + after_in + "><" + before_out + out + after_out + ">") << encoder << " " << name;
            EXPECT_NE (access (path ("run").c_str (), F_OK), 0) << "executed: " << encoder << " " << name;
            unlink (path ("run").c_str ());
        }
    }
};

TEST_F (ConverterCommandTests, fields_without_quotes) {
    expectArguments ("args %i %o", "", "", "", "");
    expectArguments ("args --in=%i --out=%o", "--in=", "", "--out=", "");
}

TEST_F (ConverterCommandTests, fields_in_double_quotes) {
    expectArguments ("args \"%i\" \"%o\"", "", "", "", "");
    expectArguments ("args \"--in=%i\" \"--out=%o.part\"", "--in=", "", "--out=", ".part");
    expectArguments ("args \"a b %i c\" x=\"$(printf %s \"%o\")\"", "a b ", " c", "x=", "");
}

TEST_F (ConverterCommandTests, fields_in_apostrophes) {
    expectArguments ("args '%i' '%o'", "", "", "", "");
    expectArguments ("args '--in=%i' '--out=%o.part'", "--in=", "", "--out=", ".part");
    expectArguments ("args 'say \"%i\"' \"it's %o\"", "say \"", "\"", "it's ", "");
}

TEST_F (ConverterCommandTests, fields_after_backslashes_and_other_quotes) {
    expectArguments ("args \\'%i \\\"%o", "'", "", "\"", "");
}

TEST_F (ConverterCommandTests, command_without_quotes_is_not_changed) {
    char enc[PLATFORM_CMDLINE_MAX];
    ASSERT_EQ (converter_test_encoder_cmdline ("flac %% -%x -o %o %i", enc, sizeof (enc), "-in$.wav", "o ut.flac"), 0);
    EXPECT_STREQ (enc, "flac %% -%x -o \"o ut.flac\" \"./-in\\$.wav\"");
}

TEST_F (ConverterCommandTests, too_long_command_is_empty) {
    char enc[40];
    EXPECT_NE (converter_test_encoder_cmdline ("args \"%i\" '%o'", enc, sizeof (enc), "/in/file.wav", "/out/file.wav"), 0);
    EXPECT_STREQ (enc, "");
}

// Windows starts the encoder without a shell; the command line is made the same way on all systems
TEST (ConverterWindowsCommandTests, fields_get_quotes_only_where_preset_has_none) {
    const struct {
        const char *encoder;
        const char *command;
    } presets[] = {
        { "enc %i -o %o %% %x", "enc \"C:\\a b\" -o \"D:\\c d\" %% %x" },
        { "enc \"%i\" \"--out=%o.part\"", "enc \"C:\\a b\" \"--out=D:\\c d.part\"" },
        { "enc '%i' '--out=%o'", "enc \"C:\\a b\" \"--out=D:\\c d\"" },
        { "enc it's \"'%i'\" %o", "enc it's \"'C:\\a b'\" \"D:\\c d\"" },
        { "enc \\\"%i\\\" %o", "enc \\\"\"C:\\a b\"\\\" \"D:\\c d\"" },
        { "cmd /c \"enc %i %o\"", "cmd /c \"enc \"C:\\a b\" \"D:\\c d\"\"" },
        { "cmd /c \"enc \"%i\" %o\"", "cmd /c \"enc \"C:\\a b\" \"D:\\c d\"\"" },
    };
    for (const auto &preset : presets) {
        char enc[200];
        EXPECT_EQ (converter_win_format_command (preset.encoder, "C:\\a b", "D:\\c d", enc, sizeof (enc)), 0);
        EXPECT_STREQ (enc, preset.command) << preset.encoder;
    }
    char enc[10];
    EXPECT_NE (converter_win_format_command ("enc %i", "C:\\a b", "D:\\c d", enc, sizeof (enc)), 0);
    EXPECT_STREQ (enc, "");
}
