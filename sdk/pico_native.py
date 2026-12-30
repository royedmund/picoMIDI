"""picoMIDI SDK for native 6502 code generators using asm6502.ASM.

Emit the foreground PICO_TRANSFER convention without a RAM descriptor.
Constants shared by several DCB fields need only one LDA. Dynamic fields
are supplied separately by the caller. Do not emit any calls in a VBI.
"""
DCB, SIOV, PICO = 0x300, 0xe459, 0x6d
ROWS, COLS, TEXT = 24, 40, 8


def fields(a, pairs):
    """Group constant stores by value. Only A and flags change."""
    groups = {}
    for index, value in pairs:
        if not 0 <= index < 12 or not 0 <= value <= 255:
            raise ValueError((index, value))
        groups.setdefault(value, []).append(index)
    for value, offsets in groups.items():
        a.i(0xa9, value)
        for index in offsets:
            a.a(0x8d, DCB + index)


def submit(a):
    # SIOV supplies the error sign. CLD preserves it for the caller.
    if not hasattr(a, "_sdk_sio"):
        a._sdk_sio = set()
    a._sdk_sio.add(len(a.b))
    a.a(0x20, SIOV)
    a.e(0xd8)


def transfer(a, dst, timeout, command=None, size=None, direction=0x40):
    """AUX bytes already saved. A shared read stub inherits command and size."""
    if (command is None) != (size is None) or direction not in (0x40, 0x80):
        raise ValueError('invalid transfer')
    if not 0x400 <= dst <= 65536 - (size or 1) or not 1 <= timeout <= 255:
        raise ValueError('invalid buffer or timeout')
    fixed = [(0, PICO), (1, 1), (3, direction), (4, dst & 255),
             (5, dst >> 8), (6, timeout), (7, 0), (9, 0)]
    if command is not None:
        if not 1 <= size <= 255:
            raise ValueError('invalid Pico packet size')
        fixed += [(2, command), (8, size)]
    elif direction != 0x40:
        raise ValueError('shared stub is read only')
    fields(a, fixed)
    submit(a)


def disk_probe(a, unit, dst):
    """Only the two existing diagnostic reads. Never expose a write."""
    sector, length, timeout = {1: (1, 128, 2), 2: (4, 256, 3)}[unit]
    if not 0x400 <= dst <= 65536 - length:
        raise ValueError('invalid sector buffer')
    fields(a, enumerate((0x31, unit, 0x52, 0x40, dst & 255, dst >> 8,
                         timeout, 0, length & 255, length >> 8, sector, 0)))
    submit(a)


def cells(a, label, src, dst, width, dynamic=False):
    """Same native cells and inverse bit as PD1. Avoid unchanged stores."""
    if not 1 <= width <= COLS:
        raise ValueError('invalid row width')
    if dynamic:
        # X holds a validated row. Patch only addresses from the local table.
        for offset, table in enumerate(('low', 'high'), 1):
            a.a(0xbd, table)
            for suffix in ('_cmp', '_put'):
                a.a(0x8d, label + suffix, offset)
    a.i(0xa2, width - 1)
    a.label(label)
    a.a(0xbd, src)
    a.label(label + '_cmp')
    a.a(0xdd, dst)
    a.e(0xf0, 3)  # BEQ skips STA abs,X
    a.label(label + '_put')
    a.a(0x9d, dst)
    a.e(0xca)
    a.r(0x10, label)


def wifi_row(a, buf, screen, full):
    """Adapt validated WF1 text to the panel renderer without a second poll.

    WF1 puts its row at 5 rather than PD1's 4. Both start cells at 8.
    The application owns the row tables, borders and any wrapped characters.
    """
    a.a(0xae, buf + 5)
    a.i(0xe0, ROWS)
    a.e(0x90, 3)  # BCC skips JMP for rows 0..23
    a.a(0x4c, 'loop')
    cells(a, 'copy', buf + TEXT, screen, COLS if full else COLS - 2, True)
    a.a(0x4c, 'loop')

def studio(a, dst, service, key, toggle):
    """Emit a single Studio request. Alternate toggle between 8 and 0."""
    if service not in (226, 227, 228, 229, 230, 240, 241) or toggle not in (8, 0):
        raise ValueError("Studio service or retry bit")
    fields(a, [(10, key), (11, service | toggle)])
    transfer(a, dst, 5, command=120, size=64)


def pad(a, dst, app):
    """One panel poll. Use an apps.def ID or zero to acknowledge and close."""
    if not 0 <= app <= 46:
        raise ValueError("Unknown application")
    fields(a, [(10, app), (11, 231)])
    transfer(a, dst, 3, command=120, size=64)


def verify_transport(a):
    """Reject unregistered direct SIO calls in the staged 6502 generators."""
    import re
    found = {m.start() for m in re.finditer(b'\x20\x59\xe4', a.b)}
    if found != getattr(a, '_sdk_sio', set()) or b'\x4c\x59\xe4' in a.b:
        raise ValueError(f'Unregistered SIOV site in generator at {a.base:04X}')
    if any(a.b[i+3:i+4] != b'\xd8' for i in found):
        raise ValueError('Missing CLD after SIOV')


def vga_row(a, tag, dst):
    """Copy the complete GFX1 row before substituting dynamic characters."""
    a.i(0xa2,83)
    a.label(tag+'copy')
    a.a(0xbd,tag)
    a.a(0x9d,dst)
    a.e(0xca)
    a.r(0x10,tag+'copy')


class VerifiedRoutine(bytes):
    """Nested assembler output retains validated call positions."""


def routine(a):
    code = VerifiedRoutine(a.finish())
    verify_transport(a)
    code.sites = tuple(getattr(a, '_sdk_sio', ()))
    return code


def append_routine(a, code):
    if not isinstance(code, VerifiedRoutine):
        raise ValueError('Missing SDK routine metadata')
    if not hasattr(a, '_sdk_sio'):
        a._sdk_sio = set()
    a._sdk_sio.update(len(a.b)+i for i in code.sites)
    a.e(*code)
