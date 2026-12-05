# First hardware crash report (Korean beta)

Reported on Old 3DS with Luma3DS v13.5. Initial beta commit 8934e53ac0148960b2614a4bf60fbaf1af2bf928, build run 47523915994.

ARM11 core 1; prefetch abort (svcBreak); Debug event; process wumiibo (0004013000004002). Photo: PC 00105DB4, LR 00105B7C, SP 0FFFFF88. Exact cause not yet established. The original artifact did not retain ELF/map, so a diagnostic rebuild preserves symbols and prints address lookups. Rebuild address correspondence is not guaranteed; compare binary and dump before inferring cause. No runtime source changes in this diagnostic commit.

Recovery: power off, remove the beta CXI from SD:/luma/sysmodules/0004013000004002.cxi or restore the known-working original. Keep saved games and amiibo files intact. Press A on exception screen to save dump, then provide the latest .dmp from SD:/luma/dumps/arm11/. Do not disable exception reporting or flash further untested builds until the cause is isolated.

## Dump analysis
The submitted 364-byte Luma dump was inspected locally. It contains PC 0x00105DB4 (svcBreak), LR 0x00105B7C (__syscall_getreent), R0=0 (USERBREAK_PANIC), R2=0x21545624 (THREADVARS_MAGIC), and stack return addresses 0x00119E40 (__getreent), 0x001098E4 (getenv), 0x00106BC0 (_GLOBAL__sub_I__ZN9__gnu_cxx9__freeresEv), 0x0010BB38 (__libc_init_array), 0x00102874 (initSystem). The 96 code bytes ending at PC match the diagnostic ELF from run 47525034235 exactly. The call stack indicates that the C++ constructor calls getenv before libctru initializes main-thread TLS. Move __libc_init_array after synchronization, TLS, heap, and app initialization. This is a targeted fix; it does not establish hardware success. Do not distribute the uploaded raw crash dump.

The diagnostic workflow's initial ELF filename and ARM tool lookup were wrong. Use build_dir.elf and DEVKITARM/bin explicitly. Subsequent test builds should be identified by their actual commit and CI status.

## Second hardware report (Beta 2, run 47525239281)
Homebrew Launcher opens; selecting Helper immediately triggers another exception in the Wumiibo CXI. Photo: data abort, Translation - Section, write FAR 0x0000000C, PC 0x0010B290, R3=0, LR=0x08000000. Exact Beta 2 ELF from artifact 15935126455 resolves PC to _free_r: instruction e583000c (str r0,[r3,#12]), a write through null allocator metadata. Stack words 0x00110278, 0x00102898 and 0x00119D70 resolve to __libc_fini_array, __ctru_exit and _exit. This points to shutdown/finalizer cleanup, not text rendering. The preceding allocator corruption and why the termination notification was received are not yet established. Full second dump is still needed for byte-level comparison.

Beta 3 changes: directly exit the sysmodule on the actual termination path, allowing kernel cleanup rather than calling C++ destructors after synchronization/services have been dismantled and with still-running workers; guard invalid IPC close indices; use libctru TLS-aware worker threads and 64 KiB checked heap; bound and NUL-terminate the INI buffer and remove incorrect ownership/free and unchecked reads. These address identifiable lifecycle bugs, not a proven fix for every device behavior. Compile and re-test hardware separately; do not mark stable yet.
