#pragma once

#include <QString>

// GNOME Keyring, where apps keep the passwords and sign-ins they save. It is locked
// with the profile's password and opened at sign-in (pam_gnome_keyring), so the two
// must stay the same: when the password changes, the keyring's changes with it.
namespace Keyring {

// Gives the login keyring the new password. False if there is no keyring to change,
// or it would not; then it asks for the old password the next time it is opened.
bool follow(const QString &present, const QString &next);

}
