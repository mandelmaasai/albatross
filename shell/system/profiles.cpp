// The only part of Albatross that runs as administrator: it lists the profiles,
// makes and removes them and changes passwords. A profile is a user of the
// system that is a member of the group "albatross". Installed as
// /usr/libexec/albatross/profiles and run through sudo, see distro/package/sudoers.
//
// What a profile may do follows Debian's own users and groups:
//   owner        a member of "sudo", which is Debian's administrators
//   user         a user like any other
//   restricted   also a member of "albatross-restricted"; only the apps that
//                come with Albatross
// If no profile is in "sudo", as before there were roles, the first is the owner.
//
// Passwords come on standard input, one value to a line, never as arguments,
// which others on the computer can see. What is wrong is written to standard
// output.
//
//   profiles list       prints "user<tab>name<tab>kind<tab>picture<tab>colour<tab>role<tab>code
//                       <tab>encryption" for each, the first made first. The kind of the
//                       picture is "icon", "image" or empty; "code" is "code" or empty;
//                       encryption is "on", "pending" or empty. Then, for an owner,
//                       "<tab>quality": how Debian judged the password when it was
//                       last set, "fair" or "strong", or empty if not known
//
// A new password has to pass Debian's own rules for passwords (libpwquality, set
// in /etc/security/pwquality.conf), which its program pwscore checks; what is
// wrong is told in its words. Without pwscore, at least 4 characters, as before.
//   profiles avatar     the picture of the one who ran sudo, for the login screen:
//                       "icon", a picture and a colour, each on a line; or "image" and
//                       then a PNG; or "none"
//   profiles create     user, name, password, the password of the owner who asks, and
//                       then, if given, the role and "encrypt"
//   profiles role       user, "owner", "user" or "restricted", the owner's password
//   profiles remove     user, the owner's password; the home folder goes too
//   profiles reset      user, a new password, the owner's password: an owner gives
//                       another profile a new password. An encrypted profile's files
//                       are locked with the old one, so they go, and it starts over
//                       empty, to be encrypted again at its next sign-in. So do the
//                       passwords its apps saved (GNOME Keyring), for every profile
//   profiles password   present password, new password; for the one who ran sudo
//   profiles encrypt    user, "on" or "off", the password of the one who ran sudo: their
//                       own profile, or an owner's for another. Only marks it; see at-login
//   profiles confirm    the password of the one who ran sudo; succeeds unless that
//                       profile is restricted. Asked before an update (update) and
//                       before an app from Debian (packages)
//   profiles unlock     the password of the one who ran sudo; succeeds if it is
//                       right, also for a restricted profile. Opens the locked screen
//
// The code from the phone at sign-in (totp.h), for the one who ran sudo. PAM
// asks for it (libpam-google-authenticator, see distro/package/postinst) when
// there is a file for the user in /var/lib/albatross/totp, which is root's alone:
//   profiles code-start password; prints a new secret, to show on the screen
//   profiles code-on    password, the secret, a code from the phone; prints the
//                       reserve codes. The list then ends with "code"
//   profiles code-off   password, a code from the phone or a reserve code
//
// Encrypting the folder of a profile (fscrypt, part of Linux's ext4). It is locked
// with the profile's password, which only is there when it signs in, so it is done
// then: PAM runs "profiles at-login" as root once the password is known to be
// right (pam_exec, see distro/package/postinst), with the password on standard
// input. The folder is copied into a new, encrypted one, which takes its place.
// pam_fscrypt opens it at every sign-in after that, and tries to lock it as the
// session ends; files still open then keep it partly open. So when the last of
// the profile's programs has ended, systemd runs "profiles lock <uid>" as root
// (distro/package/lock.conf), which ends what is left of it and locks the folder
// for good. Whether a profile is encrypted,
// or is to be, is kept in /var/lib/albatross/encrypted, where only this writes.

#include "totp.h"

#include <cerrno>
#include <crypt.h>
#include <grp.h>
#include <pwd.h>
#include <shadow.h>
#include <fcntl.h>
#include <ftw.h>
#include <poll.h>
#include <pty.h>
#include <signal.h>
#include <sys/file.h>
#include <sys/statvfs.h>
#include <syslog.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>
#include <string>
#include <vector>

