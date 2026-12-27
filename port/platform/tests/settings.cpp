#include "test.h"
#include "../settings.h"
#include "../system.h"
#include <stdio.h>

using namespace platform;

static std::string text_of(const std::string &path)
{
    std::string text;
    if (FILE *file = os::open_stream(path, "rb")) {
        int c;
        while ((c = fgetc(file)) != EOF)
            text += (char)c;
        fclose(file);
    }
    return text;
}

void test_settings()
{
    std::string path = test_directory + "/settings.ini";
    CHECK(settings_start(path) && text_of(path).empty());
    Setting value;
    CHECK(!read_setting(Root::Player, "Sound", "Rate", &value));
    CHECK(write_number(Root::Player, "Sound", "Rate", 4294967295u));
    CHECK(write_text(Root::Player, "Graphics\\Default", "Renderer", "a \"b\" = c; "));
    CHECK(write_text(Root::Player, "sound\\", "RATE", ""));
    CHECK(write_number(Root::Player, "SOUND", "rate", 7));
    CHECK(text_of(path) == "[Sound]\nRate=7\n[Graphics\\Default]\nRenderer=\"a \"b\" = c; \"\n");
    CHECK(!write_text(Root::Player, "Sound", "x", "two\nlines"));
    CHECK(!write_number(Root::Player, "Sound", "a=b", 1) && !write_number(Root::Player, "", "a", 1));

    // What's written by hand, and stays
    std::string mine = "; mine\r\n\n[ Sound ]\nRate = 0x10\nodd line\nName=\"x\"\nBad=12z\n\n[Empty]\n";
    FILE *file = os::open_stream(path, "wb");
    fputs(mine.c_str(), file);
    fclose(file);
    CHECK(settings_start(path));
    CHECK(read_setting(Root::Player, "Sound", "Rate", &value) && !value.is_text && value.number == 16);
    CHECK(read_setting(Root::Player, "/sound/", "name", &value) && value.is_text && value.text == "x");
    CHECK(!read_setting(Root::Player, "Sound", "Bad", &value));
    CHECK(setting_names(Root::Player, "Sound").size() == 2);
    CHECK(has_key(Root::Player, "empty") && !has_key(Root::Player, "Emp"));
    CHECK(write_number(Root::Player, "Sound", "New", 1));
    std::string text = text_of(path);
    CHECK(text.find("; mine\n") == 0 && text.find("odd line\n") != std::string::npos);
    CHECK(text.find("Bad=12z\nNew=1\n\n[Empty]\n") != std::string::npos);

    CHECK(make_key(Root::Player, "A\\B\\C") && has_key(Root::Player, "a\\b"));
    CHECK(keys_below(Root::Player, "a").size() == 1 && keys_below(Root::Player, "a")[0] == "B");
    CHECK(keys_below(Root::Player, "").size() == 3);
    CHECK(settings_start(path) && has_key(Root::Player, "A\\B\\C"));

    // The machine's are apart, and not in the file
    CHECK(write_text(Root::Machine, "Paths", "Data", "G:\\"));
    CHECK(read_setting(Root::Machine, "PATHS", "data", &value) && value.text == "G:\\");
    CHECK(!read_setting(Root::Player, "Paths", "Data", &value));
    CHECK(text_of(path).find("Paths") == std::string::npos);
}
