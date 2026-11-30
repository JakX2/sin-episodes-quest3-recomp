#!/usr/bin/env python3
"""Phase1793 independent source-only 227-table native32 RecvTable graph audit.

Parses the repository's original 2006 PE32 *metadata* headers, not source
engine executable bytes. Verifies all 211 static counts and type5 routes,
all 14 generic child shapes, 191 true class roots, source name/VA mapping,
and both old incomplete 224 and complete 227 table traversals.
"""
from __future__ import annotations
import argparse
import csv
import hashlib
import io
import json
from pathlib import Path
import re
import sys

ROOT=Path(__file__).resolve().parents[2]
MANIFEST_SHA="1bb6abd724e80af96a5df03d537e018b75224974f9bf6357b80d609a54051512"
# Phase1705 corrected only DT_OverlayVars.m_AnimOverlay +44; names unchanged.
PROPS_SHA="ee990e1ee8a57ffc095ac2fbd49b29619ac28259df4b683a275215446d34f045"

def need(ok:bool,what:str)->None:
    if not ok:raise ValueError("Phase1793: "+what)

def literal(source:str,name:str)->str:
    pat=r"\b"+re.escape(name)+r"\[\]\s*=\s*((?:\"[0-9a-f]+\"\s*)+);"
    found=re.search(pat,source,re.S)
    need(found is not None,"missing/invalid C++ source field "+name)
    return "".join(re.findall(r'\"([0-9a-f]+)\"',found.group(1)))

def shapes(source:str,name:str,expected:int)->list[tuple[int,int,int]]:
    pat=r"\b"+re.escape(name)+r"\s*\{\{(.*?)\}\};"
    found=re.search(pat,source,re.S)
    need(found is not None,"missing source array "+name)
    result=[]
    for raw in found.group(1).splitlines():
        # Two quoted names, followed by count,stride,parent and native
        # element type. Hex parent offsets may include the u suffix.
        row=re.search(r'\{\s*\"[^\"]+\"\s*,\s*\"[^\"]+\"\s*,'
                      r'\s*(\d+)\s*,\s*(\d+)\s*,'
                      r'\s*(?:0x[0-9a-fA-F]+|\d+)u?\s*,\s*(\d+)\s*\}',
                      raw)
        if row:result.append(tuple(map(int,row.groups())))
    need(len(result)==expected,"source array shape count "+name)
    return result

