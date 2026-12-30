//
//  ShellexecTests.m
//  Tests
//
//  Created by Oleksiy Yakovenko on 12/27/19.
//  Copyright © 2019 Oleksiy Yakovenko. All rights reserved.
//

// The tests of "ShellexecWinFormatTests" are of the command for cmd.exe, and run on all platforms.
// On Windows the rest of the core isn't there: the file is built alone with shellexecutil.c, shared/windows/utils.c and
// googletest (with its gtest_main); the C files with the flags of the player (-include shared/windows/mingw32_layer.h).
// "ShellexecWinRunTests" run cmd.exe: the program which they start is the test program itself, which writes its arguments
// into a new folder in %TEMP%.

#include <deadbeef/deadbeef.h>
#include "../plugins/shellexec/shellexecutil.h"
#include <gtest/gtest.h>
#include <string>
#include <vector>
#ifdef __MINGW32__
#    include <map>
#    include <windows.h>
#    include <shellapi.h>
#else
#    include "logger.h"
#    include "playlist.h"
#    include <unistd.h>
#endif

#ifdef __MINGW32__

extern "C" {
DB_functions_t *deadbeef;
}

// The core is replaced by the title formatting of %t, %a, %F and %@name@, as pl_format_title does it
struct Track {
    std::map<std::string, std::string> fields;
};

static int
fake_format (DB_playItem_t *it, char *s, int size, const char *fmt, int escaped) {
    const Track *track = (const Track *)it;
    const std::string field = fmt[1] == '/' ? fmt + 3 : fmt + 1;
    auto value = track->fields.find (field);
    std::string res;
    if (value != track->fields.end ()) {
        res = escaped ? "'" + value->second + "'" : value->second;
    }
    snprintf (s, size, "%s", res.c_str ());
    return (int)strlen (s);
}

static int
fake_format_title (DB_playItem_t *it, int idx, char *s, int size, int id, const char *fmt) {
    return fake_format (it, s, size, fmt, 0);
}

static int
fake_format_title_escaped (DB_playItem_t *it, int idx, char *s, int size, int id, const char *fmt) {
    return fake_format (it, s, size, fmt, 1);
}

static void
fake_log (const char *fmt, ...) {
}

class Item {
public:
    Item (const std::string &title, const std::string &artist = "artist", const std::string &path = "C:\\music\\a.mp3") {
        static DB_functions_t api;
        api.pl_format_title = fake_format_title;
        api.pl_format_title_escaped = fake_format_title_escaped;
        api.log = fake_log;
        deadbeef = &api;
        _track.fields = { { "t", title }, { "a", artist }, { "F", path } };
    }
    DB_playItem_t *get () {
        return (DB_playItem_t *)&_track;
    }

private:
    Track _track;
};

#else

class Item {
public:
    Item (const std::string &title, const std::string &artist = "artist", const std::string &path = "/music/a.mp3") {
        _it = pl_item_alloc ();
        pl_add_meta (_it, "title", title.c_str ());
        pl_add_meta (_it, "artist", artist.c_str ());
        pl_add_meta (_it, ":URI", path.c_str ());
    }
    ~Item () {
        pl_item_unref (_it);
    }
    DB_playItem_t *get () {
        return (DB_playItem_t *)_it;
    }

private:
    playItem_t *_it;
};

#endif

// Other tests leave the program without a logger, and a refused command is logged
static void
start_log (void) {
#ifndef __MINGW32__
    ddb_logger_init ();
#endif
}

static std::string
win_command (const char *shcommand, const std::string &title, const std::string &artist = "artist") {
    Item item (title, artist);
    char output[4096];
    if (shellexec_win_format_command (shcommand, output, sizeof (output), item.get ()) < 0) {
        return "<refused>";
    }
    return output;
}

// What cmd.exe does with a command line, as far as it matters here: "outside" gets the characters which it reads as
// syntax (not in quotes, not after "^"), and the result is what the started program gets
static std::string
cmd_parse (const std::string &command, std::string &outside) {
    std::string result;
    bool quoted = false;
    for (size_t i = 0; i < command.size (); i++) {
        char c = command[i];
        if (!quoted && c == '^' && i + 1 < command.size ()) {
            result += command[++i];
            continue;
        }
        if (c == '"') {
            quoted = !quoted;
        }
        else if (!quoted) {
            outside += c;
        }
        result += c;
    }
    EXPECT_FALSE (quoted) << command;
    return result;
}

