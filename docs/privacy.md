# Privacy

## The promise

Albatross sends no telemetry, usage statistics or anything like it.

## Network connections

Everything the system itself connects to is listed here, with its purpose and how to turn it off. Programs that the user starts and uses, such as web pages in the browser, are not included.

No system has been built yet, so the list shows what is expected.

| Connection | Purpose | Can be turned off |
|---|---|---|
| Debian package servers | Updates | not decided |
| Time server (NTP) | Correct clock | not decided |
| Firefox background connections | Among other things protection from harmful sites and certificate checks | not investigated |

Firefox's start page is DuckDuckGo, so the browser connects there when opened.

Turning off telemetry in Firefox does not stop all background connections. Which ones remain must be measured.

The chats in Squid are off until turned on in Settings. An opened chat connects to Meta (web.whatsapp.com or facebook.com), which collects data about its users. Albatross does not control that.

## Verification

Before every release we listen to the network traffic of a freshly installed, untouched machine and compare it with this list. Preinstalled programs are included.
