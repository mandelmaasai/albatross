# distro

Package lists, defaults and configuration for live-build. No ISO can be built yet.

## The browser

Firefox ESR with DuckDuckGo as search engine and start page. DuckDuckGo's own browser does not exist for Linux.

The settings are in `config/includes.chroot/etc/firefox/policies/policies.json`.

**Not tried:** check in a virtual machine that `about:policies` shows the settings. The Debian package has in the past read from another folder than expected ([bug 979821](https://bugs.debian.org/cgi-bin/bugreport.cgi?bug=979821)).
