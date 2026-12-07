// Preserve recovered datamap aliases as function comments, not guessed symbols.
// @category SiN
import ghidra.app.script.GhidraScript;
import ghidra.program.model.listing.Function;
import java.nio.file.*;
import java.nio.charset.StandardCharsets;
import java.io.*;
public class AnnotateSinCallbacks extends GhidraScript {
 public void run() throws Exception {
  String[] args=getScriptArgs();
  if(args.length!=2)throw new IllegalArgumentException("annotation TSV, audit TSV");
  int count=0,missing=0;
  try(BufferedWriter w=Files.newBufferedWriter(Paths.get(args[1]),StandardCharsets.UTF_8)){
   w.write("address\tstatus\taliases\n");
   for(String line:Files.readAllLines(Paths.get(args[0]),StandardCharsets.UTF_8)){
    monitor.checkCancelled();
    if(line.isEmpty())continue;
    String[] cols=line.split("\\t",2);
    Function f=getFunctionAt(toAddr(Long.parseUnsignedLong(cols[0],16)));
    if(f==null){missing++;w.write(cols[0]+"\tmissing\t"+cols[1]+"\n");continue;}
    String marker="SiN datamap evidence (aliases, not verified C++ signatures): "+cols[1];
    String prior=f.getComment();
    if(prior==null||prior.isEmpty())f.setComment(marker);
    else if(!prior.contains(marker))f.setComment(prior+"\n"+marker);
    count++;w.write(cols[0]+"\tannotated\t"+cols[1]+"\n");
   }
  }
  println("Callback annotation: "+count+" annotated, "+missing+" missing");
 }
}
