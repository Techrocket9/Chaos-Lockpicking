// Pre-script: split the flat NSO image into text/rodata/data blocks with proper permissions and add bss.
import ghidra.app.script.GhidraScript;
import ghidra.program.model.mem.*;
import ghidra.program.model.address.*;
public class SplitBlocks extends GhidraScript {
    public void run() throws Exception {
        String[] a = getScriptArgs();
        long ro = Long.decode(a[0]), da = Long.decode(a[1]), bss = Long.decode(a[2]);
        Memory m = currentProgram.getMemory();
        MemoryBlock b = m.getBlocks()[0];
        long end = b.getEnd().getOffset() + 1;
        m.split(b, toAddr(ro));
        MemoryBlock r = m.getBlock(toAddr(ro));
        m.split(r, toAddr(da));
        MemoryBlock d = m.getBlock(toAddr(da));
        b.setName(".text"); b.setPermissions(true, false, true);
        r.setName(".rodata"); r.setPermissions(true, false, false);
        d.setName(".data"); d.setPermissions(true, true, false);
        m.createUninitializedBlock(".bss", toAddr(end), bss, false).setPermissions(true, true, false);
    }
}
