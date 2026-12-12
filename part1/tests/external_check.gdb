set pagination off
set confirm off

python
import gdb

start_bp = gdb.Breakpoint("_start")
done_bp = gdb.Breakpoint("done")

cases = [
    0, 1, 2, 3, 7,
    15, 31, 63, 127, 255,
    256, 1024, 65535, 65536,
    0x7FFFFFFF, 0x80000000,
    0xFFFFFFFF, 0xAAAAAAAA,
    0x55555555, 0xF0F0F0F0,
    0x0F0F0F0F, 0x12345678,
    0x87654321, 0xDEADBEEF,
    0xCAFEBABE
]

inferior = None
passed = 0

for x in cases:
    # Запускаем программу и останавливаемся на _start
    gdb.execute("run", to_string=True)

    inferior = gdb.selected_inferior()

    # Получаем адреса переменных
    input_addr = int(gdb.parse_and_eval("&input"))
    base_addr = int(gdb.parse_and_eval("&res_base"))
    mod_addr = int(gdb.parse_and_eval("&res_mod"))
    ok_addr = int(gdb.parse_and_eval("&ok"))
    mismatch_addr = int(gdb.parse_and_eval("&mismatches"))

    # Записываем входное число непосредственно в память
    inferior.write_memory(input_addr, x.to_bytes(4, "little"))

    # Продолжаем выполнение до метки done
    gdb.execute("continue", to_string=True)

    # Считываем результаты
    base = int.from_bytes(inferior.read_memory(base_addr, 4).tobytes(), "little")
    mod = int.from_bytes(inferior.read_memory(mod_addr, 4).tobytes(), "little")
    ok = int.from_bytes(inferior.read_memory(ok_addr, 1).tobytes(), "little")
    mismatches = int.from_bytes(inferior.read_memory(mismatch_addr, 8).tobytes(), "little")

    # Независимый эталон Python
    expected = x.bit_count()

    if base == expected and mod == expected and ok == 1 and mismatches == 0:
        passed += 1
        print(f"PASS: input=0x{x:08X}, result={base}")
    else:
        print(
            f"FAIL: input=0x{x:08X}, "
            f"base={base}, mod={mod}, expected={expected}, "
            f"ok={ok}, mismatches={mismatches}"
        )
        gdb.execute("quit 1")

print(f"\nExternal check: {passed}/{len(cases)} tests passed")

if passed == len(cases):
    gdb.execute("quit 0")

gdb.execute("quit 1")
end
