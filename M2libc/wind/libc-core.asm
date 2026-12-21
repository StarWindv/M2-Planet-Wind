// Wind startup and block I/O helpers for M2-Planet generated programs.
// Calling convention: M2-Planet stack convention (FPR-8 = arg0, FPR-16 = arg1).

@[code]
@[export]
_start:
    SSUB TPR, TPR TPR
    SADD 0x0FF80000, TPR TPR
    COPY TPR FPR
    SADD 8, NIP LR
    JMP FUNCTION_wind_start
    HALT

@[export]
FUNCTION_wind_halt:
    HALT

@[export]
FUNCTION_wind_disk_read:
    SSUB FPR, 8 NR7
    LOAD NR7 NR7
    SSUB FPR, 16 NR8
    LOAD NR8 NR8
    ADDR wind_disk_status NR9
    SSUB NRA, NRA NRA
    STR NRA NR9
    TRAP DISK, READ_D, NR7, NR8 NR9
wind_disk_read_wait:
    LOAD NR9 NRA
    JZ NRA wind_disk_read_wait
    COPY NRA NR1
    JMP LR

@[export]
FUNCTION_wind_disk_write:
    SSUB FPR, 8 NR7
    LOAD NR7 NR7
    SSUB FPR, 16 NR8
    LOAD NR8 NR8
    ADDR wind_disk_status NR9
    SSUB NRA, NRA NRA
    STR NRA NR9
    TRAP DISK, WRITE_D, NR7, NR8 NR9
wind_disk_write_wait:
    LOAD NR9 NRA
    JZ NRA wind_disk_write_wait
    COPY NRA NR1
    JMP LR

@[data(init=true, permission="rw")]
wind_disk_status:
    @[byte(8)] 0
