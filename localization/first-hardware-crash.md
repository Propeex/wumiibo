# First hardware crash report (Korean beta)

Reported on Old 3DS with Luma3DS v13.5. Initial beta commit 8934e53ac0148960b2614a4bf60fbaf1af2bf928, build run 47523915994.

ARM11 core 1; prefetch abort (svcBreak); Debug event; process wumiibo (0004013000004002). Photo: PC 00105DB4, LR 00105B7C, SP 0FFFFF88. Exact cause not yet established. The original artifact did not retain ELF/map, so a diagnostic rebuild preserves symbols and prints address lookups. Rebuild address correspondence is not guaranteed; compare binary and dump before inferring cause. No runtime source changes in this diagnostic commit.

Recovery: power off, remove the beta CXI from SD:/luma/sysmodules/0004013000004002.cxi or restore the known-working original. Keep saved games and amiibo files intact. Press A on exception screen to save dump, then provide the latest .dmp from SD:/luma/dumps/arm11/. Do not disable exception reporting or flash further untested builds until the cause is isolated.
