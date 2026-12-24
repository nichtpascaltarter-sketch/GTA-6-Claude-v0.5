// Automatic updates, built from the source of GitHub's main branch (merged pull requests only).
//
// Every build carries the commit it was made from (NT_COMMIT, src/core/version.h). After the window opens, a
// background thread asks GitHub how that commit relates to main: only when main is ahead (it has commits this build
// lacks, and this build none that main lacks) is there an update. It then lists main's new commits (the pull requests
// they merged go to the log and the main menu), downloads main's source as an archive, unpacks it with Windows'
// tar.exe and runs its build.bat at below-normal priority in <data folder>\updates\<commit>\ (MSVC through
// vswhere, else MinGW-w64 g++ from PATH or a usual folder, else the bundled compiler; build.log keeps the output).
// The bundled compiler (README: The bundled compiler) is a MinGW-w64 GCC that `build.bat bundle` appends to the exe:
// it is unpacked once with tar.exe to <data folder>\toolchain\<16 digits of its SHA-256>\, after its SHA-256 is
// checked, and every exe the updater builds gets this exe's payload (or the one build.bat bundle keeps on this
// machine) appended. The exe it builds must be an x64 program that carries the new commit; it is kept next to the
// running one as <exe>.pending with its record in <exe>.pending.json (its SHA-256 and size cover the payload too). The next start, before any window exists, checks it again and installs it: the running exe is
// renamed to <exe>.old (Windows allows that for a running program), the pending file takes its place and starts with
// the same arguments; the new build deletes <exe>.old. The main menu shows each stage (checking, downloading,
// unpacking, building with its time), then "Restart now", or the failed build with its log, or what building needs
// when no compiler (or no tar.exe, or no writable game folder) is there. A build that failed is not repeated for the
// same commit and toolchain; a newer commit on main tries again. A build without a commit ("unknown") updates to
// main's newest once. A build that is not behind main (identical, ahead of it, on another branch, or a commit GitHub
// does not know) does not update.
//
// The handover: Borderline is the game that takes Neon Tide's place. When a Borderline build is ready on this PC (its
// record, %LOCALAPPDATA%\Borderline\install.json, is written last by Borderline's own tools: update_logic.h, Successor),
// the start above goes on differently: the build is checked (every file and its size, the program's SHA-256) and starts
// in Neon Tide's place, while this process waits behind it without a window and afterwards looks for updates as usual.
// A Borderline that does not start (Windows refuses it six times in a row, or it ends with an error within its first
// minute, for a build that has never closed well here within its first ten) is noted, a message says so and Neon Tide
// starts instead; the same build is not tried again by itself, the next one is. After a later error a message says how to
// get Neon Tide. The first time, a message says what happens and how to get Neon Tide back: with Shift down at the start,
// or --neon-tide, Neon Tide starts; with Automatic Updates off it always does. The main menu offers a Borderline build that
// became ready meanwhile or did not start ("Start Borderline"). Nothing of Neon Tide is deleted.
//
// Automated runs (--autotest, --benchmark, --shot ... see automatedRun) never update, nor do --no-update and
// Settings > Gameplay > Automatic Updates Off. Network, file and build errors only go to the log and the notice.
// Test hooks: --update-url <url> asks another server instead of api.github.com and github.com (plain http only to this
// machine) and also checks during automated runs, never installing there; --update-test installs a pending update or
// else checks, downloads, builds and verifies one, without a window, and exits (0 pending or installed, 1 no update,
// 2 not built); --update-bundled builds with the bundled compiler even when another one is installed; --handover-test
// does only the handover, without messages, and exits (0 Borderline ran or runs already, 1 Neon Tide would start,
// 2 Borderline did not start). With --datadir the record is <folder>\Borderline\install.json.
#pragma once
#include <string>
#include <vector>

namespace UI {
struct MenuState;
struct MenuAction;
}

namespace Updater {
// First thing in WinMain: installs a verified build and starts it, or hands over to Borderline (true: return exitCode
// from WinMain), and runs --update-test and --handover-test. Opens the log when it does anything.
bool beforeStart(int& exitCode);
// After the window opens: the background check (logs why it is skipped)
void startCheck();
// A test run (--autotest, --benchmark, --shot ...): no updates, and no first-start setup page
bool isAutomatedRun();
// The update this start installed, for the main menu's "Updated to": the install keeps the record as
// <exe>.updated.json, and the new build's first start reads it and deletes it, whatever it holds (automated runs leave
// it alone). It counts only when it names this build's commit and, when the old build started this one, the commit
// it came from. True once, with its commit's 7 digits and its pull requests as printable lines ("#56 A setup page on
// the first start"), newest first.
struct Installed {
    std::string commit;
    std::vector<std::string> pulls;
    int commits = 0;   // the commits it brought
};
bool takeInstalled(Installed& out);
// Every menu frame, after Menus::update: fills the update notice for the next frame, follows Settings > Gameplay >
// Automatic Updates, opens the build log or the help page, and turns "Restart now" and "Start Borderline" into
// MA_QUIT_GAME (the restart follows shutdown)
void menuFrame(UI::MenuState& menu, UI::MenuAction& act);
// The game loop ended: a running check or build stops and no longer logs. True when the player chose "Restart now" or
// "Start Borderline".
bool stop();
// After shutdown, following one of the two: installs a built update and starts the game again (which then hands over)
void restart();
}  // namespace Updater
