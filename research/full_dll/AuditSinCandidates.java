// Non-destructive audit of suspected entry points in an enriched PE32 project.
// @category SiN
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.*;
import ghidra.program.model.mem.MemoryBlock;
import ghidra.program.model.symbol.Reference;
import ghidra.program.model.symbol.ReferenceIterator;
import java.nio.file.*;
import java.nio.charset.StandardCharsets;
import java.io.*;

public class AuditSinCandidates extends GhidraScript {
    @Override public void run() throws Exception {
        String[] args = getScriptArgs();
        if (args.length != 2) throw new IllegalArgumentException("addresses output");
        Listing listing = currentProgram.getListing();
        FunctionManager fm = currentProgram.getFunctionManager();
        try (BufferedWriter out = Files.newBufferedWriter(Paths.get(args[1]), StandardCharsets.UTF_8)) {
            out.write("address\tstatus\tfunction\tfirst_bytes\tcall_refs\tjump_refs\tdata_refs\tother_refs\n");
            for (String line : Files.readAllLines(Paths.get(args[0]),StandardCharsets.UTF_8)) {
                monitor.checkCancelled();
                if (line.trim().isEmpty()) continue;
                Address a = toAddr(Long.parseUnsignedLong(line.trim(),16));
                MemoryBlock block = currentProgram.getMemory().getBlock(a);
                Function f = fm.getFunctionContaining(a);
                Instruction inst = listing.getInstructionContaining(a);
                Data data = listing.getDefinedDataContaining(a);
                String status, name = f == null ? "" : f.getName(true);
                if (block == null || !block.isExecute() || !block.isInitialized()) status="not_executable";
                else if (fm.getFunctionAt(a) != null) status="entry";
                else if (f != null) status="inside_function";
                else if (inst != null && !inst.getAddress().equals(a)) status="instruction_interior";
                else if (data != null) status="defined_data";
                else if (inst != null) status="unowned_instruction";
                else status="undefined";
                StringBuilder hex=new StringBuilder();
                if (block!=null && block.isInitialized()) {
                    byte[] bytes=new byte[12];
                    int n=currentProgram.getMemory().getBytes(a,bytes);
                    for(int i=0;i<n;i++) hex.append(String.format("%02x",bytes[i]&255));
                }
                int calls=0,jumps=0,dat=0,other=0;
                ReferenceIterator refs=currentProgram.getReferenceManager().getReferencesTo(a);
                while(refs.hasNext()){
                    Reference ref=refs.next();
                    if(ref.getReferenceType().isCall())calls++;
                    else if(ref.getReferenceType().isJump())jumps++;
                    else if(ref.getReferenceType().isData())dat++;
                    else other++;
                }
                out.write(a+"\t"+status+"\t"+name.replace('\t',' ')+"\t"+hex+"\t"+calls+"\t"+jumps+"\t"+dat+"\t"+other+"\n");
            }
        }
        println("Candidate audit complete");
    }
}
