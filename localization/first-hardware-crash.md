# First hardware crash report (Korean beta)

Reported on Old 3DS with Luma3DS v13.5. Initial beta commit 8934e53ac0148960b2614a4bf60fbaf1af2bf928, build run 47523915994.

ARM11 core 1; prefetch abort (svcBreak); Debug event; process wumiibo (0004013000004002). Photo: PC 00105DB4, LR 00105B7C, SP 0FFFFF88. Exact cause not yet established. The original artifact did not retain ELF/map, so a diagnostic rebuild preserves symbols and prints address lookups. Rebuild address correspondence is not guaranteed; compare binary and dump before inferring cause. No runtime source changes in this diagnostic commit.

Recovery: power off, remove the beta CXI from SD:/luma/sysmodules/0004013000004002.cxi or restore the known-working original. Keep saved games and amiibo files intact. Press A on exception screen to save dump, then provide the latest .dmp from SD:/luma/dumps/arm11/. Do not disable exception reporting or flash further untested builds until the cause is isolated.

## Dump analysis
The submitted 364-byte Luma dump was inspected locally. It contains PC 0x00105DB4 (svcBreak), LR 0x00105B7C (__syscall_getreent), R0=0 (USERBREAK_PANIC), R2=0x21545624 (THREADVARS_MAGIC), and stack return addresses 0x00119E40 (__getreent), 0x001098E4 (getenv), 0x00106BC0 (_GLOBAL__sub_I__ZN9__gnu_cxx9__freeresEv), 0x0010BB38 (__libc_init_array), 0x00102874 (initSystem). The 96 code bytes ending at PC match the diagnostic ELF from run 47525034235 exactly. The call stack indicates that the C++ constructor calls getenv before libctru initializes main-thread TLS. Move __libc_init_array after synchronization, TLS, heap, and app initialization. This is a targeted fix; it does not establish hardware success. Do not distribute the uploaded raw crash dump.

The diagnostic workflow's initial ELF filename and ARM tool lookup were wrong. Use build_dir.elf and DEVKITARM/bin explicitly. Subsequent test builds should be identified by their actual commit and CI status.