namespace {

const char *const group = "albatross";
const char *const administrators = "sudo";
const char *const restrictedGroup = "albatross-restricted";
constexpr size_t shortestPassword = 4;
// The most profiles there can be (the same as Profiles::mostProfiles).
constexpr size_t mostProfiles = 5;
// People's accounts start here in Debian; system accounts lie below.
constexpr uid_t firstPerson = 1000;
// The pictures of the profiles, which the login screen reads. Nobody but this program writes there.
const char *const avatars = "/var/lib/albatross/avatars";
// A picture is made small by Albatross, so this is a lot.
constexpr size_t largestPicture = 256 * 1024;
// The secrets behind the codes from the phone. Only root can read them; others
// can only see that there is one (the folder is 0711).
const char *const codes = "/var/lib/albatross/totp";
// Which profiles are encrypted ("on"), or are to be at their next sign-in
// ("pending"). Anybody may read it: the list shows it.
const char *const encryptedMarks = "/var/lib/albatross/encrypted";
// How Debian judged each profile's password when it was last set. Only root and
// the owners (group "sudo") may read it: which password is weak is not for all.
const char *const qualityMarks = "/var/lib/albatross/password-quality";
const char *const pwscore = "/usr/bin/pwscore";
const char *const fscrypt = "/usr/bin/fscrypt";

struct Profile
{
    std::string user;
    std::string name;
    uid_t uid;
    std::string role;
};

int fail(const std::string &problem)
{
    std::puts(problem.c_str());
    return 1;
}

std::vector<std::string> membersOf(const char *of)
{
    std::vector<std::string> members;
    if (const struct group *found = getgrnam(of)) {
        for (char **member = found->gr_mem; *member; ++member)
            members.emplace_back(*member);
    }
    return members;
}

bool among(const std::vector<std::string> &names, const std::string &name)
{
    return std::find(names.begin(), names.end(), name) != names.end();
}

// The first made has the lowest number.
std::vector<Profile> profiles()
{
    const std::vector<std::string> members = membersOf(group);
    std::vector<Profile> all;
    for (const std::string &user : members) {
        const passwd *entry = getpwnam(user.c_str());
        if (!entry || entry->pw_uid < firstPerson)
            continue;
        std::string name = entry->pw_gecos ? entry->pw_gecos : "";
        name = name.substr(0, name.find(','));
        all.push_back({user, name.empty() ? user : name, entry->pw_uid, "user"});
    }
    std::sort(all.begin(), all.end(),
              [](const Profile &a, const Profile &b) { return a.uid < b.uid; });

    const std::vector<std::string> owners = membersOf(administrators);
    const std::vector<std::string> restricted = membersOf(restrictedGroup);
    bool anyOwner = false;
    for (Profile &profile : all) {
        if (among(owners, profile.user)) {
            profile.role = "owner";
            anyOwner = true;
        } else if (among(restricted, profile.user)) {
            profile.role = "restricted";
        }
    }
    if (!anyOwner && !all.empty())
        all.front().role = "owner";
    return all;
}

// The one who ran sudo, or nobody.
const Profile *caller(const std::vector<Profile> &all)
{
    // Set by sudo.
    const char *id = std::getenv("SUDO_UID");
    const passwd *entry = id ? getpwuid(static_cast<uid_t>(std::strtoul(id, nullptr, 10)))
                             : nullptr;
    if (!entry)
        return nullptr;
    const std::string user = entry->pw_name;
    const auto found = std::find_if(all.begin(), all.end(),
                                    [&](const Profile &p) { return p.user == user; });
    return found == all.end() ? nullptr : &*found;
}

bool line(std::string *value)
{
    return static_cast<bool>(std::getline(std::cin, *value)) && value->size() < 256;
}

bool plain(const std::string &text)
{
    return std::none_of(text.begin(), text.end(), [](char c) {
        return (c >= 0 && c < 32) || c == 127;
    });
}

bool validUser(const std::string &user)
{
    if (user.empty() || user.size() > 31 || user[0] < 'a' || user[0] > 'z')
        return false;
    return std::all_of(user.begin(), user.end(), [](char c) {
        return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_';
    });
}

bool passwordIs(const std::string &user, const std::string &password)
{
    const spwd *entry = getspnam(user.c_str());
    // "!" and "*" are accounts that no password opens.
    if (!entry || !entry->sp_pwdp || entry->sp_pwdp[0] == '!' || entry->sp_pwdp[0] == '*'
        || entry->sp_pwdp[0] == '\0') {
        return false;
    }
    const char *hash = crypt(password.c_str(), entry->sp_pwdp);
    const bool right = hash && std::strcmp(hash, entry->sp_pwdp) == 0;
    // Slows down guessing.
    if (!right)
        sleep(2);
    return right;
}

// Runs one of the system's own tools, with what it is to read, if anything.
bool run(const std::vector<std::string> &command, const std::string &input = {})
{
    int pipeEnds[2];
    if (pipe(pipeEnds) != 0)
        return false;
    const pid_t child = fork();
    if (child < 0)
        return false;
    if (child == 0) {
        dup2(pipeEnds[0], STDIN_FILENO);
        close(pipeEnds[0]);
        close(pipeEnds[1]);
        // What the tool has to say does not belong in the answer.
        dup2(STDERR_FILENO, STDOUT_FILENO);
        std::vector<char *> arguments;
        for (const std::string &argument : command)
            arguments.push_back(const_cast<char *>(argument.c_str()));
        arguments.push_back(nullptr);
        char path[] = "PATH=/usr/sbin:/usr/bin:/sbin:/bin";
        char *environment[] = {path, nullptr};
        execve(arguments[0], arguments.data(), environment);
        _exit(127);
    }
    close(pipeEnds[0]);
    const bool written = input.empty()
            || write(pipeEnds[1], input.data(), input.size())
                    == static_cast<ssize_t>(input.size());
    close(pipeEnds[1]);
    int status = 0;
    return waitpid(child, &status, 0) == child && written && WIFEXITED(status)
            && WEXITSTATUS(status) == 0;
}

// Runs one of the system's own tools and gives what it wrote, or nothing if it
// failed.
bool runFor(const std::vector<std::string> &command, std::string *output)
{
    int pipeEnds[2];
    if (pipe(pipeEnds) != 0)
        return false;
    const pid_t child = fork();
    if (child < 0)
        return false;
    if (child == 0) {
        dup2(pipeEnds[1], STDOUT_FILENO);
        close(pipeEnds[0]);
        close(pipeEnds[1]);
        const int nothing = open("/dev/null", O_RDONLY);
        dup2(nothing, STDIN_FILENO);
        std::vector<char *> arguments;
        for (const std::string &argument : command)
            arguments.push_back(const_cast<char *>(argument.c_str()));
        arguments.push_back(nullptr);
        char path[] = "PATH=/usr/sbin:/usr/bin:/sbin:/bin";
        char *environment[] = {path, nullptr};
        execve(arguments[0], arguments.data(), environment);
        _exit(127);
    }
    close(pipeEnds[1]);
    output->clear();
    char buffer[4096];
    for (ssize_t got; (got = read(pipeEnds[0], buffer, sizeof buffer)) > 0;)
        output->append(buffer, static_cast<size_t>(got));
    close(pipeEnds[0]);
    int status = 0;
    return waitpid(child, &status, 0) == child && WIFEXITED(status) && WEXITSTATUS(status) == 0;
}

// Runs one of the system's own tools with what it is to read, and gives all it
// wrote, also of what went wrong. Tells whether it succeeded.
bool runWith(const std::vector<std::string> &command, const std::string &input, std::string *output)
{
    int in[2];
    int out[2];
    if (pipe(in) != 0)
        return false;
    if (pipe(out) != 0) {
        close(in[0]);
        close(in[1]);
        return false;
    }
    const pid_t child = fork();
    if (child < 0)
        return false;
    if (child == 0) {
        dup2(in[0], STDIN_FILENO);
        dup2(out[1], STDOUT_FILENO);
        dup2(out[1], STDERR_FILENO);
        close(in[0]);
        close(in[1]);
        close(out[0]);
        close(out[1]);
        std::vector<char *> arguments;
        for (const std::string &argument : command)
            arguments.push_back(const_cast<char *>(argument.c_str()));
        arguments.push_back(nullptr);
        char path[] = "PATH=/usr/sbin:/usr/bin:/sbin:/bin";
        char *environment[] = {path, nullptr};
        execve(arguments[0], arguments.data(), environment);
        _exit(127);
    }
    close(in[0]);
    close(out[1]);
    // Short, so the pipe takes it before anything is read.
    const bool written = write(in[1], input.data(), input.size()) == static_cast<ssize_t>(input.size());
    close(in[1]);
    output->clear();
    char buffer[4096];
    for (ssize_t got; (got = read(out[0], buffer, sizeof buffer)) > 0;)
        output->append(buffer, static_cast<size_t>(got));
    close(out[0]);
    int status = 0;
    return waitpid(child, &status, 0) == child && written && WIFEXITED(status)
            && WEXITSTATUS(status) == 0;
}

// Whether Debian's rules let a password be used for a user, and how good it is:
// "fair" (a score under 50 of 100) or "strong", which pwscore's own manual draws
// the line at; empty if pwscore is not there. What is wrong goes to problem.
bool passes(const std::string &password, const std::string &user, std::string *quality,
            std::string *problem)
{
    quality->clear();
    if (!plain(password)) {
        *problem = "The password cannot contain such characters.";
        return false;
    }
    if (access(pwscore, X_OK) != 0) {
        if (password.size() >= shortestPassword)
            return true;
        *problem = "The password needs at least 4 characters.";
        return false;
    }
    std::string said;
    const bool ok = runWith({pwscore, user}, password + "\n", &said);
    // The last line says it: the score, or what is wrong.
    std::istringstream lines(said);
    std::string last;
    for (std::string line; std::getline(lines, line);) {
        const size_t start = line.find_first_not_of(" \t");
        if (start != std::string::npos)
            last = line.substr(start);
    }
    if (!ok) {
        *problem = last.empty() ? "The password is too weak." : last;
        if (problem->back() != '.')
            *problem += '.';
        return false;
    }
    *quality = std::atoi(last.c_str()) < 50 ? "fair" : "strong";
    return true;
}

std::string qualityPath(const std::string &user)
{
    return std::string(qualityMarks) + "/" + user;
}

bool keep(const std::string &path, const std::string &content, mode_t mode);

// Kept for the owners only; nothing is kept when it is not known.
void markQuality(const std::string &user, const std::string &quality)
{
    unlink(qualityPath(user).c_str());
    if (quality.empty())
        return;
    const struct group *owners = getgrnam(administrators);
    if (!owners)
        return;
    mkdir("/var/lib/albatross", 0755);
    mkdir(qualityMarks, 0750);
    if (chown(qualityMarks, 0, owners->gr_gid) != 0 || chmod(qualityMarks, 0750) != 0)
        return;
    if (keep(qualityPath(user), quality + "\n", 0640)
        && chown(qualityPath(user).c_str(), 0, owners->gr_gid) != 0) {
        unlink(qualityPath(user).c_str());
    }
}

// "fair", "strong", or empty if not known or not to be read by the one who asks.
std::string qualityOf(const std::string &user)
{
    std::ifstream mark(qualityPath(user));
    std::string quality;
    std::getline(mark, quality);
    return quality == "fair" || quality == "strong" ? quality : std::string();
}

std::string codePath(const std::string &user)
{
    return std::string(codes) + "/" + user;
}

bool codeOn(const std::string &user)
{
    return access(codePath(user).c_str(), F_OK) == 0;
}

bool randomBytes(void *into, size_t size)
{
    std::ifstream source("/dev/urandom", std::ios::binary);
    return static_cast<bool>(source.read(static_cast<char *>(into),
                                         static_cast<std::streamsize>(size)));
}

bool setPassword(const std::string &user, const std::string &password)
{
    return run({"/usr/sbin/chpasswd"}, user + ":" + password + "\n");
}

std::string encryptionPath(const std::string &user)
{
    return std::string(encryptedMarks) + "/" + user;
}

// "on", "pending" or empty.
std::string encryptionOf(const std::string &user)
{
    std::ifstream mark(encryptionPath(user));
    std::string state;
    std::getline(mark, state);
    return state == "on" || state == "pending" ? state : std::string();
}

bool keep(const std::string &path, const std::string &content, mode_t mode);

bool markEncryption(const std::string &user, const std::string &state)
{
    if (state.empty())
        return unlink(encryptionPath(user).c_str()) == 0 || errno == ENOENT;
    mkdir("/var/lib/albatross", 0755);
    mkdir(encryptedMarks, 0755);
    return keep(encryptionPath(user), state + "\n", 0644);
}

int create()
{
    std::string user, name, password, ownerPassword, role, encrypt;
    if (!line(&user) || !line(&name) || !line(&password) || !line(&ownerPassword))
        return fail("The profile could not be made.");
    // Not given by those made before there were roles to choose.
    if (!line(&role) || role.empty())
        role = "user";
    line(&encrypt);
    if (role != "owner" && role != "user" && role != "restricted")
        return fail("That role cannot be chosen yet.");
    if (!validUser(user) || name.empty() || name.size() > 160 || !plain(name)
        || name.find_first_of(":,") != std::string::npos) {
        return fail("That name cannot be used.");
    }
    std::string quality, problem;
    if (!passes(password, user, &quality, &problem))
        return fail(problem);

    const std::vector<Profile> all = profiles();
    if (all.size() >= mostProfiles)
        return fail("There are already 5 profiles, which is the most.");
    if (!all.empty()) {
        // The owner who asks. The login screen is no profile, and then it is the
        // first owner's password.
        const Profile *owner = caller(all);
        if (!owner) {
            owner = &*std::find_if(all.begin(), all.end(),
                                   [](const Profile &p) { return p.role == "owner"; });
        }
        if (owner->role != "owner")
            return fail("Only an owner of the computer can do that.");
        if (!passwordIs(owner->user, ownerPassword))
            return fail("That is not the password of " + owner->name + ".");
    }
    if (getpwnam(user.c_str()) || getgrnam(user.c_str()))
        return fail("There is already a user with that name.");

    // As Debian makes its users. The password is set below.
    if (!run({"/usr/sbin/adduser", "--disabled-password", "--comment", name, user}))
        return fail("The profile could not be made.");
    const passwd *made = getpwnam(user.c_str());
    // What one profile keeps is not for the others to read. The first is the
    // owner.
    if (!made || chmod(made->pw_dir, 0700) != 0 || !setPassword(user, password)
        || !run({"/usr/sbin/adduser", user, group})
        || ((all.empty() || role == "owner") && !run({"/usr/sbin/adduser", user, administrators}))
        || (!all.empty() && role == "restricted" && !run({"/usr/sbin/adduser", user, restrictedGroup}))) {
        run({"/usr/sbin/userdel", "--remove", user});
        return fail("The profile could not be made.");
    }
    // Nothing left from somebody who had the name before.
    unlink(codePath(user).c_str());
    // Its folder is encrypted when it first signs in, with its password.
    markEncryption(user, encrypt == "encrypt" ? "pending" : "");
    markQuality(user, quality);
    return 0;
}

// Where a folder lies: the device and the folder it is mounted on.
bool mountOf(const std::string &folder, std::string *device, std::string *mountPoint,
             std::string *kind)
{
    std::string output;
    if (!runFor({"/usr/bin/findmnt", "--noheadings", "--output", "SOURCE,TARGET,FSTYPE",
                 "--target", folder},
                &output)) {
        return false;
    }
    std::istringstream words(output);
    return static_cast<bool>(words >> *device >> *mountPoint >> *kind);
}

// fscrypt can be used for the folder: the filesystem is ext4 and has the feature
// turned on, and fscrypt's own files are there. Done once, the first time.
bool fscryptReady(const std::string &folder, std::string *mountPoint)
{
    std::string device, kind;
    if (!mountOf(folder, &device, mountPoint, &kind) || kind != "ext4")
        return false;
    // Only a flag in the filesystem; nothing is encrypted by it.
    if (!run({"/usr/sbin/tune2fs", "-O", "encrypt", device}))
        return false;
    if (access("/etc/fscrypt.conf", F_OK) != 0
        && !run({fscrypt, "setup", "--force", "--quiet"})) {
        return false;
    }
    const std::string metadata = (*mountPoint == "/" ? std::string() : *mountPoint) + "/.fscrypt";
    if (access(metadata.c_str(), F_OK) != 0)
        run({fscrypt, "setup", *mountPoint, "--force", "--quiet"});
    return access(metadata.c_str(), F_OK) == 0;
}

// The name fscrypt knows the lock of the user's password by, as "/:1a2b3c4d5e6f7a8b".
std::string lockOf(const std::string &user)
{
    const passwd *entry = getpwnam(user.c_str());
    std::string device, mountPoint, kind, output;
    if (!entry || !mountOf(entry->pw_dir, &device, &mountPoint, &kind)
        || !runFor({fscrypt, "status", mountPoint}, &output)) {
        return {};
    }
    // "7626382168311a9d  No      login protector for ada"
    const std::string wanted = "login protector for " + user;
    std::istringstream lines(output);
    for (std::string row; std::getline(lines, row);) {
        if (row.size() >= wanted.size()
            && row.compare(row.size() - wanted.size(), wanted.size(), wanted) == 0) {
            return mountPoint + ":" + row.substr(0, row.find(' '));
        }
    }
    return {};
}

// What a tool wrote, to the journal, without the passwords that were typed to it,
// which the terminal showed before the tool hid them.
void tellJournal(const std::string &what, std::string output,
                 const std::vector<std::string> &secrets)
{
    for (const std::string &secret : secrets) {
        for (size_t at; !secret.empty() && (at = output.find(secret)) != std::string::npos;)
            output.replace(at, secret.size(), "…");
    }
    openlog("albatross-profiles", 0, LOG_AUTHPRIV);
    syslog(LOG_WARNING, "%s: %s", what.c_str(), output.c_str());
    closelog();
}

// fscrypt asks for the passwords on a terminal only, so it is given one. For a
// login protector it checks that the new password already is the user's, so the
// password is changed before this.
bool changeLock(const std::string &user, const std::string &present, const std::string &next)
{
    const std::string lock = lockOf(user);
    if (lock.empty()) {
        tellJournal("no fscrypt lock found for " + user, {}, {});
        return false;
    }
    int terminal = -1;
    const pid_t child = forkpty(&terminal, nullptr, nullptr, nullptr);
    if (child < 0)
        return false;
    if (child == 0) {
        const std::string protector = "--protector=" + lock;
        char *arguments[] = {const_cast<char *>(fscrypt), const_cast<char *>("metadata"),
                             const_cast<char *>("change-passphrase"),
                             const_cast<char *>(protector.c_str()), const_cast<char *>("--quiet"),
                             nullptr};
        char path[] = "PATH=/usr/sbin:/usr/bin:/sbin:/bin";
        char *environment[] = {path, nullptr};
        execve(fscrypt, arguments, environment);
        _exit(127);
    }
    // The old one, the new one, and the new one again if it asks for that.
    const std::string answers = present + "\n" + next + "\n" + next + "\n";
    const bool written = write(terminal, answers.data(), answers.size())
            == static_cast<ssize_t>(answers.size());
    // What it writes is read, so that it never waits for room; at most half a
    // minute.
    char buffer[1024];
    std::string said;
    const time_t until = std::time(nullptr) + 30;
    for (;;) {
        pollfd waiting{terminal, POLLIN, 0};
        if (std::time(nullptr) > until) {
            kill(child, SIGKILL);
            said += " (stopped after 30 seconds)";
            break;
        }
        if (poll(&waiting, 1, 1000) > 0) {
            const ssize_t got = read(terminal, buffer, sizeof buffer);
            if (got <= 0)
                break;
            said.append(buffer, static_cast<size_t>(got));
        }
    }
    close(terminal);
    int status = 0;
    const bool done = waitpid(child, &status, 0) == child && written && WIFEXITED(status)
            && WEXITSTATUS(status) == 0;
    if (!done)
        tellJournal("fscrypt could not change the lock of " + user, said, {present, next});
    return done;
}

int changePassword()
{
    // Only one's own password can be changed.
    const std::vector<Profile> all = profiles();
    const Profile *own = caller(all);
    if (!own)
        return fail("No profile is logged in.");
    const std::string user = own->user;

    std::string present, next;
    if (!line(&present) || !line(&next))
        return fail("The password could not be saved.");
    if (!passwordIs(user, present))
        return fail("The present password is wrong.");
    std::string quality, problem;
    if (!passes(next, user, &quality, &problem))
        return fail(problem);
    if (!setPassword(user, next))
        return fail("The password could not be saved.");
    // An encrypted folder is locked with the password, and the two must never
    // differ, or it could not be opened. fscrypt only takes a new password that
    // already is the user's, so the lock follows; if it cannot, the old password
    // is put back.
    if (encryptionOf(user) == "on" && !changeLock(user, present, next)) {
        setPassword(user, present);
        return fail("The password could not be saved. Nothing was changed.");
    }
    markQuality(user, quality);
    return 0;
}

std::string avatarPath(const std::string &user, const char *ending)
{
    return std::string(avatars) + "/" + user + ending;
}

// What the picture of a profile is, as it is listed: kind, picture and colour.
std::string avatarOf(const std::string &user)
{
    if (access(avatarPath(user, ".png").c_str(), R_OK) == 0)
        return "image\t\t";
    std::ifstream spec(avatarPath(user, ".txt"));
    std::string kind, glyph, tint;
    if (spec && std::getline(spec, kind) && std::getline(spec, glyph) && std::getline(spec, tint)
        && kind == "icon") {
        return kind + "\t" + glyph + "\t" + tint;
    }
    return "\t\t";
}

bool onlyLetters(const std::string &text)
{
    return !text.empty() && text.size() <= 16
           && std::all_of(text.begin(), text.end(), [](char c) { return c >= 'a' && c <= 'z'; });
}

bool colour(const std::string &text)
{
    return text.size() == 7 && text[0] == '#'
           && std::all_of(text.begin() + 1, text.end(), [](char c) { return std::isxdigit(static_cast<unsigned char>(c)); });
}

// Written whole or not at all, and readable by the login screen.
bool keep(const std::string &path, const std::string &content, mode_t mode = 0644)
{
    const std::string temporary = path + ".new";
    const int file = open(temporary.c_str(), O_WRONLY | O_CREAT | O_TRUNC | O_NOFOLLOW, mode);
    if (file < 0)
        return false;
    const bool written = write(file, content.data(), content.size()) == static_cast<ssize_t>(content.size());
    close(file);
    if (!written || chmod(temporary.c_str(), mode) != 0 || rename(temporary.c_str(), path.c_str()) != 0) {
        unlink(temporary.c_str());
        return false;
    }
    return true;
}

int changeAvatar()
{
    // Only one's own picture can be changed.
    const std::vector<Profile> all = profiles();
    const Profile *own = caller(all);
    if (!own)
        return fail("No profile is logged in.");
    const std::string user = own->user;

    std::string kind;
    if (!line(&kind))
        return fail("The picture could not be saved.");
    mkdir("/var/lib/albatross", 0755);
    mkdir(avatars, 0755);

    if (kind == "none") {
        unlink(avatarPath(user, ".png").c_str());
        unlink(avatarPath(user, ".txt").c_str());
        return 0;
    }
    if (kind == "icon") {
        std::string glyph, tint;
        if (!line(&glyph) || !line(&tint) || !onlyLetters(glyph) || !colour(tint))
            return fail("That picture cannot be used.");
        if (!keep(avatarPath(user, ".txt"), "icon\n" + glyph + "\n" + tint + "\n"))
            return fail("The picture could not be saved.");
        unlink(avatarPath(user, ".png").c_str());
        return 0;
    }
    if (kind == "image") {
        // At most one byte more than may be used, so that a larger picture is
        // told apart without reading all of it as administrator.
        std::string picture(largestPicture + 1, '\0');
        std::cin.read(picture.data(), static_cast<std::streamsize>(picture.size()));
        picture.resize(static_cast<size_t>(std::cin.gcount()));
        if (picture.size() > largestPicture || picture.compare(0, 8, "\x89PNG\r\n\x1a\n") != 0)
            return fail("That picture cannot be used.");
        if (!keep(avatarPath(user, ".png"), picture))
            return fail("The picture could not be saved.");
        unlink(avatarPath(user, ".txt").c_str());
        return 0;
    }
    return fail("That picture cannot be used.");
}

// Asks for the password of the one who ran sudo and gives their user name, or an
// empty one after telling what is wrong.
std::string ownWithPassword()
{
    const std::vector<Profile> all = profiles();
    const Profile *own = caller(all);
    std::string password;
    if (!own)
        fail("No profile is logged in.");
    else if (!line(&password) || !passwordIs(own->user, password))
        fail("Wrong password.");
    else
        return own->user;
    return {};
}

int startCode()
{
    const std::string user = ownWithPassword();
    if (user.empty())
        return 1;
    if (codeOn(user))
        return fail("The phone code is already on.");
    std::vector<std::uint8_t> secret(totp::secretBytes);
    if (!randomBytes(secret.data(), secret.size()))
        return fail("The phone code could not be turned on.");
    std::puts(totp::toBase32(secret).c_str());
    return 0;
}

int turnCodeOn()
{
    const std::string user = ownWithPassword();
    if (user.empty())
        return 1;
    // Never in place of one that is there: that is taken away with its code.
    if (codeOn(user))
        return fail("The phone code is already on.");
    std::string secret, code;
    const std::string failed = "The phone code could not be turned on.";
    if (!line(&secret) || !line(&code)
        || totp::fromBase32(secret).size() != totp::secretBytes) {
        return fail(failed);
    }
    // Before it is asked for at sign-in, the phone has to show that it has it.
    if (!totp::matches(secret, code, std::time(nullptr)))
        return fail("That code is not right. Check that the clocks of the phone and the computer are right.");

    // As libpam-google-authenticator keeps it: the secret, what it is to do, and
    // the reserve codes. Three tries in half a minute, and no code twice.
    std::string content = secret + "\n\" RATE_LIMIT 3 30\n\" DISALLOW_REUSE\n\" TOTP_AUTH\n";
    std::string reserve;
    for (int i = 0; i < totp::reserveCodes; ++i) {
        std::uint32_t random = 0;
        if (!randomBytes(&random, sizeof random))
            return fail(failed);
        // Eight digits, never starting with 0.
        const std::string one = std::to_string(10000000u + random % 90000000u) + "\n";
        content += one;
        reserve += one;
    }
    mkdir("/var/lib/albatross", 0755);
    mkdir(codes, 0711);
    if (chmod(codes, 0711) != 0 || !keep(codePath(user), content, 0400))
        return fail(failed);
    std::fputs(reserve.c_str(), stdout);
    return 0;
}

int turnCodeOff()
{
    const std::string user = ownWithPassword();
    if (user.empty())
        return 1;
    std::string code;
    if (!line(&code))
        return fail("Enter the code from your phone.");
    const int file = open(codePath(user).c_str(), O_RDONLY | O_NOFOLLOW);
    if (file < 0)
        return fail("The phone code is not on.");
    // One guess at a time.
    flock(file, LOCK_EX);
    std::ifstream kept(codePath(user));
    std::string secret, one;
    std::getline(kept, secret);
    bool right = totp::matches(secret, code, std::time(nullptr));
    const std::string typed = totp::digits(code);
    while (!right && std::getline(kept, one))
        right = typed.size() == 8 && one == typed;
    if (!right) {
        sleep(2);
        close(file);
        return fail("That code is not right.");
    }
    const bool removed = unlink(codePath(user).c_str()) == 0;
    close(file);
    return removed ? 0 : fail("The phone code could not be turned off.");
}

// Marks a profile to be encrypted at its next sign-in, or no longer.
int setEncryption()
{
    std::string wanted, state, password;
    if (!line(&wanted) || !line(&state) || (state != "on" && state != "off"))
        return fail("That could not be changed.");
    const std::vector<Profile> all = profiles();
    const Profile *asking = caller(all);
    if (!asking)
        return fail("No profile is logged in.");
    if (std::none_of(all.begin(), all.end(), [&](const Profile &p) { return p.user == wanted; }))
        return fail("There is no such profile.");
    if (wanted != asking->user && asking->role != "owner")
        return fail("Only an owner of the computer can do that.");
    if (!line(&password) || !passwordIs(asking->user, password))
        return fail("Wrong password.");
    const std::string now = encryptionOf(wanted);
    if (state == "off" && now == "on")
        return fail("Encryption cannot be turned off.");
    if (state == "on" && now == "on")
        return 0;
    return markEncryption(wanted, state == "on" ? "pending" : "")
            ? 0 : fail("That could not be changed.");
}

long long taken = 0;

int count(const char *, const struct stat *info, int kind, FTW *)
{
    if (kind == FTW_F)
        taken += static_cast<long long>(info->st_blocks) * 512;
    return 0;
}

// The folder of the profile, copied into an encrypted one that then takes its
// place. Anything that goes wrong leaves the folder as it was.
bool encryptHome(const std::string &user, const std::string &password)
{
    const passwd *entry = getpwnam(user.c_str());
    if (!entry || !entry->pw_dir || entry->pw_dir[0] != '/')
        return false;
    const std::string home = entry->pw_dir;
    const std::string fresh = home + ".encrypting";
    const std::string old = home + ".unencrypted";
    std::string mountPoint;
    if (!fscryptReady(home, &mountPoint))
        return false;

    // Room for a copy, and some to spare.
    taken = 0;
    nftw(home.c_str(), count, 32, FTW_PHYS | FTW_MOUNT);
    struct statvfs room{};
    if (statvfs(home.c_str(), &room) != 0
        || static_cast<long long>(room.f_bavail) * static_cast<long long>(room.f_frsize)
                   < taken + 512LL * 1024 * 1024) {
        return false;
    }

    run({"/bin/rm", "-rf", fresh});
    if (mkdir(fresh.c_str(), 0700) != 0 || chown(fresh.c_str(), entry->pw_uid, entry->pw_gid) != 0)
        return false;
    // Locked with the password the profile signs in with (pam_fscrypt opens it).
    // The password comes on standard input, without a line break.
    if (!run({fscrypt, "encrypt", fresh, "--source=pam_passphrase", "--user=" + user, "--quiet",
              "--no-recovery"},
             password)
        || !run({"/bin/cp", "-a", home + "/.", fresh})) {
        run({"/bin/rm", "-rf", fresh});
        return false;
    }
    if (rename(home.c_str(), old.c_str()) != 0) {
        run({"/bin/rm", "-rf", fresh});
        return false;
    }
    if (rename(fresh.c_str(), home.c_str()) != 0) {
        rename(old.c_str(), home.c_str());
        run({"/bin/rm", "-rf", fresh});
        return false;
    }
    run({"/bin/rm", "-rf", old});
    return true;
}

// Run by PAM as root when a profile signs in, once its password is known to be
// right: encrypts its folder if that is wanted. Never keeps anybody out.
int atLogin()
{
    const char *type = std::getenv("PAM_TYPE");
    const char *user = std::getenv("PAM_USER");
    if (!type || std::strcmp(type, "auth") != 0 || !user || encryptionOf(user) != "pending")
        return 0;
    // pam_exec ends the password with a zero.
    std::string password;
    std::getline(std::cin, password, '\0');
    const std::vector<Profile> all = profiles();
    if (std::none_of(all.begin(), all.end(), [&](const Profile &p) { return p.user == user; })
        || !passwordIs(user, password)) {
        return 0;
    }
    // Not while the profile is signed in somewhere else, with its files open.
    std::string sessions;
    if (runFor({"/usr/bin/loginctl", "--no-legend", "list-sessions"}, &sessions)) {
        std::istringstream rows(sessions);
        for (std::string row; std::getline(rows, row);) {
            std::istringstream words(row);
            std::string session, uid, name;
            if (words >> session >> uid >> name && name == user)
                return 0;
        }
    }
    if (encryptHome(user, password))
        markEncryption(user, "on");
    else
        std::fprintf(stderr, "albatross: the folder of %s could not be encrypted\n", user);
    return 0;
}

// Run by systemd as root once a profile has no session left: what it left running
// is ended, so that no file is open, and its encrypted folder is locked. Never
// fails: there may be nothing to do.
int lockAfter(const std::string &uid)
{
    char *end = nullptr;
    const unsigned long number = std::strtoul(uid.c_str(), &end, 10);
    const passwd *entry = end && *end == '\0' && !uid.empty()
            ? getpwuid(static_cast<uid_t>(number)) : nullptr;
    if (!entry || entry->pw_uid < firstPerson || !entry->pw_dir)
        return 0;
    const std::string user = entry->pw_name;
    const std::vector<Profile> all = profiles();
    if (std::none_of(all.begin(), all.end(), [&](const Profile &p) { return p.user == user; })
        || encryptionOf(user) != "on") {
        return 0;
    }
    // There is no session of it left, so what still runs was left behind.
    run({"/usr/bin/pkill", "--signal", "KILL", "--uid", std::to_string(entry->pw_uid)});
    // A moment for them to be gone and their files closed.
    for (int i = 0; i < 20; ++i) {
        if (!run({"/usr/bin/pgrep", "--uid", std::to_string(entry->pw_uid)}))
            break;
        usleep(100000);
    }
    // For every user who opened it: only root can do that.
    run({fscrypt, "lock", entry->pw_dir, "--all-users", "--quiet"});
    return 0;
}

// What concerns the whole computer, which a restricted profile may not touch.
int confirm()
{
    const std::vector<Profile> all = profiles();
    const Profile *own = caller(all);
    if (!own)
        return fail("No profile is logged in.");
    if (own->role == "restricted")
        return fail("This profile is not allowed to do that.");
    std::string password;
    if (!line(&password) || !passwordIs(own->user, password))
        return fail("Wrong password.");
    return 0;
}

// An owner handles the other profiles, never their own, so that there is always
// an owner left. Reads the password last; gives the one to change, or an empty
// name after telling what is wrong.
std::string otherProfile(const std::vector<Profile> &all, const std::string &user,
                         std::string *asking)
{
    const Profile *owner = caller(all);
    std::string password;
    if (!owner || owner->role != "owner") {
        fail("Only an owner of the computer can do that.");
    } else if (!line(&password) || !passwordIs(owner->user, password)) {
        fail("Wrong password.");
    } else if (user == owner->user) {
        fail("You cannot do that to your own profile.");
    } else if (std::none_of(all.begin(), all.end(),
                            [&](const Profile &p) { return p.user == user; })) {
        fail("There is no such profile.");
    } else {
        *asking = owner->user;
        return user;
    }
    return {};
}

// Takes effect the next time the profile logs in.
int changeRole()
{
    std::string wanted, role, asking;
    if (!line(&wanted) || !line(&role)
        || (role != "owner" && role != "user" && role != "restricted")) {
        return fail("That could not be changed.");
    }
    const std::vector<Profile> all = profiles();
    const std::string user = otherProfile(all, wanted, &asking);
    if (user.empty())
        return 1;
    const bool isOwner = among(membersOf(administrators), user);
    const bool isRestricted = among(membersOf(restrictedGroup), user);
    bool ok = true;
    // The one who asks may be the owner only by being first, and has to stay one.
    if (!among(membersOf(administrators), asking))
        ok = run({"/usr/sbin/adduser", asking, administrators});
    if (ok && isOwner && role != "owner")
        ok = run({"/usr/bin/gpasswd", "--delete", user, administrators});
    if (ok && isRestricted && role != "restricted")
        ok = run({"/usr/bin/gpasswd", "--delete", user, restrictedGroup});
    if (ok && !isOwner && role == "owner")
        ok = run({"/usr/sbin/adduser", user, administrators});
    if (ok && !isRestricted && role == "restricted")
        ok = run({"/usr/sbin/adduser", user, restrictedGroup});
    return ok ? 0 : fail("That could not be changed.");
}

// fscrypt's lock of the user's password, which is of no use without its folder.
void forgetLock(const std::string &user)
{
    const std::string lock = lockOf(user);
    if (!lock.empty())
        run({fscrypt, "metadata", "destroy", "--protector=" + lock, "--force", "--quiet"});
}

// The passwords that apps saved (GNOME Keyring) are locked with the old password,
// which is forgotten, so they go; a new keyring is made at the next sign-in. Removed
// as the profile itself, never as root: the folders are the profile's own, and a link
// among them must not lead root to remove anything else.
void forgetKeyrings(const std::string &user)
{
    const passwd *entry = getpwnam(user.c_str());
    if (!entry || !entry->pw_dir || entry->pw_dir[0] != '/')
        return;
    const std::string keyrings = std::string(entry->pw_dir) + "/.local/share/keyrings";
    struct stat info {};
    if (lstat(keyrings.c_str(), &info) != 0)
        return;
    run({"/usr/sbin/runuser", "-u", user, "--", "/bin/rm", "-rf", "--", keyrings});
}

// An owner gives another profile a new password.
int resetPassword()
{
    std::string wanted, next, asking;
    if (!line(&wanted) || !line(&next))
        return fail("The password could not be saved.");
    if (!validUser(wanted))
        return fail("The password could not be saved.");
    std::string quality, problem;
    if (!passes(next, wanted, &quality, &problem))
        return fail(problem);
    const std::vector<Profile> all = profiles();
    const std::string user = otherProfile(all, wanted, &asking);
    if (user.empty())
        return 1;
    if (encryptionOf(user) == "on") {
        // The files are locked with the password that is forgotten: they cannot be
        // opened again. The profile starts over with an empty folder.
        const passwd *entry = getpwnam(user.c_str());
        if (!entry || !entry->pw_dir || entry->pw_dir[0] != '/')
            return fail("The password could not be saved.");
        const std::string home = entry->pw_dir;
        const uid_t uid = entry->pw_uid;
        const gid_t gid = entry->pw_gid;
        run({"/usr/bin/loginctl", "terminate-user", user});
        run({"/usr/bin/pkill", "--signal", "KILL", "--uid", std::to_string(uid)});
        forgetLock(user);
        if (!run({"/bin/rm", "-rf", home}) || mkdir(home.c_str(), 0700) != 0
            || !run({"/bin/cp", "-a", "/etc/skel/.", home})
            || !run({"/bin/chown", "-R", std::to_string(uid) + ":" + std::to_string(gid), home})
            || chmod(home.c_str(), 0700) != 0) {
            return fail("The profile could not be emptied. Restart the computer and try again.");
        }
        markEncryption(user, "pending");
    }
    if (!setPassword(user, next))
        return fail("The password could not be saved.");
    forgetKeyrings(user);
    markQuality(user, quality);
    return 0;
}

int removeProfile()
{
    std::string wanted, asking;
    if (!line(&wanted))
        return fail("The profile could not be removed.");
    const std::vector<Profile> all = profiles();
    const std::string user = otherProfile(all, wanted, &asking);
    if (user.empty())
        return 1;
    if (!among(membersOf(administrators), asking)
        && !run({"/usr/sbin/adduser", asking, administrators})) {
        return fail("The profile could not be removed.");
    }
    // What the profile left running would keep it from being removed. There may
    // be nothing, which is fine.
    run({"/usr/bin/loginctl", "terminate-user", user});
    // A later profile could get the same number, and fscrypt would take this lock
    // for its own.
    forgetLock(user);
    // userdel from passwd, not deluser: its --remove-home needs all of perl.
    // The profile's own group goes with it.
    if (!run({"/usr/sbin/userdel", "--remove", user}))
        return fail("The profile could not be removed. Restart the computer and try again.");
    unlink(avatarPath(user, ".png").c_str());
    unlink(avatarPath(user, ".txt").c_str());
    unlink(codePath(user).c_str());
    markEncryption(user, "");
    markQuality(user, "");
    return 0;
}

}

