/*
* Copyright (c) 2022-2026 ThreadV Contributors
* SPDX-License-Identifier: MIT
*
* @file   	trap.S
* @brief  	ThreadV Trap Entry and Leave - rv32i (rvvp-uclic stub)
* @authors  Alexey Khomich <reosdev@gmail.com>
*
* @details  Per threadv-hla.md. Critical context (20 words): mstatus, mepc,
*           mcause, sp, ra, t0-t2, a0-a7, t3-t6. Lazy context (14 words): s0-s11, gp, tp.
*
* TODO: UCLIC dispatch — use claimi/topi instead of mcause for interrupt ID;
*       save/restore ithreshold for nesting; vectored vs direct mode.
*/

.section .text.trap
.globl sys_trap_entry
.globl sys_trap_leave
.extern sys_state

.set CRIT_SIZE, 80
.set CRIT_MSTATUS,  0
.set CRIT_MEPC,     4
.set CRIT_MCAUSE,   8
.set CRIT_SP,      12
.set CRIT_RA,      16
.set CRIT_T0,      20
.set CRIT_T1,      24
.set CRIT_T2,      28
.set CRIT_A0,      32
.set CRIT_A1,      36
.set CRIT_A2,      40
.set CRIT_A3,      44
.set CRIT_A4,      48
.set CRIT_A5,      52
.set CRIT_A6,      56
.set CRIT_A7,      60
.set CRIT_T3,      64
.set CRIT_T4,      68
.set CRIT_T5,      72
.set CRIT_T6,      76

.set SYS_STATE_TOP_OFFSET, 0
.set SYS_STATE_CUR_OFFSET, 4
.set SYS_STATE_ACTIVE_FRAME_OFFSET, 8
.set SYS_STATE_TRAP_STACK_TOP_OFFSET, 12
.set SYS_STATE_XVT_BASE_OFFSET, 16
.set SYS_STATE_IVT_BASE_OFFSET, 20
.set LAZY_OFFSET, 80   /* offsetof(tcb_t, lazy_context) */
.set TRAP_ANCHOR_OFFSET, 0   /* use tcb->crit_context as trap anchor */

sys_trap_entry:
    /* mscratch handshake using sp per design:
     * - first-level: sp <- trap anchor pointer, mscratch <- interrupted sp
     * - nested: sp <- 0 marker, mscratch <- current trap-stack sp
     */
    csrrw   sp, mscratch, sp
    beqz    sp, .Lnested_probe

    /* First-level trap: destination is thread critical context anchor in sp. */
    sw      t0, CRIT_T0(sp)
    sw      t1, CRIT_T1(sp)
    sw      t2, CRIT_T2(sp)
    sw      t3, CRIT_T3(sp)
    sw      t4, CRIT_T4(sp)
    sw      t5, CRIT_T5(sp)
    sw      t6, CRIT_T6(sp)
    csrr    t1, mcause      /* keep full mcause in t1 for dispatch */
    sw      t1, CRIT_MCAUSE(sp)
    csrr    t2, mstatus
    sw      t2, CRIT_MSTATUS(sp)
    csrr    t0, mepc
    sw      t0, CRIT_MEPC(sp)
    sw      ra, CRIT_RA(sp)
    sw      a0, CRIT_A0(sp)
    sw      a1, CRIT_A1(sp)
    sw      a2, CRIT_A2(sp)
    sw      a3, CRIT_A3(sp)
    sw      a4, CRIT_A4(sp)
    sw      a5, CRIT_A5(sp)
    sw      a6, CRIT_A6(sp)
    sw      a7, CRIT_A7(sp)
    csrrw   t0, mscratch, zero  /* save mscratch payload (interrupted sp) */
    sw      t0, CRIT_SP(sp)
    mv      t0, sp              /* active frame */

    la      t6, sys_state
    sw      t0, SYS_STATE_ACTIVE_FRAME_OFFSET(t6)
    lw      sp, SYS_STATE_TRAP_STACK_TOP_OFFSET(t6)
    j       .Ldispatch

.Lnested_probe:
    /* Nested trap: recover valid trap-stack sp, then reserve frame space. */
    csrrw   sp, mscratch, sp
    addi    sp, sp, -CRIT_SIZE
    sw      t0, CRIT_T0(sp)
    sw      t1, CRIT_T1(sp)
    sw      t2, CRIT_T2(sp)
    sw      t3, CRIT_T3(sp)
    sw      t4, CRIT_T4(sp)
    sw      t5, CRIT_T5(sp)
    sw      t6, CRIT_T6(sp)
    csrr    t1, mcause      /* keep full mcause in t1 for dispatch */
    sw      t1, CRIT_MCAUSE(sp)
    csrr    t2, mstatus
    sw      t2, CRIT_MSTATUS(sp)
    csrr    t0, mepc
    sw      t0, CRIT_MEPC(sp)
    sw      zero, CRIT_SP(sp)   /* nested marker; sp restored by frame base + CRIT_SIZE */
    sw      ra, CRIT_RA(sp)
    sw      a0, CRIT_A0(sp)
    sw      a1, CRIT_A1(sp)
    sw      a2, CRIT_A2(sp)
    sw      a3, CRIT_A3(sp)
    sw      a4, CRIT_A4(sp)
    sw      a5, CRIT_A5(sp)
    sw      a6, CRIT_A6(sp)
    sw      a7, CRIT_A7(sp)
    mv      t0, sp              /* active frame */

    la      t6, sys_state
    sw      t0, SYS_STATE_ACTIVE_FRAME_OFFSET(t6)
