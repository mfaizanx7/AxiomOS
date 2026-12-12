# AxiomOS Development Build Log

## 3 December 2026
- Downloaded and extracted Linux 6.12.1.
- Configured VMware-compatible kernel.
- First build completed in 66m 33s.
- Installed and successfully booted AxiomOS.
- Enabled missing VMware VMMouse driver.
- Incremental mouse driver build took 2m 20s.
- Installed development kernel v2.

## 4 December 2026
- Saved baseline system information.
- Corrected G1 memory threshold to 72 MB.
- Added custom boot banner in init/main.c.
- Verified source modification using diff.
- Boot banner runtime testing pending.
- Used ChatGPT for configuration, debugging and learning.

## AxiomOS V3 - 4 December 2026
- Diagnosed stale kernel binary installation.
- Enabled SquashFS LZO compression support.
- Successfully compiled V3 in 73m 13s.
- Verified kernel binary before installation.
- Successfully booted AxiomOS V3.
- Verified custom boot banner.
- Verified both custom syscall symbols.
- Executed user-space syscall testing.
- Executed syscall validation suite.
