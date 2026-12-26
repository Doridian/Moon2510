/* The scripts' code run without a processor for it (docs/PORT.md, "Scripts").

   A script is i386 code of a small compiler's: 25 instructions, whose memory
   operands are the variables ([esi + n]) and the function's frame
   ([ebp + n]) only (docs/SCRIPTS.md, "Entering a script"; tools/eco_c.py).
   Players' mods have scripts of a later build of it, which makes four more:
   inc and dec of eax, and `and` and `or` of a register with a place.
   This reads them one by one. A cell is 32 bits, whatever the machine's
   addresses are: a text is its offset in the script's strings, a
   variable's address its offset from variables_at, a place on the stack its
   offset there. Anything the compiler doesn't make, or that leaves the
   script's code, stack or variables, ends the run with a reason.

   In C, so that tools/eco_c_harness.c runs it beside the original's code. */
#ifndef MOON_ECO_MACHINE_H
#define MOON_ECO_MACHINE_H

#include <stdint.h>
#include <string.h>

enum {
    ECO_STACK_BYTES = 8192,
    ECO_OWNER = -12                     /* [esi - 12]: what the script belongs to */
};
#ifndef ECO_LONGEST
#define ECO_LONGEST 100000000           /* instructions: each loop counts itself out long before */
#endif

/* A native call: where its rel32 is in the code, and its number */
typedef struct EcoLink {
    uint32_t place;
    uint32_t native;
} EcoLink;

typedef struct EcoMachine {
    const uint8_t *code;
    uint32_t code_size;
    const EcoLink *links;               /* by their place */
    uint32_t link_count;
    int32_t *variables;
    uint32_t variables_size;            /* in bytes */
    uint32_t variables_at;              /* the cell that is their address */
    int32_t owner;                      /* the word at ECO_OWNER */
    /* A native called with its arguments, the first one first, of which
       there are `available` on the stack; how many it took, or -1 when it
       can't be called */
    int (*native)(struct EcoMachine *machine, uint32_t native, const int32_t *arguments,
                  uint32_t available, int32_t *answer);
    void *user;

    const char *error;                  /* 0, or why the run ended before its return */
    uint32_t error_at;                  /* and where */
} EcoMachine;

static uint32_t eco_word_at(const uint8_t *bytes)
{
    return bytes[0] | (uint32_t)bytes[1] << 8 | (uint32_t)bytes[2] << 16 | (uint32_t)bytes[3] << 24;
}

/* The function at `entry`, with the variables as its first argument and
   `count` more: what it leaves in eax. machine->error says whether it got
   to its end */
static int32_t eco_run(EcoMachine *machine, uint32_t entry, const int32_t *arguments, uint32_t count)
{
    enum { AX, CX, DX, BX, SP, BP, SI, DI };
    static const uint32_t RETURN_TO_CALLER = 0xffffffffu;
    int32_t stack[ECO_STACK_BYTES / 4];
    uint32_t reg[8] = {0, 0, 0, 0, 0, 0, 0, 0};
    const uint8_t *code = machine->code;
    uint32_t size = machine->code_size;
    uint32_t pc = entry, at = entry, i;
    uint32_t left = ECO_LONGEST;
    int equal = 0, less = 0;            /* the flags, as the conditional jumps read them */

    machine->error = 0;
    machine->error_at = 0;

#define ECO_FAIL(why) do { machine->error = (why); machine->error_at = at; return 0; } while (0)
#define ECO_NEED(n) do { if (size - pc < (uint32_t)(n)) ECO_FAIL("the code ends"); } while (0)
#define ECO_PUSH(value) do { \
        uint32_t pushed_ = (uint32_t)(value); \
        if (reg[SP] < 4) ECO_FAIL("the stack is full"); \
        reg[SP] -= 4; \
        stack[reg[SP] / 4] = (int32_t)pushed_; \
    } while (0)
#define ECO_POP(to) do { \
        if (reg[SP] > ECO_STACK_BYTES - 4) ECO_FAIL("the stack is empty"); \
        (to) = (uint32_t)stack[reg[SP] / 4]; \
        reg[SP] += 4; \
    } while (0)