def verify(root:Path)->dict:
    include=root/"include"/"sin_compat"
    m=(include/"original_client_native32_recvtable_manifest.hpp").read_text()
    s=(include/"original_client_static_recvtable_links.hpp").read_text()
    classArr=(include/"original_client_nested_array_table.hpp").read_text()
    auxArr=(include/"original_client_aux_dynamic_receivers.hpp").read_text()
    csv_bytes=(root/"research/manifests/original_client_static_recvtable_names_phase1791.csv").read_bytes()
    need(hashlib.sha256(csv_bytes).hexdigest()==MANIFEST_SHA,
         "source original 211-table/VA/name manifest SHA-256")
    rows=list(csv.DictReader(io.StringIO(csv_bytes.decode("ascii"))))
    need(len(rows)==211,"static RecvTable source manifest rows")
    countsHex=literal(m,"kOriginalTableCountsHex")
    typesHex=literal(m,"kOriginalPropTypesHex")
    edgesHex=literal(s,"kSourceEdgesHex")
    genericsHex=literal(m,"kGenericNestedOuterHex")
    need(len(countsHex)==422 and len(typesHex)==1110 and
         len(edgesHex)==192*6 and len(genericsHex)==14*6,
         "source original encoded constants lengths")
    counts=[int(countsHex[i:i+2],16) for i in range(0,len(countsHex),2)]
    types=[int(v,16) for v in typesHex]
    prefixes=[0]
    for count in counts:prefixes.append(prefixes[-1]+count)
    need(prefixes[-1]==1110 and types.count(5)==207,
         "1110 static original native props / 207 native type5")
    props_bytes=(root/"research/manifests/original_client_static_recvprops_phase1704.csv").read_bytes()
    need(hashlib.sha256(props_bytes).hexdigest()==PROPS_SHA,
         "exact original 1110 static RecvProp source names manifest SHA-256")
    props_names=list(csv.DictReader(io.StringIO(props_bytes.decode("utf-8"))))
    need(len(props_names)==1110,
         "original static RecvProp name count")
    overlay=props_names[prefixes[197]]
    need(overlay["name"]=="m_AnimOverlay" and
         overlay["plus44_value"]=="0" and
         overlay["plus44_semantics"]=="special_overlay_zero_initialized",
         "Phase1705 source-proven overlay +44 field")
    source_name_set=set()
    for i in range(211):
        for j in range(counts[i]):
            row=props_names[prefixes[i]+j]
            name=row["name"]
            need(int(row["table_ordinal"])==i and
                 int(row["property_slot"])==j and
                 row["table"]==rows[i]["original_recvtable_name"] and
                 int(row["native_type"])==types[prefixes[i]+j] and
                 bool(name) and len(name)<=127,
                 "source original static property name and type "+str((i,j)))
            source_name_set.add(name)
    need(len(source_name_set)==665,
         "original 665 unique static RecvProp names")
    names=set()
    tableVAS=set()
    for i,r in enumerate(rows):
        need(int(r["table_ordinal"])==i and
             int(r["source_property_count"])==counts[i],
             "original source table ordinal or count "+str(i))
        label=r["original_recvtable_name"]
        va=int(r["original_recvtable_va"],16)
        need(label and label not in names and va not in tableVAS,
             "duplicate source RecvTable name or source VA")
        names.add(label);tableVAS.add(va)
    need(rows[196]["original_recvtable_name"]=="DT_Animationlayer" and
         rows[197]["original_recvtable_name"]=="DT_OverlayVars" and
         rows[210]["original_recvtable_name"]=="DT_HL2Local",
         "source source auxiliary ordinals drift")
    need(all(int(rows[i-1]["original_recvtable_va"],16)<
                 int(rows[i]["original_recvtable_va"],16)
                 for i in range(192,211)),
         "20 original source auxiliary tables must be native-VA sorted")
    classList=[line.split("|") for line in
        (root/"research/manifests/original_client_class_catalog_phase1696.tsv").read_text().splitlines()
        if line and not line.startswith("#")]
    need(len(classList)==191 and all(int(classList[i][4],16)==
        int(rows[i]["original_recvtable_va"],16) for i in range(191)),
        "original ClientClass+0x0C source table mapping")
    ordinary=[]
    generic=[]
    for i in range(0,len(edgesHex),6):
        ordinary.append(tuple(int(edgesHex[i+j:i+j+2],16) for j in (0,2,4)))
    for i in range(0,len(genericsHex),6):
        generic.append(tuple(int(genericsHex[i+j:i+j+2],16) for j in (0,2,4)))
    classes=shapes(classArr,"kOriginalShapes",11)
    auxiliary=shapes(auxArr,"kSourceShapes",3)
    generated=classes+auxiliary
    need(len(generated)==14 and sum(x[0] for x in generated)==691,
         "source 14 generated array shapes / 691 elements")
    routes:dict[tuple[int,int],list[int]]={}
    for parent,slot,child in ordinary:
        need(parent<211 and child<211 and slot<counts[parent],
             "source static child route index")
        routes.setdefault((parent,slot),[]).append(child)
    for k,(parent,slot,shape) in enumerate(generic):
        need(parent<211 and slot<counts[parent] and shape==k,
             "source generic child source ordinal")
        routes.setdefault((parent,slot),[]).append(211+k)
    routes.setdefault((197,0),[]).append(226)
    for i in range(211):
        for j in range(counts[i]):
            key=(i,j)
            need((types[prefixes[i]+j]==5)==(key in routes),
                 "source type5 coverage "+str(key))
            if key in routes:
                need(len(routes[key])==1,"ambiguous original type5 source edge")
    need(len(routes)==207,"all original type5 destinations classified")
    child={p:[route[0] for (t,_),route in routes.items() if t==p]
           for p in range(211)}
    for index in range(211,225):child[index]=[]
    child[225]=[]
    child[226]=[225]+[196]*15
    props=counts+[x[0] for x in generated]+[1,16]
    need(len(props)==227 and sum(props)==1818,
         "original source complete 227-table/1818-prop shape")

    def walk(special:bool)->tuple[int,int,int,int]:
        reached=set()
        type5=0
        blocked=0
        def visit(t:int)->None:
            nonlocal type5,blocked
            if t in reached:return
            need(0<=t<227,"invalid original source child destination")
            reached.add(t)
            if t<211:
                for j in range(counts[t]):
                    if types[prefixes[t]+j]!=5:continue
                    type5+=1
                    if t==197 and j==0 and not special:
                        blocked+=1
                        continue
                    visit(routes[t,j][0])
            elif t==226:
                type5+=16
                for item in child[t]:visit(item)
        for t in range(191):visit(t)
        return len(reached),sum(props[t] for t in reached),type5,blocked
    old=walk(False)
    completed=walk(True)
    need(old==(224,1796,207,1),
         "original default incomplete rooted graph must fail closed")
    need(completed==(227,1818,223,0),
         "source completed 227-table/1818-property/223 type5 graph")
    return {
        "status":"ORIGINAL_SOURCE_227_TABLE_GRAPH_MANIFEST_VERIFIED",
        "original_static_tables":211,
        "original_static_props":1110,
        "exact_original_static_prop_names":len(props_names),
        "unique_original_static_prop_names":len(source_name_set),
        "source_native_type5_props":207,
        "source_static_edges":192,
        "source_generic_edges":14,
        "source_special_overlay_edges":1,
        "original_auxiliary_static_tables":20,
        "generic_generated_array_tables":14,
        "generic_generated_props":691,
        "incomplete_rooted_tables":old[0],
        "incomplete_rooted_props":old[1],
        "incomplete_blocked_type5":old[3],
        "complete_rooted_tables":completed[0],
        "complete_rooted_props":completed[1],
        "complete_nested_type5":completed[2],
        "original_files_executed":False,
        "retail_vclient011_slot5_enabled":False,
    }

if __name__=="__main__":
    try:
        p=argparse.ArgumentParser(description=__doc__)
        p.add_argument("--root",type=Path,default=ROOT)
        args=p.parse_args()
        print(json.dumps(verify(args.root),indent=2,sort_keys=True))
    except (OSError,ValueError,UnicodeError) as error:
        print("FAIL Phase1793:",str(error),file=sys.stderr)
        sys.exit(1)
