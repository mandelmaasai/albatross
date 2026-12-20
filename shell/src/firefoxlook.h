#pragma once

#include <QStringList>

// Larger buttons in Firefox, for a finger: Albatross puts firefox/userChrome.css in
// the "chrome" folder of each of the profile's Firefox profiles, which Firefox reads
// when it starts (policies.json turns that on). A userChrome.css that somebody wrote
// themselves, without the file's first line, is left alone.
//
// Done when Albatross starts and when a Firefox window appears, so that a Firefox
// profile made just now has it from its next start.
namespace FirefoxLook {

// Where Firefox keeps its profiles: ~/.mozilla/firefox, and the folder it uses when
// that does not exist, $XDG_CONFIG_HOME/mozilla/firefox.
QStringList profileRoots();

// Puts the file in each profile listed in profiles.ini under each of "roots".
// Returns how many profiles have it now.
int apply(const QStringList &roots = profileRoots());

}
