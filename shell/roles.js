.pragma library

// What a profile may do. "key" is the role as Profiles gives it.
const list = [
    { key: "owner", name: "Owner",
      about: "Can do everything, also add, change and remove profiles." },
    { key: "user", name: "User",
      about: "Can do everything, but not handle other profiles or open the terminal." },
    { key: "restricted", name: "Restricted user",
      about: "Only the apps that come with Albatross. Cannot get new apps, "
             + "update the computer or open the terminal." }
]

function name(key) {
    const found = list.find(role => role.key === key)
    return found ? found.name : ""
}
