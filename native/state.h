// Named by low word of the 68000 RAM address. Only the accessed widths are
// stored.
struct StageRam {
  uint16_t re422 = 0x1000, re424 = 0x300, re428 = 0, re43a = 0, re442 = 0,
           re444 = 4096, re44e = 0;
  uint8_t re426 = 0x40, re42a = 0, re42b = 0, re430 = 0, re431 = 0, re432 = 0,
          re433 = 0, re43d = 0, re44c = 0, re450 = 0, rf600 = 0x34, rf604 = 0,
          rfe12 = 0, rfe18 = 0, rfe2a = 0, rfe48 = 0, rffd4 = 1;
  uint16_t rfe10 = 0, rfe4a = 0;
};