#define ECO_WORD(to) do { ECO_NEED(4); (to) = eco_word_at(code + pc); pc += 4; } while (0)

    if (count > 16)
        ECO_FAIL("too many arguments");
    reg[SP] = ECO_STACK_BYTES;
    for (i = count; i-- > 0;)
        ECO_PUSH(arguments[i]);
    ECO_PUSH(machine->variables_at);
    ECO_PUSH(RETURN_TO_CALLER);

    for (;;) {
        uint32_t op, field = 0, value = 0, to_register = 0;
        int32_t *place = 0;
        int32_t fixed = 0;              /* the owner's word, which is only read */

        at = pc;
        if (pc >= size)
            ECO_FAIL("outside the code");
        if (!--left)
            ECO_FAIL("it runs without end");
        op = code[pc++];

        /* the operand of a ModRM byte: a register, a variable or the frame's */
        if (op == 0x03 || op == 0x2b || op == 0x3b || op == 0x21 || op == 0x31 || op == 0x83
            || op == 0x89 || op == 0x8b || op == 0x8d || op == 0xf7 || op == 0x0b || op == 0x23) {
            uint32_t modrm, mod, rm;
            ECO_NEED(1);
            modrm = code[pc++];
            mod = modrm >> 6;
            field = modrm >> 3 & 7;
            rm = modrm & 7;
            if (mod == 3) {
                to_register = 1;
                place = (int32_t *)&reg[rm];
                if (op == 0x8d)
                    ECO_FAIL("the address of a register");
            } else {
                uint32_t offset = 0;
                if (op == 0x8d && field == SP)
                    ECO_FAIL("the stack moved");
                if (rm != SI && rm != BP)
                    ECO_FAIL("memory other than a variable or the frame");
                if (mod == 1) {
                    ECO_NEED(1);
                    offset = code[pc++];
                    if (offset & 0x80)
                        offset |= 0xffffff00u;
                } else if (mod == 2)
                    ECO_WORD(offset);
                else if (rm == BP)
                    ECO_FAIL("a fixed address");
                offset += reg[rm];
                if (offset & 3)
                    ECO_FAIL("a place not on a word");
                if (rm == SI)
                    offset -= machine->variables_at;
                if (rm == BP) {
                    if (op == 0x8d)
                        ECO_FAIL("the address of a place in the frame");
                    if (offset >= ECO_STACK_BYTES || offset < reg[SP])
                        ECO_FAIL("outside the frame");
                    place = &stack[offset / 4];
                } else if (op == 0x8d) {
                    if (offset / 4 >= machine->variables_size / 4)
                        ECO_FAIL("the address of something outside the variables");
                    reg[field] = machine->variables_at + offset;
                    continue;
                } else if (offset / 4 < machine->variables_size / 4)
                    place = &machine->variables[offset / 4];
                else if (offset == (uint32_t)ECO_OWNER && op != 0x89) {
                    fixed = machine->owner;
                    place = &fixed;
                } else
                    ECO_FAIL("outside the variables");
            }
            value = (uint32_t)*place;
        }

        switch (op) {
        case 0x50: case 0x51: case 0x52: case 0x53: case 0x55: case 0x56: case 0x57:
            ECO_PUSH(reg[op & 7]);
            break;
        case 0x58: case 0x59: case 0x5a: case 0x5b: case 0x5d: case 0x5e: case 0x5f:
            ECO_POP(reg[op & 7]);
            break;

        case 0xb8: case 0xb9: case 0xba: case 0xbb: case 0xbe: case 0xbf:
            ECO_WORD(value);
            reg[op & 7] = value;
            break;
        case 0x8b:
            if (field == SP && !(to_register && place == (int32_t *)&reg[BP] && !(value & 3)
                                 && value <= ECO_STACK_BYTES && value >= reg[SP]))
                ECO_FAIL("the stack moved");
            reg[field] = value;
            break;
        case 0x89:
            if (to_register && place == (int32_t *)&reg[SP]) {
                if (field != BP || (reg[BP] & 3) || reg[BP] > ECO_STACK_BYTES || reg[BP] < reg[SP])
                    ECO_FAIL("the stack moved");
            }
            *place = (int32_t)reg[field];
            break;

        /* the arithmetic: the operand's, or a constant with eax */
        case 0x05: case 0x0d: case 0x25: case 0x2d: case 0x35: case 0x3d:
        case 0x03: case 0x0b: case 0x23: case 0x2b: case 0x3b: case 0x21: case 0x31: case 0x83: {
            uint32_t *result;
            uint32_t a, b, which;
            if (op == 0x83) {
                ECO_NEED(1);
                b = code[pc++];
                if (b & 0x80)
                    b |= 0xffffff00u;
                which = field;
                result = (uint32_t *)place;
                if (!to_register)
                    ECO_FAIL("not the compiler's");
                if (result == &reg[SP]) {
                    /* room for the locals, which start as nothing here */
                    if (which != 5 || (b & 3) || b > reg[SP])
                        ECO_FAIL("the stack moved");
                    for (i = 0; i < b; i += 4)
                        stack[(reg[SP] - b + i) / 4] = 0;
                }
            } else if ((op & 7) == 5) {
                ECO_WORD(b);
                which = op >> 3;
                result = &reg[AX];
            } else {
                which = op >> 3;
                if (op == 0x21 || op == 0x31) {     /* these two have the operand first */
                    if (!to_register || place == (int32_t *)&reg[SP])
                        ECO_FAIL("not the compiler's");
                    result = (uint32_t *)place;
                    b = reg[field];
                } else {
                    result = &reg[field];
                    b = value;
                    if (field == SP)
                        ECO_FAIL("the stack moved");
                }
            }
            a = *result;
            switch (which) {
            case 0:
                *result = a + b;
                less = (int64_t)(int32_t)a + (int32_t)b < 0;
                equal = a + b == 0;
                break;
            case 1: *result = a | b; break;
            case 4: *result = a & b; break;
            case 6: *result = a ^ b; break;
            case 5: *result = a - b;    /* and as the comparison: */
            /* fall through */
            case 7:
                less = (int32_t)a < (int32_t)b;
                equal = a == b;
                break;
            default:
                ECO_FAIL("not the compiler's");
            }
            if (which == 1 || which == 4 || which == 6) {
                less = (int32_t)*result < 0;
                equal = *result == 0;
            }
            break;
        }

        /* ++ and --: the carry that these leave alone is read by no jump here */
        case 0x40: case 0x48: {
            int32_t by = op == 0x40 ? 1 : -1;
            less = (int64_t)(int32_t)reg[AX] + by < 0;
            reg[AX] += (uint32_t)by;
            equal = reg[AX] == 0;
            break;
        }

        case 0x99:
            reg[DX] = reg[AX] & 0x80000000u ? 0xffffffffu : 0;
            break;
        case 0xf7:
            if (field == 3) {
                if (!to_register || place == (int32_t *)&reg[SP])
                    ECO_FAIL("not the compiler's");
                *(uint32_t *)place = 0u - value;
                less = (int32_t)value > 0;
                equal = value == 0;
            } else if (field == 5) {
                int64_t product = (int64_t)(int32_t)reg[AX] * (int32_t)value;
                reg[AX] = (uint32_t)product;
                reg[DX] = (uint32_t)((uint64_t)product >> 32);
            } else if (field == 7) {
                int64_t dividend = (int64_t)((uint64_t)reg[DX] << 32 | reg[AX]);
                int32_t divisor = (int32_t)value;
                int64_t quotient;
                if (divisor == 0)
                    ECO_FAIL("a division by 0");
                if (divisor == -1 && dividend < -(int64_t)INT32_MAX)
                    ECO_FAIL("a division's result too large");
                quotient = dividend / divisor;
                if (quotient > INT32_MAX || quotient < INT32_MIN)
                    ECO_FAIL("a division's result too large");
                reg[AX] = (uint32_t)quotient;
                reg[DX] = (uint32_t)(dividend % divisor);
            } else
                ECO_FAIL("not the compiler's");
            break;

        case 0x0f: {
            int taken;
            uint32_t condition;
            ECO_NEED(1);
            condition = code[pc++];
            ECO_WORD(value);
            switch (condition) {
            case 0x84: taken = equal; break;
            case 0x85: taken = !equal; break;
            case 0x8c: taken = less; break;
            case 0x8d: taken = !less; break;
            case 0x8e: taken = less || equal; break;
            case 0x8f: taken = !less && !equal; break;
            default: ECO_FAIL("not the compiler's");
            }
            if (taken)
                pc += value;
            break;
        }
        case 0xe9:
            ECO_WORD(value);
            pc += value;
            break;

        case 0xe8: {
            uint32_t where = pc, low = 0, high = machine->link_count;
            ECO_WORD(value);
            while (low < high) {
                uint32_t middle = low + (high - low) / 2;
                if (machine->links[middle].place < where)
                    low = middle + 1;
                else
                    high = middle;
            }
            if (low < machine->link_count && machine->links[low].place == where) {
                int32_t answer = 0;
                int taken = machine->native(machine, machine->links[low].native,
                                            &stack[reg[SP] / 4],
                                            (ECO_STACK_BYTES - reg[SP]) / 4, &answer);
                if (taken < 0)
                    ECO_FAIL(machine->error ? machine->error : "a native that can't be called");
                if ((uint32_t)taken > (ECO_STACK_BYTES - reg[SP]) / 4)
                    ECO_FAIL("a native took more than the stack has");
                reg[SP] += (uint32_t)taken * 4;
                reg[AX] = (uint32_t)answer;
            } else {
                ECO_PUSH(pc);
                pc += value;
            }
            break;
        }

        case 0xc2: case 0xc3: {
            uint32_t back, popped = 0;
            if (op == 0xc2) {
                ECO_NEED(2);
                popped = code[pc] | (uint32_t)code[pc + 1] << 8;
            }
            ECO_POP(back);
            if (back == RETURN_TO_CALLER)
                return (int32_t)reg[AX];
            if ((popped & 3) || popped > ECO_STACK_BYTES - reg[SP])
                ECO_FAIL("the stack is empty");
            reg[SP] += popped;
            pc = back;
            break;
        }

        default:
            ECO_FAIL("not the compiler's");
        }
    }

#undef ECO_FAIL
#undef ECO_NEED
#undef ECO_PUSH
#undef ECO_POP
#undef ECO_WORD
}

#endif
