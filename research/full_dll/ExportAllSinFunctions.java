// Export every internal function Ghidra has discovered, including thunks.
 // Run as a post-script after full analysis. Output stays outside the repo.
 // @category SiN
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileResults;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.FunctionIterator;
import java.nio.file.*;
import java.nio.charset.StandardCharsets;
import java.io.*;

public class ExportAllSinFunctions extends GhidraScript {
    private static String tsv(String s) {
        return s == null ? "" : s.replace('\t', ' ').replace('\r', ' ').replace('\n', ' ');
    }
    @Override public void run() throws Exception {
        String[] args = getScriptArgs();
        if (args.length != 1) throw new IllegalArgumentException("Expected output directory");
        Path root = Paths.get(args[0]).resolve(currentProgram.getName());
        Files.createDirectories(root);
        DecompInterface dec = new DecompInterface();
        long ok = 0, failed = 0;
        try {
            dec.toggleCCode(true);
            dec.toggleSyntaxTree(true);
            dec.setSimplificationStyle("decompile");
            if (!dec.openProgram(currentProgram))
                throw new IOException("Cannot initialize decompiler: " + dec.getLastMessage());
            try (BufferedWriter index = Files.newBufferedWriter(root.resolve("functions.tsv"), StandardCharsets.UTF_8);
                 BufferedWriter code = Files.newBufferedWriter(root.resolve("all_functions.c"), StandardCharsets.UTF_8)) {
                index.write("address\tname\tbody_bytes\tthunk\tstatus\tdiagnostic\n");
                FunctionIterator it = currentProgram.getFunctionManager().getFunctions(true);
                while (it.hasNext()) {
                    monitor.checkCancelled();
                    Function f = it.next();
                    String addr = f.getEntryPoint().toString();
                    String status = "failed", detail = "";
                    try {
                        DecompileResults r = dec.decompileFunction(f, 90, monitor);
                        if (r.decompileCompleted() && r.getDecompiledFunction() != null) {
                            code.write("\n/* " + addr + " " + f.getName().replace("*/","* /") + " */\n");
                            code.write(r.getDecompiledFunction().getC());
                            code.newLine();
                            status = "ok";
                        } else {
                            detail = r.getErrorMessage();
                        }
                    } catch (Exception e) {
                        detail = e.toString();
                    }
                    monitor.checkCancelled();
                    if (status.equals("ok")) ok++; else failed++;
                    index.write(addr + "\t" + tsv(f.getName(true)) + "\t" +
                        f.getBody().getNumAddresses() + "\t" + f.isThunk() + "\t" +
                        status + "\t" + tsv(detail) + "\n");
                    index.flush();
                    code.flush();
                }
            }
        } finally {
            dec.dispose();
        }
        Files.write(root.resolve("completed.txt"),
            ("ok=" + ok + "\nfailed=" + failed + "\n").getBytes(StandardCharsets.UTF_8));
        println("Decompilation pass complete: " + ok + " ok, " + failed + " failed");
    }
}
