// Wind wdos startup and syscall helper for M2-Planet generated programs.
// M2-Planet calling convention: arguments are on the stack relative to FPR
// (arg1 at FPR-8, arg2 at FPR-16, ...), result in NR1, return via LR.
// wdos syscall ABI: NR1 = number, NR2..NR6 = arg0..arg4, result in NR1.

@[code]
@[export]
_start:
    // wdos entry: NR1 = argc, NR2 = argv, TPR = program stack top.
    COPY TPR FPR
    SSUB TPR, 8 TPR
    STR NR1 TPR
    SSUB TPR, 8 TPR
    STR NR2 TPR
    SADD 8, NIP LR
    JMP FUNCTION_wind_start
    HALT

// long wdos_syscall(long number, long a0, long a1, long a2, long a3, long a4)
// number -> FPR-8 ... a4 -> FPR-48; mapped to NR1..NR6 then TRAP SOFT.
@[export]
FUNCTION_wdos_syscall:
    SSUB FPR, 8 NR1
    LOAD NR1 NR1
    SSUB FPR, 16 NR2
    LOAD NR2 NR2
    SSUB FPR, 24 NR3
    LOAD NR3 NR3
    SSUB FPR, 32 NR4
    LOAD NR4 NR4
    SSUB FPR, 40 NR5
    LOAD NR5 NR5
    SSUB FPR, 48 NR6
    LOAD NR6 NR6
    TRAP SOFT
    JMP LR
