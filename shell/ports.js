.pragma library

// Ports that are often let in or out, with a name to suggest and the protocol
// they use, for the firewall in Security Control. "port" is as it is written:
// one number, or two with a dash between.
const known = [
    { port: "20-21", name: "FTP", protocol: "tcp" },
    { port: "21", name: "FTP", protocol: "tcp" },
    { port: "22", name: "SSH", protocol: "tcp" },
    { port: "23", name: "Telnet", protocol: "tcp" },
    { port: "25", name: "Email out (SMTP)", protocol: "tcp" },
    { port: "53", name: "DNS", protocol: "both" },
    { port: "80", name: "Web (HTTP)", protocol: "tcp" },
    { port: "110", name: "Email in (POP3)", protocol: "tcp" },
    { port: "123", name: "Time (NTP)", protocol: "udp" },
    { port: "143", name: "Email in (IMAP)", protocol: "tcp" },
    { port: "139", name: "File sharing (NetBIOS)", protocol: "tcp" },
    { port: "443", name: "Web (HTTPS)", protocol: "tcp" },
    { port: "445", name: "File sharing (SMB)", protocol: "tcp" },
    { port: "465", name: "Email out (SMTPS)", protocol: "tcp" },
    { port: "587", name: "Email out (submission)", protocol: "tcp" },
    { port: "631", name: "Printing (IPP)", protocol: "tcp" },
    { port: "993", name: "Email in (IMAPS)", protocol: "tcp" },
    { port: "995", name: "Email in (POP3S)", protocol: "tcp" },
    { port: "1194", name: "OpenVPN", protocol: "udp" },
    { port: "1714-1764", name: "KDE Connect", protocol: "both" },
    { port: "3389", name: "Remote desktop (RDP)", protocol: "tcp" },
    { port: "5353", name: "Finding devices (mDNS)", protocol: "udp" },
    { port: "5900", name: "Remote desktop (VNC)", protocol: "tcp" },
    { port: "8080", name: "Web (HTTP)", protocol: "tcp" },
    { port: "25565", name: "Minecraft", protocol: "tcp" },
    { port: "27031-27036", name: "Steam Remote Play", protocol: "udp" },
    { port: "27036", name: "Steam Remote Play", protocol: "tcp" },
    { port: "32400", name: "Plex", protocol: "tcp" },
    { port: "51820", name: "WireGuard", protocol: "udp" },
    { port: "57621", name: "Spotify", protocol: "udp" }
]

// The known port written so, or undefined.
function lookUp(port) {
    return known.find(entry => entry.port === port.trim())
}

// A rule in words, as the window for the password says it: "Incoming: let in SSH, TCP 22,
// from the home network" or "Outgoing: let out Email out (SMTP), TCP 25".
function rule(direction, protocol, port, from, name) {
    const called = name.trim() === "" ? "port " + port : name.trim()
    if (protocol === "all")
        return "Outgoing: allow all outgoing traffic"
    return direction === "out" ? "Outgoing: let out " + called + ", " + describe(protocol, port)
         : "Incoming: let in " + called + ", " + describe(protocol, port)
           + (from === "local" ? ", from the home network" : ", from anywhere")
}

// "TCP 22", "UDP 51820" or "TCP and UDP 1714-1764".
function describe(protocol, port) {
    return (protocol === "both" ? "TCP and UDP" : protocol.toUpperCase()) + " " + port
}
