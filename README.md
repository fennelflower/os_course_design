# OS Course Design

This project is a C implementation for the operating-system course design.
It covers the required basic modules and selects a low-dependency extension:
adaptive round-robin scheduling with performance comparison.

## Modules

- Processor scheduling: FCFS, SJF, RR, priority scheduling, and ARR extension.
- Memory management: dynamic partition allocation and page replacement.
- Process synchronization: producer-consumer, readers-writers, dining philosophers.
- File system: a small virtual file system with file table and free block bitmap.

## Build

Linux:

```sh
make
./os_course_design
```

Windows with MinGW GCC:

```sh
gcc -std=c11 -Wall -Wextra -O2 src/*.c -o os_course_design.exe
os_course_design.exe
```

Windows with Visual Studio Build Tools:

```bat
build_msvc.bat
os_course_design.exe
```

The synchronization module uses POSIX threads on Linux and Win32 threads on
Windows, so no extra third-party library is required.

## Verification

This repository includes captured local run logs:

- `verification_output.txt`: demo run covering all four required modules.
- `verification_manual_scheduler.txt`: manual process input and algorithm comparison.
- `verification_filesystem_ops.txt`: file create, write, read, delete, and free block check.

## Report

The report draft is in `report/课程设计报告.md`.
Run the following command to generate the Word document:

```sh
python report/make_report_docx.py
```

Before submitting, upload this directory to GitHub or a similar code hosting
platform and replace the placeholder URL in the report with the real address.
