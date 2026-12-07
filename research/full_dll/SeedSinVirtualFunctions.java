// Second pass: use independently validated RTTI slot targets as candidate entry points.
// Do not force function creation over data, instruction interiors, or existing function bodies.
// @category SiN
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileResults;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.*;
import ghidra.program.model.mem.MemoryBlock;
import java.nio.file.*;
import java.nio.charset.StandardCharsets;
import java.io.*;

public class SeedSinVirtualFunctions extends GhidraScript {
    private static String flat(String s) {
        return s == null ? "" : s.replace('\t',' ').replace('\r',' ').replace('\n',' ');
    }
    @Override public void run() throws Exception {
        String[] args = getScriptArgs();
        if (args.length != 2) throw new IllegalArgumentException("Expected addresses.txt output-directory");
        Path out = Paths.get(args[1]);
        Files.createDirectories(out);
        Listing listing = currentProgram.getListing();
        FunctionManager fm = currentProgram.getFunctionManager();
        DecompInterface dec = new DecompInterface();
        long created=0, exported=0, failed=0, total=0;
        try {
            dec.toggleCCode(true);
            dec.setSimplificationStyle("decompile");
            if (!dec.openProgram(currentProgram))
                throw new IOException("Cannot initialize decompiler: " + dec.getLastMessage());
            try (BufferedWriter ledger = Files.newBufferedWriter(out.resolve("seed_ledger.tsv"), StandardCharsets.UTF_8);
                 BufferedWriter code = Files.newBufferedWriter(out.resolve("seed_functions.c"), StandardCharsets.UTF_8)) {
                ledger.write("address\tseed_status\tdecompile_status\tname\tdiagnostic\n");
                for (String line : Files.readAllLines(Paths.get(args[0]),StandardCharsets.UTF_8)) {
                    monitor.checkCancelled();
                    if (line.trim().isEmpty()) continue;
                    Address addr = toAddr(Long.parseUnsignedLong(line.trim(),16));
                    String status="unprocessed", decomp="", name="", diagnostic="";
                    try {
                        MemoryBlock block=currentProgram.getMemory().getBlock(addr);
                        Function existing=fm.getFunctionAt(addr), containing=fm.getFunctionContaining(addr);
                        Instruction inst=listing.getInstructionContaining(addr);
                        Data data=listing.getDefinedDataContaining(addr);
                        if (block==null || !block.isExecute() || !block.isInitialized()) status="not_executable";
                        else if (existing!=null) {status="already_entry"; name=existing.getName(true);}
                        else if (containing!=null) {status="inside_function"; name=containing.getName(true);}
                        else if (inst!=null && !inst.getAddress().equals(addr)) status="instruction_interior";
                        else if (data!=null) status="defined_data";
                        else {
                            if (inst==null) disassemble(addr);
                            if (listing.getInstructionAt(addr)==null) status="no_instruction";
                            else {
                                Function f=createFunction(addr,null);
                                if (f==null) status="create_failed";
                                else {
                                    status="created"; created++; name=f.getName(true);
                                    dec.flushCache();
                                    DecompileResults r=dec.decompileFunction(f,45,monitor);
                                    if (r.decompileCompleted() && r.getDecompiledFunction()!=null) {
                                        code.write("\n/* "+addr+" "+f.getName().replace("*/","* /")+" */\n");
                                        code.write(r.getDecompiledFunction().getC());code.newLine();
                                        code.flush();decomp="ok";exported++;
                                    } else {decomp="failed";failed++;diagnostic=r.getErrorMessage();}
                                }
                            }
                        }
                    } catch(Exception e) {
                        if (status.equals("created")) {decomp="failed";failed++;}
                        else status="exception";
                        diagnostic=e.toString();
                    }
                    monitor.checkCancelled();
                    ledger.write(addr+"\t"+status+"\t"+decomp+"\t"+flat(name)+"\t"+flat(diagnostic)+"\n");
                    ledger.flush();total++;
                }
            }
        } finally {dec.dispose();}
        Files.writeString(out.resolve("seed_completed.txt"),"total="+total+"\ncreated="+created+"\nexported="+exported+"\nfailed="+failed+"\n");
        println("Seed pass: "+total+" checked, "+created+" created, "+exported+" exported, "+failed+" failed");
    }
}
