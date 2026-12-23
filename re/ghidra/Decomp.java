// Post-script: decompile the functions containing the given addresses; write <outdir>/<addr>.c
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.address.*;
import java.io.*;
public class Decomp extends GhidraScript {
    public void run() throws Exception {
        String[] a = getScriptArgs();
        DecompInterface di = new DecompInterface();
        di.openProgram(currentProgram);
        for (int i = 1; i < a.length; i++) {
            Address ad = toAddr(Long.decode(a[i]));
            Function f = getFunctionContaining(ad);
            if (f == null) { disassemble(ad); f = createFunction(ad, null); }
            if (f == null) { println("no function at " + a[i]); continue; }
            DecompileResults r = di.decompileFunction(f, 180, monitor);
            String c = r.decompileCompleted() ? r.getDecompiledFunction().getC() : ("// FAILED: " + r.getErrorMessage());
            try (PrintWriter w = new PrintWriter(new File(a[0], String.format("%08x.c", f.getEntryPoint().getOffset())))) { w.print(c); }
        }
    }
}
