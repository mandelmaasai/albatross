# Goals

## What Albatross should be

1. **Light on resources**, so that old computers get new life.
2. **Very easy to use**, with keyboard and mouse, touch or a gamepad.
3. **Private**, with no telemetry.

## Who it is for

1. The developer
2. Family
3. The public, if it turns out well

## Measurable goals

| Goal | Limit | Measured |
|---|---|---|
| Age of supported computers | about 10 years | not tried |
| Minimum RAM | 2 GB | not tried |
| RAM use when idle | under 500 MB | **408 MB** (2026-12-22), a first reading: the arm64 ISO in UTM with 2048 MB, Guest logged in, the terminal open to measure, drawn without a graphics card. **477 MB** (2027-01-01) for all programs, a second reading: the arm64 virtual machine with 4 GB, the developer signed in, two minutes after; 41 MB less since then with small stacks in greetd (decisions.md, "Measured in the virtual machine"). **Not yet measured on the test computer**, which is what counts |
| Room on the disk, without the user's own files and apps | 2 GB | **1395 MB** (2026-12-22) for a clean Debian 13 with Albatross installed without the recommended packages, measured by the build on GitHub (job `size`). That is without the kernel and the drivers for the computer's hardware, which the container cannot hold, so the real number on a computer is higher. **1.6 GB** (2026-12-22), a first reading of a whole system with the kernel: the arm64 ISO in UTM, unpacked (`du -sh -x /run/live/rootfs/filesystem.squashfs`; 598 MB packed on the ISO). The x86 ISO has firmware besides: **not yet measured on the test computer**. Earlier: a virtual machine where Albatross was built from the code showed 6.5 GB (2026-12-19), build tools included |
| RAM use with three typical apps open (the browser, the terminal and Diggy) | to be decided | not measured |

Proposed method: the `used` column of `free -m`, one minute after startup with no programs open. With three apps open, the same, one minute after the last was opened and left alone; and the memory of each process (`smem`, the PSS column).

## First milestone

Albatross starts from USB on the test computer, and you can browse the web, manage files and shut down.

## The way there

1. ~~Goals and limits~~
2. Prototype of the home screen on the Mac (in progress: gamepad and touch remain)
3. Linux in a virtual machine: start real programs and get back home
4. First ISO on a real old computer
5. Everyday functions: wifi, sound, battery, updates, settings, on-screen keyboard
6. Installer and first release