// The arguments as a program on Windows reads them from its command line
static std::vector<std::string>
program_arguments (const std::string &line) {
    std::vector<std::string> args;
    std::string arg;
    bool quoted = false;
    bool started = false;
    for (size_t i = 0; i < line.size (); i++) {
        size_t backslashes = 0;
        while (i < line.size () && line[i] == '\\') {
            backslashes++;
            i++;
        }
        if (i < line.size () && line[i] == '"') {
            arg.append (backslashes / 2, '\\');
            if (backslashes & 1) {
                arg += '"';
            }
            else if (quoted && i + 1 < line.size () && line[i + 1] == '"') {
                arg += '"';
                i++;
            }
            else {
                quoted = !quoted;
            }
            started = true;
            continue;
        }
        arg.append (backslashes, '\\');
        started = started || backslashes;
        if (i >= line.size ()) {
            break;
        }
        if (line[i] == ' ' && !quoted) {
            if (started) {
                args.push_back (arg);
            }
            arg.clear ();
            started = false;
        }
        else {
            arg += line[i];
            started = true;
        }
    }
    if (started) {
        args.push_back (arg);
    }
    return args;
}

static const char *hostile_values[] = {
    "A & B",
    "a&echo.>injected",
    "x | y > z < w",
    "(1) ^ 2 ^^ !VAR! ;, =",
    "it's 'quoted'",
    "100% %PATH% %COMSPEC:~0,3% %%",
    "%",
    "ends with a backslash\\",
    "\\%\\",
    "\xc3\xa9t\xc3\xa9 \xe6\x97\xa5\xe6\x9c\xac",
};

TEST(ShellexecWinFormatTests, test_Field_AnyValue_IsOneArgumentAndNoSyntax) {
    for (const char *value : hostile_values) {
        for (const char *shcommand : { "p %t end", "p \"%t\" end", "p '%t' end" }) {
            std::string outside;
            const std::string line = cmd_parse (win_command (shcommand, value), outside);
            // "%" is only allowed outside of quotes after "^", which cmd_parse removes
            EXPECT_EQ(outside.find_first_of ("&|<>()^!;,="), std::string::npos) << shcommand << " " << value;
            std::vector<std::string> expected = { "p", value, "end" };
            EXPECT_EQ(program_arguments (line), expected) << shcommand << " " << value;
        }
    }
}

TEST(ShellexecWinFormatTests, test_Percent_IsKeptFromBecomingAVariable) {
    EXPECT_EQ(win_command ("p %t", "%PATH%"), "p ^%\"PATH\"^%");
    EXPECT_EQ(win_command ("p \"%t\"", "a%b"), "p \"a\"^%\"b\"");
}

TEST(ShellexecWinFormatTests, test_QuoteInTag_BecomesApostrophe) {
    std::string outside;
    cmd_parse (win_command ("p %t", "a\" & echo.>injected & \""), outside);
    EXPECT_EQ(outside, "p ");
    EXPECT_EQ(win_command ("p %t", "12\" mix"), "p \"12' mix\"");
}

TEST(ShellexecWinFormatTests, test_NewLines_DontEndTheCommand) {
    EXPECT_EQ(win_command ("p %t", "a\nb\r\nc"), "p \"a;b ;c\"");
}

TEST(ShellexecWinFormatTests, test_TwoFieldsSideBySide_GiveNoQuoteCharacter) {
    std::string outside;
    std::vector<std::string> expected = { "p", "one two", "three" };
    EXPECT_EQ(program_arguments (cmd_parse (win_command ("p %t%a three", "one ", "two"), outside)), expected);
    expected = { "p", "one\\two" };
    EXPECT_EQ(program_arguments (cmd_parse (win_command ("p %t%a", "one\\", "two"), outside)), expected);
}