.Ldispatch:
    /* Build vector byte offset directly from full mcause.
     * RV32 left shift drops interrupt sign bit (I), leaving (code/id << 2).
     */
    slli    t4, t1, 2

    /* Select vector table base with one conditional reload:
     * default XVT for exceptions, reload IVT for interrupts (mcause sign bit).
     */
    lw      t5, SYS_STATE_XVT_BASE_OFFSET(t6)
    bgez    t1, .Lvector_base_selected
    lw      t5, SYS_STATE_IVT_BASE_OFFSET(t6)
.Lvector_base_selected:
    add     t5, t5, t4
    lw      t5, 0(t5)
    jalr    t5

sys_trap_leave:
    /* Register convention:
     * - t6: &sys_state (stable until mret)
     * - sp: selected active frame base (critical frame address)
     * - t1: token / runtime-sp scratch
     * - t2: top-thread pointer / scratch
     * - t3: current-thread pointer
     */
    la      t6, sys_state
    lw      sp, SYS_STATE_ACTIVE_FRAME_OFFSET(t6)

    /* Split leave paths early by CRIT_SP token. */
    lw      t1, CRIT_SP(sp)
    beqz    t1, .Lleave_nested_prep

    /* Top-level prep: top/current decision. */
    lw      t2, SYS_STATE_TOP_OFFSET(t6)
    lw      t3, SYS_STATE_CUR_OFFSET(t6)
    beq     t2, t3, .Lleave_top_selected

    /* Save lazy to current->lazy_context */
    addi    t0, t3, LAZY_OFFSET
    sw      s0, 0(t0)
    sw      s1, 4(t0)
    sw      s2, 8(t0)
    sw      s3, 12(t0)
    sw      s4, 16(t0)
    sw      s5, 20(t0)
    sw      s6, 24(t0)
    sw      s7, 28(t0)
    sw      s8, 32(t0)
    sw      s9, 36(t0)
    sw      s10, 40(t0)
    sw      s11, 44(t0)
    sw      gp, 48(t0)
    sw      tp, 52(t0)

    /* Restore lazy from top->lazy_context */
    addi    t0, t2, LAZY_OFFSET
    lw      s0, 0(t0)
    lw      s1, 4(t0)
    lw      s2, 8(t0)
    lw      s3, 12(t0)
    lw      s4, 16(t0)
    lw      s5, 20(t0)
    lw      s6, 24(t0)
    lw      s7, 28(t0)
    lw      s8, 32(t0)
    lw      s9, 36(t0)
    lw      s10, 40(t0)
    lw      s11, 44(t0)
    lw      gp, 48(t0)
    lw      tp, 52(t0)

    /* current = top; active frame = top->crit_context */
    sw      t2, SYS_STATE_CUR_OFFSET(t6)
    addi    t3, t2, 0
    addi    sp, t2, TRAP_ANCHOR_OFFSET
    sw      sp, SYS_STATE_ACTIVE_FRAME_OFFSET(t6)
    lw      t1, CRIT_SP(sp)
.Lleave_top_selected:
    /* already selected: sp points current active frame, t1 has runtime-sp token */
.Lrestore_top:
    /* Top restore contract:
     * - sp: selected top-level frame base
     * - t1: runtime sp token (non-zero)
     * Final tail input: sp=frame-base, mscratch=runtime-sp.
     */
    csrw    mscratch, t1
    lw      t1, CRIT_MSTATUS(sp)
    csrw    mstatus, t1
    lw      t1, CRIT_MEPC(sp)
    csrw    mepc, t1
    lw      ra, CRIT_RA(sp)
    lw      a0, CRIT_A0(sp)
    lw      a1, CRIT_A1(sp)
    lw      a2, CRIT_A2(sp)
    lw      a3, CRIT_A3(sp)
    lw      a4, CRIT_A4(sp)
    lw      a5, CRIT_A5(sp)
    lw      a6, CRIT_A6(sp)
    lw      a7, CRIT_A7(sp)
    lw      t3, CRIT_T3(sp)
    lw      t4, CRIT_T4(sp)
    lw      t5, CRIT_T5(sp)
    lw      t6, CRIT_T6(sp)
    lw      t2, CRIT_T2(sp)
    lw      t1, CRIT_T1(sp)
    lw      t0, CRIT_T0(sp)
    csrrw   sp, mscratch, sp
    mret

.Lleave_nested_prep:
    /* Nested prep:
     * - sp: nested frame base
     */

