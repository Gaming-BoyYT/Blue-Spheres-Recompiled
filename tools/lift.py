"""Static translation of the verified World movement and collision routines.
The generated translation unit has direct branches and no instruction decoder.
Only supports operands and condition-code uses present in these two routines.
"""
from pathlib import Path
import re

conditions = {'beq':'z','bne':'!z','bmi':'neg','bpl':'!neg','bcc':'!carry',
              'bcs':'carry','bgt':'cmp>0','blt':'cmp<0','bra':'true'}


def operand(arg):
    if arg.startswith('#'):
        return arg[1:]
    if arg in ('%d0','%d1','%d2','%d3'):
        return arg[1:]
    if arg.startswith('0xffff'):
        return 'm.r' + arg[-4:]
    return {'%a1@':'board.cells[index]', '%a0@(64)':'vertical'}[arg]


def translate(addr, text):
    op, _, args = text.partition(' ')
    if op == 'rts':
        return 'return;'
    if op[:-1] in conditions:
        assert args.startswith('.L')
        return f'if ({conditions[op[:-1]]}) goto {args[1:]};'
    if text == 'jsr 0x1d4c:l':
        return 'd1 = sine[(d0 & 255)+64]; d0 = sine[d0 & 255];'
    if text == 'bsrs .+4':
        return 'collide();'
    if text in ('jsr 0x1380:l','jsr 0x1358:l','jmp 0x1358:l'):
        return 'event = uint8_t(d0);' + (' return;' if op=='jmp' else '')
    # Host cell index and collision queue replace the original A1/A2 pointers.
    hooks = {'lea 0xfffff100,%a1':'index = 0;',
             'lea %a1@(0,%d1:w),%a1':'index = d1 & 1023;',
             'movel %a1,%a2@(4)':'pending = index;',
             'moveb #2,%a2@':'contact = 2;', 'moveb #1,%a2@':'contact = 1;',
             'bsrw .+1562':'z = true;', 'bsrw .+1440':'z = true;'}
    if text in hooks:
        return hooks[text]
    if op == 'swap':
        return f'{operand(args)} = std::rotl({operand(args)},16);'
    if op == 'moveq':
        op = 'movel'
    if op in ('btst','bset'):
        bit, dest = map(operand,args.split(','))
        return f'z = !({dest} & (1u<<{bit}));' + (f'{dest} |= 1u<<{bit};' if op=='bset' else '')
    width = {'b':8,'w':16,'l':32}[op[-1]]
    u, s = f'uint{width}_t', f'int{width}_t'
    fields = list(map(operand,args.split(',')))
    dest = fields[-1]
    a,b = f'{u}({dest})',f'{u}({fields[0]})'
    name = op[:-1].rstrip('iq')
    if name == 'cmp':
        return f'z = {a} == {b}; carry = {a} < {b}; cmp = {s}({a}) - {s}({b});'
    if name == 'tst':
        return f'z = !{a}; neg = {s}({a})<0;'
    if name == 'muls':
        return f'{dest} = uint32_t(int16_t({a}) * int16_t({b}));'
    if name == 'move':
        value = b
    elif name == 'neg':
        value = '-'+a
    else:
        operator = {'add':'+','sub':'-','or':'|','and':'&','lsl':'<<','lsr':'>>'}[name]
        value = f'{a} {operator} {b}'
    assign = f'{u}({value})'
    if dest.startswith('d') and width < 32:
        assign = f'({dest} & ~uint32_t({u}(-1))) | {assign}'
    return f'{dest} = {assign}; z = !{a}; neg = {s}({a})<0;'


print('#include "game.h"\n#include <bit>')
for source, function in [('MovePlayer','movePlayer'), ('CollideCell','collide')]:
    listing = Path('build/disasm',source+'.s').read_text()
    targets = set(re.findall(r' \.L([0-9a-f]+)', listing))
    print(f'void Game::{function}() {{')
    print('[[maybe_unused]] uint32_t d0=0,d1=0,d2=0,d3=0,index=0;')
    print('[[maybe_unused]] bool z=false,neg=false,carry=false; [[maybe_unused]] int cmp=0;')
    for line in listing.splitlines():
        if not line.startswith('.L'):
            continue
        addr, ins = line[2:].split(':\t')
        if addr in targets:
            print('L'+addr+':')
        print('  '+translate(addr,ins)+' // '+addr+' '+ins)
    print('}')