TEST(ShellexecWinFormatTests, test_BackslashOrCaretBeforeAField_DoesntEscapeItsQuote) {
    std::string outside;
    std::vector<std::string> expected = { "p", "dir\\A & B" };
    EXPECT_EQ(program_arguments (cmd_parse (win_command ("p dir\\%t", "A & B"), outside)), expected);
    outside.clear ();
    cmd_parse (win_command ("p ^%t", "A & B"), outside);
    EXPECT_EQ(outside, "p ");
}

TEST(ShellexecWinFormatTests, test_CommandOfTheUser_KeepsPipesRedirectionsAndQuotes) {
    const char *command = "\"C:\\Program Files\\x.exe\" -a \"b & c\" | findstr x > \"out file.txt\" 2>&1 & echo ^\" ^& ^^";
    EXPECT_EQ(win_command (command, "t"), command);
    EXPECT_EQ(win_command ("echo %%USERPROFILE%%", "t"), "echo %USERPROFILE%");
}

TEST(ShellexecWinFormatTests, test_ApostrophesOfTheUser_OnlyPairsAroundAnArgumentBecomeQuotes) {
    EXPECT_EQ(win_command ("'C:\\Program Files\\x.exe' -n '%t - %a'", "T", "A"),
        "\"C:\\Program Files\\x.exe\" -n \"T - A\"");
    EXPECT_EQ(win_command ("p --name='%t'\\sub", "T"), "p --name=\"T\"\\sub");
    EXPECT_EQ(win_command ("echo it's %t", "T"), "echo it's \"T\"");
    EXPECT_EQ(win_command ("p \"O'Brien '99'\"", "T"), "p \"O'Brien '99'\"");
}

TEST(ShellexecWinFormatTests, test_TooLong_IsRefused) {
    start_log ();
    Item item (std::string (200, 'a'));
    char output[300];
    memset (output, 'x', sizeof (output));
    EXPECT_EQ(shellexec_win_format_command ("p %t", output, 100, item.get ()), -1);
    EXPECT_EQ(shellexec_win_format_command ("p %t %t", output, 300, item.get ()), -1);
    EXPECT_EQ(std::string (output + 100, 50).find ('\0'), std::string::npos);
}

#ifdef __MINGW32__

static std::string
utf8 (const wchar_t *w) {
    int length = WideCharToMultiByte (CP_UTF8, 0, w, -1, NULL, 0, NULL, NULL);
    std::string s (length, 0);
    WideCharToMultiByte (CP_UTF8, 0, w, -1, &s[0], length, NULL, NULL);
    s.resize (length - 1);
    return s;
}


// Not a test: the program which the commands of the tests below start. It writes the arguments which follow
// "--args-to FILE" into FILE, one per line.
TEST(ShellexecWinArgumentsWriter, writes) {
    int argc = 0;
    wchar_t **argv = CommandLineToArgvW (GetCommandLineW (), &argc);
    for (int i = 1; i + 1 < argc; i++) {
        if (!wcscmp (argv[i], L"--args-to")) {
            const std::wstring path = argv[i + 1];
            FILE *fp = _wfopen ((path + L".tmp").c_str (), L"wb");
            ASSERT_TRUE(fp);
            for (int a = i + 2; a < argc; a++) {
                fprintf (fp, "%s\n", utf8 (argv[a]).c_str ());
            }
            fclose (fp);
            MoveFileW ((path + L".tmp").c_str (), path.c_str ());
            LocalFree (argv);
            return;
        }
    }
    LocalFree (argv);
    GTEST_SKIP ();
}

class ShellexecWinRunTests : public ::testing::Test {
protected:
    void SetUp () override {
        wchar_t temp[MAX_PATH];
        wchar_t path[MAX_PATH + 60];
        GetTempPathW (MAX_PATH, temp);
        swprintf (path, MAX_PATH + 60, L"%lsddb_shellexec_%lu", temp, GetCurrentProcessId ());
        ASSERT_TRUE(CreateDirectoryW (path, NULL));
        folder = path;
        GetCurrentDirectoryW (MAX_PATH, previous);
        // a command which got out of its quotes writes here
        ASSERT_TRUE(SetCurrentDirectoryW (path));
        wchar_t exe[MAX_PATH];
        GetModuleFileNameW (NULL, exe, MAX_PATH);
        program = "\"" + utf8 (exe) + "\" --gtest_filter=ShellexecWinArgumentsWriter.writes --args-to \""
            + utf8 (path) + "\\args.txt\"";
    }

