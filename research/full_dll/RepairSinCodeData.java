// Reclassify explicitly reviewed code ranges previously defined as data.
// Never clear a unit spanning a boundary or any existing function/instruction.
// @category SiN
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileResults;
import ghidra.program.model.listing.*;
import ghidra.program.model.address.*;
import ghidra.program.model.mem.MemoryBlock;
import java.nio.file.*;
import java.nio.charset.StandardCharsets;
import java.io.*;

public class RepairSinCodeData extends GhidraScript {
    private static String flat(String s) {
        return s==null?"":s.replace('\t',' ').replace('\r',' ').replace('\n',' ');
    }
    @Override public void run() throws Exception {
        String[] args=getScriptArgs();
        if(args.length!=2)throw new IllegalArgumentException("reviewed start,end file and output dir");
        Path root=Paths.get(args[1]);Files.createDirectories(root);
        Listing list=currentProgram.getListing();
        FunctionManager fm=currentProgram.getFunctionManager();
        DecompInterface dec=new DecompInterface();
        long success=0,created=0,total=0;
        try {
            dec.toggleCCode(true);dec.setSimplificationStyle("decompile");
            if(!dec.openProgram(currentProgram))throw new IOException(dec.getLastMessage());
            try(BufferedWriter ledger=Files.newBufferedWriter(root.resolve("repair_ledger.tsv"),StandardCharsets.UTF_8);
                BufferedWriter code=Files.newBufferedWriter(root.resolve("repair_functions.c"),StandardCharsets.UTF_8)){
                ledger.write("address\tend\tstatus\tdecompile_status\tname\tdiagnostic\n");
                for(String line:Files.readAllLines(Paths.get(args[0]),StandardCharsets.UTF_8)){
                    monitor.checkCancelled();
                    if(line.trim().isEmpty())continue;
                    String[] words=line.trim().split(",");
                    Address a=toAddr(Long.parseUnsignedLong(words[0],16));
                    Address b=toAddr(Long.parseUnsignedLong(words[1],16));
                    AddressSet set=new AddressSet(a,b);
                    String status="rejected",ds="",name="",diag="";
                    try {
                        MemoryBlock block=currentProgram.getMemory().getBlock(a);
                        Data start=list.getDefinedDataContaining(a),end=list.getDefinedDataContaining(b);
                        if(block==null||!block.isExecute()||!block.isInitialized()||!block.contains(b))
                            diag="invalid memory";
                        else if(start==null||!start.getMinAddress().equals(a))
                            diag="not defined data beginning";
                        else if(end!=null&&end.getMaxAddress().compareTo(b)>0)
                            diag="data crosses end";
                        else if(fm.getFunctionsOverlapping(set).hasNext()||list.getInstructions(set,true).hasNext()||list.getInstructionContaining(a)!=null)
                            diag="existing code overlaps";
                        else {
                            clearListing(a,b);
                            disassemble(a);
                            Function f=createFunction(a,null);
                            if(f==null){status="create_failed";}
                            else {
                                status="created";created++;name=f.getName(true);
                                if(!set.contains(f.getBody()))diag="created body extends beyond reviewed range";
                                dec.flushCache();
                                DecompileResults r=dec.decompileFunction(f,90,monitor);
                                if(r.decompileCompleted()&&r.getDecompiledFunction()!=null){
                                    ds="ok";success++;
                                    code.write("\n/* "+a+" "+f.getName().replace("*/","* /")+" */\n");
                                    code.write(r.getDecompiledFunction().getC());code.newLine();
                                } else {ds="failed";diag+=" "+r.getErrorMessage();}
                            }
                        }
                    }catch(Exception e){diag+=" "+e.toString();}
                    ledger.write(a+"\t"+b+"\t"+status+"\t"+ds+"\t"+flat(name)+"\t"+flat(diag)+"\n");
                    ledger.flush();code.flush();total++;
                }
            }
        }finally{dec.dispose();}
        Files.writeString(root.resolve("completed.txt"),"total="+total+"\ncreated="+created+"\nok="+success+"\n");
    }
}
