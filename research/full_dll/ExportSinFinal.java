// Re-export all functions from the enriched Ghidra database. Separate fallback
// simplification output and machine instructions from normal decompiler results.
// @category SiN
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileResults;
import ghidra.program.model.listing.*;
import ghidra.program.model.address.*;
import java.nio.file.*;
import java.nio.charset.StandardCharsets;
import java.io.*;

public class ExportSinFinal extends GhidraScript {
    private static String flat(String s) {
        return s == null ? "" : s.replace('\t',' ').replace('\r',' ').replace('\n',' ');
    }
    private static String marker(Function f) {
        return "\n/* "+f.getEntryPoint()+" "+f.getName().replace("*/","* /")+" */\n";
    }
    private DecompInterface open(String style) throws IOException {
        DecompInterface d = new DecompInterface();
        d.toggleCCode(true);
        d.setSimplificationStyle(style);
        if (!d.openProgram(currentProgram)) {
            String msg=d.getLastMessage();
            d.dispose();
            throw new IOException(msg);
        }
        return d;
    }
    @Override public void run() throws Exception {
        String[] args = getScriptArgs();
        if (args.length != 1) throw new IllegalArgumentException("Expected output directory");
        Path root=Paths.get(args[0]);
        Files.createDirectories(root);
        DecompInterface dec=open("decompile");
        DecompInterface fallback=null;
        long ok=0, failed=0, normalized=0, total=0;
        try (BufferedWriter ledger=Files.newBufferedWriter(root.resolve("functions.tsv"),StandardCharsets.UTF_8);
             BufferedWriter code=Files.newBufferedWriter(root.resolve("all_functions.c"),StandardCharsets.UTF_8);
             BufferedWriter alternate=Files.newBufferedWriter(root.resolve("fallback_normalize.c"),StandardCharsets.UTF_8);
             BufferedWriter asm=Files.newBufferedWriter(root.resolve("failed_functions.asm"),StandardCharsets.UTF_8)) {
            ledger.write("address\tname\tbody_bytes\tthunk\tstatus\tdiagnostic\tfallback_status\tfallback_diagnostic\tcalling_convention\tbody_ranges\n");
            FunctionIterator it=currentProgram.getFunctionManager().getFunctions(true);
            while(it.hasNext()) {
                monitor.checkCancelled();
                Function f=it.next();
                String status="failed",diagnostic="",fb="",fbd="";
                try {
                    DecompileResults r=dec.decompileFunction(f,90,monitor);
                    if(r.decompileCompleted() && r.getDecompiledFunction()!=null) {
                        code.write(marker(f));code.write(r.getDecompiledFunction().getC());code.newLine();
                        status="ok";
                    } else diagnostic=r.getErrorMessage();
                } catch(Exception e) {diagnostic=e.toString();}
                monitor.checkCancelled();
                if(status.equals("ok"))ok++;
                else {
                    failed++;
                    try {
                        if(fallback==null)fallback=open("normalize");
                        DecompileResults r=fallback.decompileFunction(f,90,monitor);
                        if(r.decompileCompleted() && r.getDecompiledFunction()!=null) {
                            alternate.write(marker(f));alternate.write(r.getDecompiledFunction().getC());alternate.newLine();
                            fb="ok";normalized++;
                        } else {fb="failed";fbd=r.getErrorMessage();}
                    } catch(Exception e){fb="failed";fbd=e.toString();}
                    asm.write(marker(f));
                    InstructionIterator instr=currentProgram.getListing().getInstructions(f.getBody(),true);
                    while(instr.hasNext()){
                        Instruction i=instr.next();
                        asm.write(i.getAddress()+"\t"+i.toString()+"\n");
                    }
                    alternate.flush();asm.flush();
                }
                StringBuilder ranges=new StringBuilder();
                AddressRangeIterator ri=f.getBody().getAddressRanges();
                while(ri.hasNext()){
                    AddressRange ar=ri.next();
                    if(ranges.length()>0)ranges.append(';');
                    ranges.append(ar.getMinAddress()).append('-').append(ar.getMaxAddress());
                }
                ledger.write(f.getEntryPoint()+"\t"+flat(f.getName(true))+"\t"+f.getBody().getNumAddresses()+"\t"+f.isThunk()+"\t"+status+"\t"+flat(diagnostic)+"\t"+fb+"\t"+flat(fbd)+"\t"+flat(f.getCallingConventionName())+"\t"+ranges+"\n");
                total++;
                if(total%100==0){ledger.flush();code.flush();}
            }
        } finally {
            if(fallback!=null)fallback.dispose();
            dec.dispose();
        }
        Files.writeString(root.resolve("completed.txt"),"total="+total+"\nok="+ok+"\nfailed="+failed+"\nnormalized="+normalized+"\n");
        println("Final export: "+total+" functions, "+ok+" normal, "+failed+" failures, "+normalized+" normalized fallbacks");
    }
}
