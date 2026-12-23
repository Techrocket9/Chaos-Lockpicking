

# --- Chaos-Lockpicking research/secure_hash: per-update actor log (games/smm2/simhook.c). DRAFT, not installed. ---
# The despawn check, main+0x8d98c0 in v3.0.3 (first instruction: sub sp, sp, #0x70).
SUB_SP_0X70 = 0xD101C3FF


def _sim_actor(gen, addr):
    word = gen.words[(addr - gen.lo) // 4]
    if word != SUB_SP_0X70:
        raise SystemExit(f'patches.py: {addr:#x} is {word:#010x}, not the despawn check (not v3.0.3?)')
    orig = ' '.join(gen.render_single(gen.lift(addr), addr, None, set()))   # as mods/relax.py renders its originals
    return '{ extern void sim_actor_hook(Cpu *); sim_actor_hook(c); } ' + orig


PATCHES.update({MAIN + 0x8d98c0: _sim_actor})
