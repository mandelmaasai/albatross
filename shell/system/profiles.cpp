// The only part of Albatross that runs as administrator: it lists the profiles,
// makes new ones and changes passwords. A profile is a user of the system that
// is a member of the group "albatross". Installed as /usr/libexec/albatross/profiles
// and run through sudo, see distro/package/sudoers.
//
// Passwords come on standard input, one value to a line, never as arguments,
// which others on the computer can see. What is wrong is written to standard
// output.
//
//   profiles list       prints "user<tab>name" for each, the owner first
//   profiles create     user, name, password, the owner's password
//   profiles password   present password, new password; for the one who ran sudo
//   profiles confirm    the password of the one who ran sudo; succeeds only if
//                       that is the owner. Asked before an update (update)

#include <crypt.h>
#include <grp.h>
#include <pwd.h>
#include <shadow.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>

namespace {

const char *const group = "albatross";
constexpr size_t shortestPassword = 4;
// People's accounts start here in Debian; system accounts lie below.
constexpr uid_t firstPerson = 1000;

struct Profile
{
    std::string user;
    std::string name;
    uid_t uid;
};

int fail(const std::string &problem)
{
    std::puts(problem.c_str());
    return 1;
}

// The owner, who was there first, has the lowest number.
std::vector<Profile> profiles()
{
    std::vector<std::string> members;
    if (const struct group *found = getgrnam(group)) {
        for (char **member = found->gr_mem; *member; ++member)
            members.emplace_back(*member);
    }
    std::vector<Profile> all;
    for (const std::string &user : members) {
        const passwd *entry = getpwnam(user.c_str());
        if (!entry || entry->pw_uid < firstPerson)
            continue;
        std::string name = entry->pw_gecos ? entry->pw_gecos : "";
        name = name.substr(0, name.find(','));
        all.push_back({user, name.empty() ? user : name, entry->pw_uid});
    }
    std::sort(all.begin(), all.end(),
              [](const Profile &a, const Profile &b) { return a.uid < b.uid; });
    return all;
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
    if (!all.empty() && !passwordIs(all.front().user, ownerPassword))
        return fail("That is not the password of " + all.front().name + ".");
    if (getpwnam(user.c_str()) || getgrnam(user.c_str()))
        return fail("There is already a user with that name.");

    if (!run({"/usr/sbin/useradd", "--create-home", "--user-group", "--groups", group, "--shell",
              "/bin/bash", "--comment", name, user})) {
        return fail("The profile could not be made.");
    }
    const passwd *made = getpwnam(user.c_str());
    // What one profile keeps is not for the others to read.
    if (!made || chmod(made->pw_dir, 0700) != 0 || !setPassword(user, password)) {
        run({"/usr/sbin/userdel", "--remove", user});
        return fail("The profile could not be made.");
    }
    return 0;
}

int changePassword()
{
    // Set by sudo. Only one's own password can be changed.
    const char *caller = std::getenv("SUDO_UID");
    const passwd *entry = caller ? getpwuid(static_cast<uid_t>(std::strtoul(caller, nullptr, 10)))
                                 : nullptr;
    if (!entry)
        return fail("No profile is logged in.");
    const std::string user = entry->pw_name;
    const std::vector<Profile> all = profiles();
    if (std::none_of(all.begin(), all.end(), [&](const Profile &p) { return p.user == user; }))
        return fail("No profile is logged in.");

    std::string present, next;
    if (!line(&present) || !line(&next))
        return fail("The password could not be saved.");
    if (!passwordIs(user, present))
        return fail("The present password is wrong.");
    if (next.size() < shortestPassword || !plain(next))
        return fail("The password needs at least 4 characters.");
    return setPassword(user, next) ? 0 : fail("The password could not be saved.");
}

// What concerns the whole computer is the owner's to decide.
int confirmOwner()
{
    const char *caller = std::getenv("SUDO_UID");
    const passwd *entry = caller ? getpwuid(static_cast<uid_t>(std::strtoul(caller, nullptr, 10)))
                                 : nullptr;
    if (!entry)
        return fail("No profile is logged in.");
    const std::string user = entry->pw_name;
    const std::vector<Profile> all = profiles();
    if (all.empty() || all.front().user != user)
        return fail("Only the owner of the computer can do that.");
    std::string password;
    if (!line(&password) || !passwordIs(user, password))
        return fail("Wrong password.");
    return 0;
}

}

int main(int argc, char *argv[])
{
    const std::string command = argc == 2 ? argv[1] : "";
    if (command == "list") {
        for (const Profile &profile : profiles())
            std::printf("%s\t%s\n", profile.user.c_str(), profile.name.c_str());
        return 0;
    }
    if (command != "create" && command != "password" && command != "confirm")
        return fail("Use: profiles list, create, password or confirm.");
    if (geteuid() != 0)
        return fail("This has to be run as administrator.");
    if (command == "confirm")
        return confirmOwner();
    return command == "create" ? create() : changePassword();
}
