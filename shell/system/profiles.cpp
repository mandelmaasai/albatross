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
//   profiles list       prints "user<tab>name<tab>kind<tab>picture<tab>colour<tab>role<tab>code"
//                       for each, the first made first. The kind of the picture is
//                       "icon", "image" or empty; "code" is "code" or empty
//   profiles avatar     the picture of the one who ran sudo, for the login screen:
//                       "icon", a picture and a colour, each on a line; or "image" and
//                       then a PNG; or "none"
//   profiles create     user, name, password, the password of the owner who asks
//   profiles role       user, "owner", "user" or "restricted", the owner's password
//   profiles remove     user, the owner's password; the home folder goes too
//   profiles password   present password, new password; for the one who ran sudo
//   profiles confirm    the password of the one who ran sudo; succeeds unless that
//                       profile is restricted. Asked before an update (update) and
//                       before an app from Debian (packages)
//
// The code from the phone at sign-in (totp.h), for the one who ran sudo. PAM
// asks for it (libpam-google-authenticator, see distro/package/postinst) when
// there is a file for the user in /var/lib/albatross/totp, which is root's alone:
//   profiles code-start password; prints a new secret, to show on the screen
//   profiles code-on    password, the secret, a code from the phone; prints the
//                       reserve codes. The list then ends with "code"
//   profiles code-off   password, a code from the phone or a reserve code

#include "totp.h"

#include <crypt.h>
#include <grp.h>
#include <pwd.h>
#include <shadow.h>
#include <fcntl.h>
#include <sys/file.h>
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

int create()
{
    std::string user, name, password, ownerPassword;
    if (!line(&user) || !line(&name) || !line(&password) || !line(&ownerPassword))
        return fail("The profile could not be made.");
    if (!validUser(user) || name.empty() || name.size() > 160 || !plain(name)
        || name.find_first_of(":,") != std::string::npos) {
        return fail("That name cannot be used.");
    }
    if (password.size() < shortestPassword || !plain(password))
        return fail("The password needs at least 4 characters.");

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
        || (all.empty() && !run({"/usr/sbin/adduser", user, administrators}))) {
        run({"/usr/sbin/deluser", "--remove-home", user});
        return fail("The profile could not be made.");
    }
    // Nothing left from somebody who had the name before.
    unlink(codePath(user).c_str());
    return 0;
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
    if (next.size() < shortestPassword || !plain(next))
        return fail("The password needs at least 4 characters.");
    return setPassword(user, next) ? 0 : fail("The password could not be saved.");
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
        const std::string picture((std::istreambuf_iterator<char>(std::cin)), std::istreambuf_iterator<char>());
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
        ok = run({"/usr/sbin/deluser", user, administrators});
    if (ok && isRestricted && role != "restricted")
        ok = run({"/usr/sbin/deluser", user, restrictedGroup});
    if (ok && !isOwner && role == "owner")
        ok = run({"/usr/sbin/adduser", user, administrators});
    if (ok && !isRestricted && role == "restricted")
        ok = run({"/usr/sbin/adduser", user, restrictedGroup});
    return ok ? 0 : fail("That could not be changed.");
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
    if (!run({"/usr/sbin/deluser", "--remove-home", user}))
        return fail("The profile could not be removed. Restart the computer and try again.");
    unlink(avatarPath(user, ".png").c_str());
    unlink(avatarPath(user, ".txt").c_str());
    unlink(codePath(user).c_str());
    return 0;
}

}

int main(int argc, char *argv[])
{
    const std::string command = argc == 2 ? argv[1] : "";
    if (command == "list") {
        for (const Profile &profile : profiles())
            std::printf("%s\t%s\t%s\t%s\t%s\n", profile.user.c_str(), profile.name.c_str(),
                        avatarOf(profile.user).c_str(), profile.role.c_str(),
                        codeOn(profile.user) ? "code" : "");
        return 0;
    }
    if (command != "create" && command != "password" && command != "confirm" && command != "avatar"
        && command != "role" && command != "remove" && command != "code-start"
        && command != "code-on" && command != "code-off") {
        return fail("Use: profiles list, create, role, remove, password, avatar, confirm, "
                    "code-start, code-on or code-off.");
    }
    if (geteuid() != 0)
        return fail("This has to be run as administrator.");
    if (command == "confirm")
        return confirm();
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
    return command == "create" ? create() : changePassword();
}
