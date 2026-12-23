# --- Chaos-Lockpicking: the points of the game where games/smm2/lockhook.c looks in (all v3.0.3) ---
def _lock_point(what, code, expect=None):
    """Put `code` at one instruction of the game; OWN in it stands for what the generator makes of that instruction.
    With `expect`, the instruction must be that one: another build of the game stops here."""
    def render(gen, addr):
        found = gen.words[(addr - gen.lo) >> 2]
        if expect not in (None, found):
            raise SystemExit(f'Chaos-Lockpicking: no {what} at main+{addr - MAIN:#x} (found {found:08x}, expected '
                             f'{expect:08x}); the hooks are for game version 3.0.3')
        if 'OWN' not in code:
            return code
        return code.replace('OWN', ' '.join(gen.render_single(gen.lift(addr), addr, None, set())))
    return render


BLR_X8 = 0xD63F0100   # a virtual call: its target is in x8

# every sead::Random::getU32 call (two copies of the function), written out in place of its first instruction, ldp w8, w9, [x0]
_lock_rng = _lock_point('getU32', '{ extern void lock_rng_hook(Cpu *); lock_rng_hook(c); } '
                        'c->x[8] = LD32(c->x[0]); c->x[9] = LD32(c->x[0] + 4);', 0x29402408)
# each actor's update, called in the actor list's loop, which has two forms (lock_actor: per-profile time, skip, fnprof)
_lock_actor = _lock_point('actor update call',
                          '{ extern void lock_actor(Cpu *, uint64_t); lock_actor(c, c->x[8]); }', BLR_X8)

PATCHES.update({
    MAIN + 0x186240: _lock_rng,
    MAIN + 0x29a150: _lock_rng,
    MAIN + 0xd5f4e0: _lock_actor,
    MAIN + 0xd5f738: _lock_actor,
    # every call of the enemy base's death function, after its first instruction
    MAIN + 0x128e8f0: _lock_point('enemy death function',
                                  'OWN { extern void lock_enemy_die(Cpu *); lock_enemy_die(c); }', 0xD10143FF),
    # the scene's per-frame update (lock_tick: LOCK_TRIALS runs it many times)
    MAIN + 0x178ee68: _lock_point('scene update call',
                                  '{ extern void lock_tick(Cpu *, uint64_t); lock_tick(c, c->x[8]); }', BLR_X8),
    # the job queues' "run and wait", and their begin (lock_jq: a forked trial runs the workers' shares itself)
    MAIN + 0x29e0b0: _lock_point('job queue wait',
                                 '{ extern int lock_jq(Cpu *); if (lock_jq(c)) return; } OWN', 0xA9BD57F6),
    MAIN + 0x29df00: _lock_point('job queue begin',
                                 '{ extern void lock_jq_begin(Cpu *); lock_jq_begin(c); } OWN', 0xF81C0FF7),
    # the spawn check of a spawner's record (LOCK_CAP_OUT): its entry, and its one way out (w0 the answer: 1 refuses)
    MAIN + 0xd88890: _lock_point('spawn check', '{ extern void lock_cap_in(Cpu *); lock_cap_in(c); } OWN', 0xF81E0FF3),
    MAIN + 0xd88a7c: _lock_point('spawn check', '{ extern void lock_cap_out(Cpu *); lock_cap_out(c); } OWN', 0xA9417BFD),
})

# Functions a trial child can be told not to run (lock_skip_fn, LOCK_TRIAL_SKIP_FN): finding what a trial does not need.
# Each returns at once when its index is switched on.
SKIPPABLE = [0xda61e0, 0x3eb5f0, 0xdbd210, 0xda6830, 0xe4da80, 0xda4200, 0x639650, 0x8b9490, 0xe3b260, 0x13281b0,
             0x132ee70, 0xf98000, 0xe2a1e0, 0xe2aa70, 0x11daed0, 0x137f800, 0x63a540, 0x17a7f70]
for _i, _at in enumerate(SKIPPABLE):
    PATCHES[MAIN + _at] = _lock_point(
        'skippable function', f'{{ extern int lock_skip_fn(Cpu *, int); if (lock_skip_fn(c, {_i})) return; }} OWN')
