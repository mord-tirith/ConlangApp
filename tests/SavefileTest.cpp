#include "SavefileManager.hpp"
#include "SQLiteConnection.hpp"

#include <filesystem>
#include <iostream>
#include <memory>

#define CHECK(condition)                                      \
    do {                                                      \
        if (!(condition)) {                                   \
            std::cerr << "FAILED: " << #condition << '\n';    \
            return 1;                                         \
        }                                                     \
    } while (false)

int main() {
    namespace fs = std::filesystem;

    const std::string directory = "SavefileTestData";
    const std::string path = directory + "/Test.conl";
    const std::string secondPath = directory + "/Test2.conl";
    const std::string workingPath = directory + "/Working.conl";

    CHECK(fs::create_directory(directory));

    SavefileManager savefile(
        std::make_unique<SQLiteConnection>()
    );

    // Initial state
    CHECK(!savefile.isOpen());
    CHECK(!savefile.hasSavefile());
    CHECK(!savefile.save());

    // Create an untitled project
    CHECK(savefile.create(workingPath));
    CHECK(savefile.isOpen());
    CHECK(!savefile.hasSavefile());
    CHECK(!savefile.isDirty());
    CHECK(savefile.getVersion() == 1);

    CHECK(fs::exists(workingPath));
    CHECK(!fs::exists(path));

    // Refuse to create another active project
    CHECK(!savefile.create(workingPath));

    // Untitled projects cannot use ordinary save
    CHECK(!savefile.save());

    // First save
    CHECK(savefile.saveAs(path));
    CHECK(savefile.hasSavefile());
    CHECK(savefile.getSavefilePath() == path);
    CHECK(fs::exists(path));

    // Ordinary save
    CHECK(savefile.save());

    // Save As
    CHECK(savefile.saveAs(secondPath));
    CHECK(savefile.getSavefilePath() == secondPath);
    CHECK(fs::exists(path));
    CHECK(fs::exists(secondPath));

    // Close
    CHECK(savefile.close());
    CHECK(!savefile.isOpen());
    CHECK(!savefile.hasSavefile());
    CHECK(!fs::exists(workingPath));

    // Reopen
    CHECK(savefile.open(path, workingPath));
    CHECK(savefile.isOpen());
    CHECK(savefile.getVersion() == 1);
    CHECK(savefile.getSavefilePath() == path);
    CHECK(fs::exists(workingPath));

    // Save and close again
    CHECK(savefile.save());
    CHECK(savefile.close());

    // Closing twice should succeed
    CHECK(savefile.close());

    // Cleanup our test files
    fs::remove(path);
    fs::remove(secondPath);
    fs::remove(directory);

    std::cout << "All savefile tests passed!\n";

    return 0;
}