.Lrestore_nested:
    /* Nested restore contract:
     * - sp: nested frame base
     * Final state: sp restored to nested runtime sp, mscratch=0.
     */
    lw      t1, CRIT_MSTATUS(sp)
    csrw    mstatus, t1
    lw      t1, CRIT_MEPC(sp)
    csrw    mepc, t1
    lw      ra, CRIT_RA(sp)
    lw      a0, CRIT_A0(sp)
    lw      a1, CRIT_A1(sp)
    lw      a2, CRIT_A2(sp)
    lw      a3, CRIT_A3(sp)
    lw      a4, CRIT_A4(sp)
    lw      a5, CRIT_A5(sp)
    lw      a6, CRIT_A6(sp)
    lw      a7, CRIT_A7(sp)
    lw      t3, CRIT_T3(sp)
    lw      t4, CRIT_T4(sp)
    lw      t5, CRIT_T5(sp)
    lw      t6, CRIT_T6(sp)
    lw      t2, CRIT_T2(sp)
    lw      t1, CRIT_T1(sp)
    lw      t0, CRIT_T0(sp)
    addi    sp, sp, CRIT_SIZE
    csrw    mscratch, zero
    mret

/**
 * sys_context_switch -- voluntary context switch for K-mode threads.
 *
 * Called from C (kthread_yield, kthread_suspend, kthread_terminate) to
 * force an immediate reschedule.  Saves a minimal critical context
 * into sys_state.cur->crit_context, sets active_frame, and tail-jumps
 * to sys_trap_leave which performs the full dispatcher logic.
 *
 * Items written:
 *
 *   CRIT_MSTATUS [0]  Synthesized, not raw CSR.  mret reads this to set
 *                      privilege and interrupt state.  MPP=M (kthread
 *                      resumes in M-mode).  MPIE=current MIE (mret moves
 *                      MPIE->MIE, restoring the interrupt-enable state).
 *
 *   CRIT_MEPC    [1]  ra (C caller return address).  mret jumps here,
 *                      so execution resumes after the sys_context_switch()
 *                      call in the C function.
 *
 *   CRIT_MCAUSE  [2]  Zero.  Marks voluntary switch (not a hardware trap).
 *                      No effect on sys_trap_leave restore path.
 *
 *   CRIT_SP      [3]  Current sp.  (a) Runtime stack pointer restored via
 *                      mscratch swap at mret.  (b) Non-zero value serves as
 *                      top-level frame token for sys_trap_leave path split.
 *
 *   active_frame       Pointer to sys_state.cur->crit_context.  Required by
 *                      sys_trap_leave to locate the frame.
 *
 * Items NOT written:
 *
 *   CRIT_RA      [4]  Intentionally untouched.  Preserves kthread_return_handler
 *                      set at creation.  The C calling convention handles the
 *                      real call chain: non-leaf callers (kthread_yield, etc.)
 *                      save/restore ra on the stack.  CRIT_RA only takes effect
 *                      when the entry function itself returns.
 *
 *   t0-t6, a0-a7      Caller-saved registers.  The C compiler does not expect
 *                      them to survive function calls.  Stale values restored
 *                      by sys_trap_leave are harmless.
 */
.globl sys_context_switch
sys_context_switch:
    la      t6, sys_state
    lw      t0, SYS_STATE_CUR_OFFSET(t6)
    csrr    t1, mstatus
    andi    t2, t1, 8           /* isolate MIE (bit 3)              */
    slli    t2, t2, 4           /* shift to MPIE position (bit 7)   */
    li      t1, 0x1800          /* MPP = M-mode (bits 12:11)        */
    or      t1, t1, t2          /* combine MPP | MPIE               */
    sw      t1, CRIT_MSTATUS(t0)
    sw      ra, CRIT_MEPC(t0)
    sw      zero, CRIT_MCAUSE(t0)
    sw      sp, CRIT_SP(t0)
    sw      t0, SYS_STATE_ACTIVE_FRAME_OFFSET(t6)
    j       sys_trap_leave

/**
 * sys_context_restart -- reinitialize context for kthread restart.
 *
 * Called via inline asm 'j' from kthread_return_handler after the C
 * code has pre-set CRIT_RA and CRIT_A0 in the TCB.
 *
 *   a0 = new mepc (entry function)
 *   a1 = new sp   (stack top)
 *
 * Writes MSTATUS, MEPC, MCAUSE, SP into sys_state.cur->crit_context,
 * sets active_frame, then jumps to sys_trap_leave.
 */
.globl sys_context_restart
sys_context_restart:
    la      t6, sys_state
    lw      t0, SYS_STATE_CUR_OFFSET(t6)
    li      t1, 0x1880          /* MPP=M, MPIE=1                    */
    sw      t1, CRIT_MSTATUS(t0)
    sw      a0, CRIT_MEPC(t0)
    sw      zero, CRIT_MCAUSE(t0)
    sw      a1, CRIT_SP(t0)
    sw      t0, SYS_STATE_ACTIVE_FRAME_OFFSET(t6)
    j       sys_trap_leave
