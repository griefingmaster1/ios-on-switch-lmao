# hekate's Minerva Training Cell

From [CTCaer/hekate](https://github.com/CTCaer/hekate) `8e1392d`, `modules/hekate_libsys_minerva` (GPL-2.0), the code
hekate runs on the BPMP to train and switch the T210's LPDDR4 clock. Here it runs on the CPU in the kernel, for the
Switch v1 only (`drivers/TegraMinerva`).

- `mtc_table.h`, `mtc_mc_emc_regs.h`, `types.h`: verbatim.
- `sys_sdrammtc.c`: verbatim but for `_div_or_0`, which makes `_minerva_update_clock_tree_delay`'s divisions by zero
  defined.
- `mtc.h`: verbatim but for its "Address bases" block, which its own comment says to change for mapped access: the
  bases are the kernel's mappings (`tegra_minerva_base`, filled by `TegraMinerva.cpp`).
- `mtc_untrained_1600.h`: the 1600 MHz row's untrained trimmers, out of hekate's `mtc_switch_tables.h`, for the
  overclocked rows (`TegraMinervaOverclock.h`).
- `mtc_switch_tables.h`: a stand-in. hekate's built-in tables only seed a fresh cell; this one is handed the table
  hekate already trained (see the file).

To update: copy the files from a newer hekate, then put back `_div_or_0` and the `mtc.h` block.