    void TearDown () override {
        SetCurrentDirectoryW (previous);
        WIN32_FIND_DATAW data;
        HANDLE h = FindFirstFileW ((folder + L"\\*").c_str (), &data);
        if (h != INVALID_HANDLE_VALUE) {
            do {
                DeleteFileW ((folder + L"\\" + data.cFileName).c_str ());
            } while (FindNextFileW (h, &data));
            FindClose (h);
        }
        RemoveDirectoryW (folder.c_str ());
    }

    // the arguments which the program got, each followed by a new line
    std::string run (const std::string &shcommand, Item &item) {
        const std::wstring result = folder + L"\\args.txt";
        DeleteFileW (result.c_str ());
        char command[SHELLEXEC_CMD_SIZE];
        if (shellexec_eval_command (shcommand.c_str (), command, sizeof (command), item.get ()) < 0) {
            return "<refused>";
        }
        shellexec_system_background (command);
        std::string args;
        for (int i = 0; i < 100; i++) {
            FILE *fp = _wfopen (result.c_str (), L"rb");
            if (fp) {
                char buffer[4096];
                size_t n;
                while ((n = fread (buffer, 1, sizeof (buffer), fp)) > 0) {
                    args.append (buffer, n);
                }
                fclose (fp);
                return args;
            }
            Sleep (100);
        }
        return "<the program didn't run>";
    }

    bool injected () {
        Sleep (200);
        return GetFileAttributesW ((folder + L"\\injected").c_str ()) != INVALID_FILE_ATTRIBUTES;
    }

    std::wstring folder;
    wchar_t previous[MAX_PATH];
    std::string program;
};

static const char *hostile_names[] = {
    "A & B.mp3",
    "a&echo.>injected&.mp3",
    "100% %PATH% %COMSPEC:~0,3% ^ ! (1) 'x' ;,=.mp3",
    "%",
    "\xc3\xa9t\xc3\xa9 \xe6\x97\xa5\xe6\x9c\xac \xd0\xbc\xd0\xb8\xd1\x80.mp3",
    "ends with a backslash\\",
    "x | echo.>injected",
    "> injected",
};

TEST_F(ShellexecWinRunTests, test_Run_HostileNames_ArriveUnchanged) {
    for (const char *name : hostile_names) {
        for (const char *field : { " %F %t", " \"%F\" \"%t\"", " '%F' '%t'" }) {
            Item item (name, "artist", std::string ("C:\\music\\") + name);
            EXPECT_EQ(run (program + field, item), std::string ("C:\\music\\") + name + "\n" + name + "\n") << field;
            EXPECT_FALSE(injected ()) << name << field;
        }
    }
}

TEST_F(ShellexecWinRunTests, test_Run_QuotesAndNewLinesInTags_RunNothing) {
    Item item ("a\" & echo.>injected & \"", "b\r\necho.>injected");
    EXPECT_EQ(run (program + " %t %a", item), "a' & echo.>injected & '\nb ;echo.>injected\n");
    EXPECT_FALSE(injected ());
}

// cmd.exe reads each side of a pipe a second time
TEST_F(ShellexecWinRunTests, test_Run_PipeAndRedirection_Work) {
    Item item ("A & echo.>injected %PATH% ^");
    EXPECT_EQ(run ("echo x | " + program + " %t > redirected.txt", item), "A & echo.>injected %PATH% ^\n");
    EXPECT_NE(GetFileAttributesW ((folder + L"\\redirected.txt").c_str ()), INVALID_FILE_ATTRIBUTES);
    EXPECT_FALSE(injected ());
}

#else

