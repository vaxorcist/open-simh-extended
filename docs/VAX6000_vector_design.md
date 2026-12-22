<!-- open-simh-extended/docs/VAX6000_vector_design.md  v1, 2026-12-22 (v1: first version: the FV64A vector processor for the VAX 6000-400, from DEC STD 032 chapters 13/14, EK-640EB-TM-002 chapters 3/4, the 6000-400 owner's manual and programmer's guide, and VMS V5.5's SYSLOA9RR) -->
# VAX 6000-400 vector processor (FV64A): design (v1)

The FV64A is the vector option of the VAX 6000-400: one module beside a KA64A, joined to it by the vector interface bus (VIB) cable. This document records what the simulator does, where the facts come from, and what Claude decided where the material leaves it open. Code: `VAX/vax_vector.c`, `VAX/vax_vector.h` (shared, generic), the vector hooks in `VAX/vax_cpu.c`, `VAX/vax_sys.c`, `VAX/vax_defs.h`, and the VAX 6000 parts in `VAX/vax6000_ka.c`, `VAX/vax6000_con.c`, `VAX/vax6000_mem.c`, `VAX/vax6000_defs.h`.

DEC copyright: facts only, in our own words; nothing from the manuals, VMS or DEC software is in the fork.

## 1. Material

| Material | Use |
|---|---|
| DEC STD 032 (VAX Architecture Standard, Jan 1990 transcription sent by Ulli), chapters 13 and 14, appendix A table A-3 | The vector architecture: registers, IPRs, the 63 instructions, their operands, operation and exceptions; memory management and arithmetic exception handling; opcode table |
| EK-640EB-TM-002, VAX 6000 Model 400 System Technical User's Guide (scan without text layer; OCR at 200 dpi, values checked on the page images where they matter) | 3.7 (vector interface on the KA64A, ACCS, VINTSR), 3.8 (CCA, figure 3-31 and table 3-19: the vector fields), chapter 4 (FV64A: placement, XMI behaviour, VPSR/VAER details, the indirect registers via VIADR/VIDLO/VIDHI, illegal instruction handling) |
| EK-60VAA-OM-001 (owner's manual), EK-60VAA-PG-001 (vector programmer's guide) | Configurations (scalar/vector pairs), console view, programming model |
| VMS V5.5 SYSLOA9RR (disassembled, facts only) | What VMS needs: ACCS<0>, CCA revision 4 and CCA$Q_VEC_ENABLED, LSX_CCSR load/store chip revision, MOD_REV, VCTL_CSR, VCTL_ILL, VPSR<BSY>, VMAC |
| VMS V5.5 VECTOR_PROCESSING, VECTOR_EMULATOR, UETVECTOR | Not disassembled further: the simulator was tested against them instead (section 8) |

## 2. Configuration

`SET CPU VECTOR=0|1|2` (KA64A models only).

- **VECTOR=1**: one scalar/vector pair; up to four CPUs (6410-6440). The CPUs stay at XMI nodes 1 to n; the last CPU's FV64A is at node n + 1.
- **VECTOR=2**: two pairs; two CPUs (6420): CPU 0 at node 1 with its FV64A at 2, CPU 1 at node 4 with its FV64A at 5 (the owner's manual's "two scalar/vector pairs" layout).
- Memory takes the nodes A, 9, 8, 7, 6, 5, B, C that no CPU or FV64A holds (`ka_proc_node`, `mem_slots (ncpu, nvec)`).
- The FV64A is not a full XMI node (TM 4.1): it is a commander only and does not respond to XMI transactions, so the simulator does not register an XMI node for it; it only occupies the slot. `SHOW KA CPUS` and `SHOW CPU VECTOR` show it.

Decided by Claude, for review: which CPU of a one-pair system gets the vector processor (the last one), and that two pairs allow only two CPUs.

## 3. What the console does (vax6000_con.c, vax6000_ka.c)

- ACCS (IPR 28) bit 0 "vector present": set at power-up (and by SET CPU VECTOR) for a CPU with an FV64A, as the console does after the vector module's self-test; software can clear it (VMS does to stop vector use) and set it again only when an FV64A is there.
- CCA (TM figure 3-31): revision 4 on the VAX 6400 (CCA$B_REVISION; SYSLOA9RR disables the vector processor below 4); CCA$Q_VEC_ENABLED (E0) and CCA$Q_VEC_PRESENT (E8): the bit of each CPU node with an FV64A; CCA$L_VEC_REVISION (F0 + 4 * node): the FV64A's MOD_REV.

## 4. Execution model (vax_vector.c)

DEC STD 032 allows the vector processor to run asynchronously; the simulator runs every vector instruction to completion inside the scalar instruction that issues it:

- VPSR<BSY> always reads 0; SYNC and MSYNC (MFVP 4, 5), VSYNC and VMAC have nothing to wait for (VMAC reads 0).
- Memory management: the synchronous method (DEC STD 032 14.2.1, the first of the two). The vector memory instructions use the scalar processor's memory management and take an ordinary ACV, TNV or modify fault with the PC at the vector instruction, so VSAR (IPR 94) is omitted and VTBIA has nothing to do. An element that is not naturally aligned gives an ACV with the parameter's VAL bit (<3>). VLD and VGATH collect the elements and write the register only after the last one was read, so a restarted VGATH still finds its index register even when Vb = Vc.
- Arithmetic exceptions (14.2.2): the element gets the encoded reserved operand (sign 1, exponent 0, ETYPE in <3:0>: FUN, FDZ, FRS, FOV); integer overflow and a convert to longword that overflows keep the low 32 bits; underflow with cntrl<EXC> clear gives 0, integer overflow with cntrl<EXC> clear is not recorded; VAER gets the condition (<15:0>) and the destination register (<31:16>; not for VCMP); the instruction completes; then the vector processor disables itself (VPSR<AEX> set, <VEN> clear), so the next vector instruction takes the vector processor disabled fault.
- The floating-point element operations use vax_fpa.c's scalar routines (same rounding and accuracy as the scalar instructions, as the architecture requires); their faults are caught with a setjmp around save_env and turned into the ETYPE; PSL<FU> is set for the element from cntrl<EXC>.
- Vector processor disabled fault: SCB 68, a fault with PC and PSL only (new abort code ABORT_VPDIS in vax_cpu.c), when VPSR<VEN> is clear.
- Reserved instruction: when the running CPU has no FV64A or its ACCS<0> is clear, every vector instruction is a reserved instruction fault, before its operands are evaluated (VMS's vector instruction emulator VVIEF works on these faults).
- Illegal vector instructions (TM 4.x): VCMP functions 3, 7, 8-F and VVCVT functions 0, B, E load VCTL_ILL (opcode <31:24>, cntrl <15:0>), set VPSR<IVO> and disable the vector processor. Decided by Claude: no hard error interrupt is posted.
- Element bits the architecture leaves UNPREDICTABLE (<63:32> after VLDL, VGATHL, IOTA, the integer instructions, converts to F or longword) are written as 0; the logical instructions copy Vb<63:32> as required.
- VLR values above 64 act as 64.
- VST with stride 0 and VSCAT with equal addresses: the elements are stored in order, so the highest element wins.

## 5. IPRs and indirect registers

| IPR | Register | Simulator |
|---|---|---|
| 90 | VPSR | VEN R/W; RST clears VPSR and VAER; STS, RLD ignored (synchronous method); MF, PMF, AEX, IMP, IVO write-1-to-clear (AEX also clears VAER); BSY 0 |
| 91 | VAER | read only |
| 92 | VMAC | reads 0 |
| 93 | VTBIA | no effect |
| 9D | VIADR | <10:0> |
| 9E | VIDLO | read: loads VIDHI with the register's <63:32>; write: writes VIDHI:VIDLO |
| 9F | VIDHI | R/W |

Indirect addresses (TM chapter 4): 000-3FF the vector register file (<9:6> register, <5:0> element); 400-7FF the module's control registers, kept and returned, with: ALU_EXC (454) unused bits read 1; VCTL_ILL (488) set by an illegal instruction; VCTL_CSR (489) <17:16> read 1, MCC <8:7> reads 1,0; MOD_REV (48A, read only) VECTL revision 2, module revision 2; LSX_CCSR (520) reset ENA, SEE, CEE, node ID <8:5> the FV64A's node, load/store chip revision <4:1> 2 (SYSLOA9RR applies a workaround below 2). The revision values are Claude's choice, for review.

Without an FV64A the vector IPRs read 0 and ignore writes, as before.

## 6. Shared code

- `vax_defs.h`: opcodes MFVP..VSMERGE, SCB_VPDIS, ABORT_VPDIS.
- `vax_sys.c`: drom entries (instruction group IG_VECTR) and names of the 63 vector instructions, so they decode and disassemble in every VAX simulator (they stay reserved instructions there).
- `vax_cpu.c`: the reserved instruction check before operand evaluation (only VAX_VEC models with VEC_PRESENT go on), the dispatch to `vec_op`, the SCB 68 abort case.
- `vax_vector.c/.h`: the generic vector processor; a model defines VAX_VEC, VEC_NUM and VEC_PRESENT and calls vec_attach, vec_ipr_rd/wr, vec_mod_rev.

## 7. Device VEC

`SHOW VEC REGISTERS` shows each vector processor's VPSR, VAER, VLR, VCR, VMR and the first elements of V0-V15; `EXAMINE VEC VR[n]` (n = (cpu * 16 + register) * 64 + element) and the other registers are in SAVE files; `SET VEC DEBUG=INST;IPR;EXC`.

## 8. Tests

See `tests/vax6000_vector/README.txt`: a MACRO-32 test program (VT.MAR, 19 checks of vector results against scalar ones, then a divide by zero that VMS reports as %SYSTEM-F-VARITH) assembled with MACRO/ENABLE=VECTOR under VMS V5.5 on the simulator; UETVECTOR; VMS SHOW CPU/FULL ("VECTOR" capability); scalar regressions.
