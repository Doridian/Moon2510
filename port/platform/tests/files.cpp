#include "test.h"
#include "../files.h"
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

using namespace platform;

static void put(const std::string &path, const char *text)
{
    FILE *file = fopen(path.c_str(), "wb");
    CHECK(file);
    if (file) {
        fputs(text, file);
        fclose(file);
    }
}

void test_files()
{
    std::string install = test_directory + "/install", user = test_directory + "/a/user";
    CHECK(!files_start(install, user));
    mkdir(install.c_str(), 0777);
    mkdir((install + "/Data").c_str(), 0777);
    mkdir((install + "/Data/Sub").c_str(), 0777);
    put(install + "/Data/One.txt", "one!");
    put(install + "/Data/_two.TXT", "2");
    put(install + "/Data/a.txt", "a");
    CHECK(files_start(install + "/", user));

    // What comes with the port: read, never written, and nowhere if it isn't there
    CHECK(native_path("P:\\Sub").empty());
    files_of_port(install + "/Data/");
    CHECK(native_path("p:\\ONE.txt") == install + "/Data/One.txt");
    CHECK(!make_directory("P:\\New") && !delete_file("P:\\One.txt"));
    files_of_port(install + "/none");
    CHECK(native_path("P:\\One.txt").empty());

    CHECK(native_path("g:\\DATA/one.TXT") == install + "/Data/One.txt");
    CHECK(native_path("G:\\data\\..\\x").empty());
    CHECK(native_path("C:\\x").empty() && native_path("x").empty() && native_path("").empty());
    CHECK(native_path("G:data").empty());
    CHECK(native_path("G:\\.\\data\\\\New") == install + "/Data/New");

    FileInfo info;
    CHECK(file_info("G:\\data\\ONE.txt", &info));
    CHECK(info.name == "One.txt" && info.size == 4 && !info.directory);
    CHECK(info.written > 130000000000000000);       // after 2012
    CHECK(!file_info("G:\\data\\none", &info));
    std::vector<FileInfo> entries;
    CHECK(list_directory("G:\\data\\", &entries));
    CHECK(entries.size() == 4);
    if (entries.size() == 4)
        // "_" is after the letters, as they are made capitals
        CHECK(entries[0].name == "a.txt" && entries[1].name == "One.txt"
              && entries[2].name == "Sub" && entries[2].directory && entries[3].name == "_two.TXT");
    CHECK(!list_directory("G:\\none", &entries) && !list_directory("G:\\data\\one.txt", &entries));

    // The install isn't written
    File file;
    CHECK(!file.open("G:\\data\\one.txt", File::Write) && !file.open("G:\\new", File::Change));
    CHECK(!delete_file("G:\\data\\one.txt") && !make_directory("G:\\new"));
    CHECK(!copy_file("G:\\data\\one.txt", "G:\\data\\copy"));
    CHECK(!remove_directory("U:\\"));

    CHECK(make_directory("U:\\Players") && !make_directory("U:\\players"));
    CHECK(!make_directory("U:\\none\\below"));
    CHECK(copy_file("G:\\data\\one.txt", "U:\\players\\Copy.txt"));
    FileInfo copy;
    CHECK(file_info("U:\\PLAYERS\\copy.TXT", &copy) && copy.size == 4);
    CHECK(file_info("G:\\data\\one.txt", &info) && copy.written == info.written);

    CHECK(file.open("U:\\players\\copy.txt", File::Change));
    CHECK(file.size() == 4 && file.seek(0, SEEK_END) == 4 && file.write("more", 4));
    CHECK(file.flush() && file.seek(-6, SEEK_CUR) == 2);
    char text[16] = {};
    CHECK(file.read(text, 16) == 6 && !strcmp(text, "e!more") && file.read(text, 16) == 0);
    CHECK(file.close() && !file.is_open());
    // Written anew: the old one stays until the new one is closed whole
    CHECK(file.open("U:\\players\\copy.txt", File::Write) && file.size() == 0);
    CHECK(file.write("half", 4));
    CHECK(file_info("U:\\players\\copy.txt", &info) && info.size == 8);
    CHECK(list_directory("U:\\players", &entries) && entries.size() == 1);
    file.give_up();
    GivenUp note;
    CHECK(!take_given_up(&note));
    CHECK(!file.close());
    CHECK(take_given_up(&note) && note.name == "Copy.txt" && note.left == GivenUp::OldOne && !take_given_up(&note));
    CHECK(file_info("U:\\players\\copy.txt", &info) && info.size == 8);
    CHECK(file.open("U:\\players\\COPY.txt", File::Write) && file.write("new", 3) && file.close());
    CHECK(file_info("U:\\players\\copy.txt", &info) && info.size == 3 && info.name == "Copy.txt");
    // Two that belong together: both or none, and read as the new ones already
    for (int whole = 0; whole < 2; whole++) {
        files_together();
        CHECK(file.open("U:\\players\\copy.txt", File::Write) && file.write("first", 5) && file.close());
        CHECK(file_info("U:\\players\\copy.txt", &info) && info.size == 5);
        CHECK(file.open("U:\\players\\copy.txt", File::Read) && file.size() == 5 && file.close());
        CHECK(file.open("U:\\players\\second", File::Write) && file.write("2", 1));
        if (!whole)
            file.give_up();
        CHECK(file.close() == (whole == 1) && !take_given_up(&note) && files_placed() == (whole == 1));
        // Told of once for both
        CHECK(take_given_up(&note) == !whole && !take_given_up(&note));
        CHECK(note.name == "Copy.txt" && note.left == GivenUp::OldOne);
        CHECK(file_info("U:\\players\\copy.txt", &info) && info.size == (whole ? 5 : 3));
        CHECK(file_info("U:\\players\\second", &info) == (whole == 1));
    }
    CHECK(delete_file("U:\\players\\second"));
    // The only one of them there is fails; then the second has its place taken
    files_together();
    CHECK(file.open("U:\\players\\second.mis", File::Write));
    file.give_up();
    CHECK(!file.close() && !files_placed());
    CHECK(take_given_up(&note) && note.name == "second.mis" && note.left == GivenUp::NoneBefore && !take_given_up(&note));
    files_together();
    CHECK(file.open("U:\\players\\copy.txt", File::Write) && file.write("first", 5) && file.close());
    CHECK(file.open("U:\\players\\second", File::Write) && file.write("2", 1) && file.close());
    CHECK(make_directory("U:\\players\\second") && !files_placed());
    CHECK(take_given_up(&note) && note.left == GivenUp::Half && !take_given_up(&note));
    CHECK(remove_directory("U:\\players\\second"));
    CHECK(list_directory("U:\\players", &entries) && entries.size() == 1);
    CHECK(!remove_directory("U:\\players"));
    CHECK(delete_file("U:\\players\\COPY.txt") && remove_directory("U:\\PLAYERS"));
    CHECK(!file.open("U:\\players\\copy.txt", File::Read));
}