// Runs the command of a track and waits for it. It prints each of its arguments on a line.
static std::string
run_and_read (const char *shcommand, Item &item) {
    char folder[] = "/tmp/ddb_shellexec_test_XXXXXX";
    if (!mkdtemp (folder)) {
        return "<no folder>";
    }
    char command[_POSIX_ARG_MAX];
    EXPECT_EQ(shellexec_eval_command (shcommand, command, sizeof (command), item.get ()), 0);
    std::string script = command;
    script.pop_back (); // "&"
    script = std::string ("cd ") + folder + " && " + script + " > out";
    EXPECT_EQ(shellexec_system (script.c_str ()), 0) << script;
    std::string result;
    const std::string out = std::string (folder) + "/out";
    FILE *fp = fopen (out.c_str (), "rb");
    if (fp) {
        char buffer[1000];
        size_t n = fread (buffer, 1, sizeof (buffer), fp);
        result.assign (buffer, n);
        fclose (fp);
    }
    const std::string injected = std::string (folder) + "/injected";
    if (!access (injected.c_str (), F_OK)) {
        result += "<injected>";
        unlink (injected.c_str ());
    }
    unlink (out.c_str ());
    rmdir (folder);
    return result;
}

// "%/" ends a value at "/" with a backslash
TEST(ShellexecTests, test_EvalCommand_SlashAfterEscapeSlash_DoesntEndTheQuotes) {
    Item item ("AC/DC", "; touch injected; ");
    EXPECT_EQ(run_and_read ("printf %%s,%%s,%%s %/%t %a %t", item), "AC\\\\,; touch injected; ,AC\\\\");
    // a command with quotes gets the whole value
    EXPECT_EQ(run_and_read ("printf '%%s\\n' %/%t %a %t", item), "AC\\DC\n; touch injected; \nAC\\DC\n");
}

TEST(ShellexecTests, test_EvalCommand_TagEndingWithBackslash_DoesntEndTheQuotes) {
    Item item ("x\\", "; touch injected; ");
    EXPECT_EQ(run_and_read ("printf '%%s\\n' %t %a", item), "x\\\n; touch injected; \n");
    // "#" makes the shell skip the rest of the line, with its open quote
    Item comment ("x\\", "; touch injected #");
    EXPECT_EQ(run_and_read ("printf '%%s\\n' %t %a", comment), "x\\\n; touch injected #\n");
    Item two ("y\\\\", "a\\'b");
    EXPECT_EQ(run_and_read ("printf '%%s\\n' %t %a", two), "y\\\\\na\\'b\n");
}

// Quotes of the user around a field don't make its value a part of the command
TEST(ShellexecTests, test_EvalCommand_FieldInQuotesOfTheUser_RunsNothing) {
    const char *values[] = {
        "$(touch injected)", "`touch injected`", "\"; touch injected; \"", "'; touch injected; '", "x\\'; touch injected #",
        "x\\\"; touch injected #", "\\", "; touch injected;", "\"$(touch injected)\"", "'$(touch injected)'", "${_ddb1}", "a  *",
    };
    const char *commands[] = {
        "printf %%s \"%t\"", "printf %%s '%t'", "printf %%s \"now: %a - %t\"", "printf %%s 'now: %a - %t'", "printf %%s \"\\\"%t\\\"\"",
        "printf %%s \\%t", "printf %%s \"\\%t\"", "printf %%s \\'%t", "printf %%s \"$(printf %%s %t)\"", "printf %%s \"$(printf %%s \"%t\")\"",
        "printf %%s \"`printf %%s %t`\"", "printf %%s \"(\" %t \")\"", "printf %%s \"'%t'\"", "printf %%s 'a\\'b' %t",
        "sh -c \"printf %%s %t\"", "sh -c \"printf %%s '%t'\"",
        // quotes which are followed wrongly
        "printf %%s \"$(case a in a) printf %%s \"%t\" ;; esac)\" '%t'",
    };
    for (const char *command : commands) {
        for (const char *value : values) {
            Item item (value, value);
            EXPECT_EQ(run_and_read (command, item).find ("<injected>"), std::string::npos) << command << " with " << value;
        }
    }
}

