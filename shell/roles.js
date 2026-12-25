.pragma library

// What a profile may do. "key" is the role as Profiles gives it.
const list = [
    { key: "owner", name: "Owner",
      about: "Can do everything, also add, change and remove profiles." },
    { key: "user", name: "User",
      about: "Can do everything, but not handle other profiles or open the terminal." },
    { key: "restricted", name: "Restricted user",
      about: "Only the apps that come with Albatross and the saved networks. Cannot get "
             + "new apps, update the computer or open the terminal." },
    // Not there yet: shown greyed, so that one sees that it is coming.
    { key: "kiosk", name: "Kiosk", later: true,
      about: "One app only, for a shared computer. Coming later." }
]

// The roles a profile can be given now.
const ready = list.filter(role => !role.later)

function name(key) {
    const found = list.find(role => role.key === key)
    return found ? found.name : ""
}
