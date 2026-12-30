#pragma once

#include <QStringList>

// Larger buttons in Firefox, for a finger: Albatross puts firefox/userChrome.css in
// the "chrome" folder of each of the profile's Firefox profiles, which Firefox reads
// when it starts (policies.json turns that on). A userChrome.css that somebody wrote
// themselves, without the file's first line, is left alone.
//
// It also writes a user.js with a limit of 100 MB for the pages that Firefox saves, which
// is otherwise up to a gigabyte, with the same care for one that is somebody's own, and
// the spell check languages in use (spelling.h), from Debian's dictionaries. The words
// one has added go both ways between Albatross and Firefox's own list (persdict.dat), so
// that a word added in one is right in the other.
//
// Done when Albatross starts, when a Firefox window appears, so that a Firefox
// profile made just now has it from its next start, and when the spell check
// languages or words change.
namespace FirefoxLook {

// Where Firefox keeps its profiles: ~/.mozilla/firefox, and the folder it uses when
// that does not exist, $XDG_CONFIG_HOME/mozilla/firefox.
QStringList profileRoots();

// Puts the file in each profile listed in profiles.ini under each of "roots".
// Returns how many profiles have it now.
int apply(const QStringList &roots = profileRoots());

}