TEST(ShellexecTests, test_EvalCommand_FieldInQuotesOfTheUser_GetsTheValue) {
    Item item ("it's $5 \\ \"x\"  *", "a b");
    const std::string title = "it's $5 \\ \"x\"  *\n";
    EXPECT_EQ(run_and_read ("printf '%%s\\n' %t", item), title);
    EXPECT_EQ(run_and_read ("printf '%%s\\n' '%t'", item), title);
    EXPECT_EQ(run_and_read ("printf '%%s\\n' \"$(printf %%s %t)\"", item), title);
    // a command for another shell
    EXPECT_EQ(run_and_read ("sh -c \"printf '%%s\\n' %t\"", item), title);
    EXPECT_EQ(run_and_read ("sh -c \"printf '%%s\\n' '%t'\"", item), title);
    // the apostrophes in double quotes were always there
    EXPECT_EQ(run_and_read ("printf '%%s\\n' \"%a\"", item), "'a b'\n");
    EXPECT_EQ(run_and_read ("printf '%%s\\n' \"now: %a\" 'it\\'s' \\\"", item), "now: 'a b'\nit's\n\"\n");
}

TEST(ShellexecTests, test_EvalCommand_QuotedCommandTooLong_IsRefusedWithoutWritingPastTheBuffer) {
    start_log ();
    Item item (std::string (60, 'a'));
    char whole[1000];
    ASSERT_EQ(shellexec_eval_command ("echo \"%t\" '%t'", whole, sizeof (whole), item.get ()), 0);
    const int needed = (int)strlen (whole) + 1;
    ASSERT_LT(needed, 250);
    for (int size = 1; size < 250; size++) {
        char output[300];
        memset (output, 'x', sizeof (output));
        int res = shellexec_eval_command ("echo \"%t\" '%t'", output, size, item.get ());
        EXPECT_EQ(res, size < needed ? -1 : 0) << size;
        EXPECT_EQ(std::string (output + size, sizeof (output) - size), std::string (sizeof (output) - size, 'x'));
    }
}

TEST(ShellexecTests, test_EvalCommand_FilePathNoSpecialChars_OutputsDirectory) {
    char output[_POSIX_ARG_MAX];
    playItem_t *it = pl_item_alloc ();
    pl_add_meta (it, ":URI", "/storage/music/file.mp3");
    int res = shellexec_eval_command ("%D", output, sizeof (output), (DB_playItem_t *)it);
    EXPECT_EQ(res, 0);
    EXPECT_TRUE(!strcmp (output, "'/storage/music'&"));
    pl_item_unref (it);
}

TEST(ShellexecTests, test_EvalCommand_DirectoryWithSpecialChars_OutputsDirectory) {
    char output[_POSIX_ARG_MAX];
    playItem_t *it = pl_item_alloc ();
    pl_add_meta (it, ":URI", "/storage/folder''name/file.mp3");
    int res = shellexec_eval_command ("%D", output, sizeof (output), (DB_playItem_t *)it);
    EXPECT_EQ(res, 0);
    EXPECT_TRUE(!strcmp (output, "'/storage/folder'\"'\"''\"'\"'name'&"));
    pl_item_unref (it);
}


TEST(ShellexecTests, test_System_NamesInOtherScripts_CreatesTheFiles) {
    char folder[] = "/tmp/ddb_shellexec_test_XXXXXX";
    ASSERT_TRUE(mkdtemp (folder));
    for (const char *name : { "日本語 テスト", "Привет мир" }) {
        const std::string path = std::string (folder) + "/" + name;
        const std::string command = "touch '" + path + "'";
        EXPECT_EQ(shellexec_system (command.c_str ()), 0);
        EXPECT_EQ(access (path.c_str (), F_OK), 0);
        unlink (path.c_str ());
    }
    rmdir (folder);
}

TEST(ShellexecTests, test_EvalCommand_TooLong_IsRefusedWithoutWritingPastTheBuffer) {
    char output[300];
    memset (output, 'x', sizeof (output));
    playItem_t *it = pl_item_alloc ();
    pl_add_meta (it, ":URI", ("/storage/" + std::string (200, 'a') + "/file.mp3").c_str ());
    EXPECT_EQ(shellexec_eval_command ("%D", output, 100, (DB_playItem_t *)it), -1);
    EXPECT_EQ(std::string (output + 100, sizeof (output) - 100), std::string (sizeof (output) - 100, 'x'));
    pl_item_unref (it);
}

#endif