int main(int argc, char *argv[])
{
    const std::string command = argc >= 2 ? argv[1] : "";
    // "lock" alone is given what it is about, the user's number, as systemd names it.
    if (command == "lock" && argc == 3) {
        if (geteuid() != 0)
            return fail("This has to be run as administrator.");
        return lockAfter(argv[2]);
    }
    if (argc != 2)
        return fail("Use: profiles list, create, role, remove, password, avatar, confirm, "
                    "unlock, encrypt, at-login, lock, reset, code-start, code-on or code-off.");
    if (command == "list") {
        for (const Profile &profile : profiles())
            std::printf("%s\t%s\t%s\t%s\t%s\t%s\t%s\n", profile.user.c_str(), profile.name.c_str(),
                        avatarOf(profile.user).c_str(), profile.role.c_str(),
                        codeOn(profile.user) ? "code" : "", encryptionOf(profile.user).c_str(),
                        qualityOf(profile.user).c_str());
        return 0;
    }
    if (command != "create" && command != "password" && command != "confirm" && command != "avatar"
        && command != "role" && command != "remove" && command != "code-start"
        && command != "code-on" && command != "code-off" && command != "encrypt"
        && command != "at-login" && command != "reset" && command != "unlock") {
        return fail("Use: profiles list, create, role, remove, password, avatar, confirm, "
                    "unlock, encrypt, at-login, lock, reset, code-start, code-on or code-off.");
    }
    if (geteuid() != 0)
        return fail("This has to be run as administrator.");
    if (command == "confirm")
        return confirm();
    // Only one's own password, and only whether it is right: ownWithPassword()
    // waits a moment after a wrong one, which slows down guessing.
    if (command == "unlock")
        return ownWithPassword().empty() ? 1 : 0;
    if (command == "avatar")
        return changeAvatar();
    if (command == "role")
        return changeRole();
    if (command == "remove")
        return removeProfile();
    if (command == "code-start")
        return startCode();
    if (command == "code-on")
        return turnCodeOn();
    if (command == "code-off")
        return turnCodeOff();
    if (command == "encrypt")
        return setEncryption();
    if (command == "reset")
        return resetPassword();
    if (command == "at-login")
        return atLogin();
    return command == "create" ? create() : changePassword();
}
