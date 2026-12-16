#!/usr/bin/env python3
"""Register coolearth on the Pi-Sat (and unregister example). Safe to re-run.
   Usage: python3 pi_install.py [cfs folder]"""
import os, re, shutil, sys

CFS = sys.argv[1] if len(sys.argv) > 1 else "/home/pi/pi-sat/cfs"
DEFS = os.path.join(CFS, "rpi_defs")
NAMES = ["targets.cmake", "cpu1_cfe_es_startup.scr", "cpu1_osk_to_pkt_tbl.json",
         "cpu1_osk_sch_msgtbl.json", "cpu1_osk_sch_schtbl.json"]

def die(msg):
    sys.exit("ERROR: " + msg + "  (nothing was written)")

text = {}
for name in NAMES:
    with open(os.path.join(DEFS, name), newline="") as f:
        text[name] = f.read()

# 1. build list
def fix_applist(m):
    apps = [a for a in m.group(2).split() if a not in ("example", "coolearth")]
    return m.group(1) + " ".join(apps + ["coolearth"]) + ")"
t, n = re.subn(r"(?m)^(SET\(cpu1_APPLIST )([^)]*)\)", fix_applist, text["targets.cmake"])
if n != 1: die("cpu1_APPLIST not found in targets.cmake")
text["targets.cmake"] = t

# 2. startup script: must be above the first '!' line
lines = [l for l in text["cpu1_cfe_es_startup.scr"].splitlines(True)
         if not re.match(r"CFE_APP,\s*/cf/(example|coolearth)\.so", l)]
bang = next((i for i, l in enumerate(lines) if l.startswith("!")), None)
if bang is None: die("no '!' line in the startup script")
lines.insert(bang, "CFE_APP, /cf/coolearth.so,    COOLEARTH_AppMain,   COOLEARTH,     90,   16384, 0x0, 0;\n")
text["cpu1_cfe_es_startup.scr"] = "".join(lines)

# 3. KIT_TO: forward our telemetry to the ground
t = text["cpu1_osk_to_pkt_tbl.json"]
if "COOLEARTH_HK_TLM_MID" not in t:
    entry = ('"packet": {\n'
             '         "name": "COOLEARTH_HK_TLM_MID",\n'
             '         "stream-id": "\\u0A10",\n'
             '         "dec-id": 2576,\n'
             '         "priority": 0,\n'
             '         "reliability": 0,\n'
             '         "buf-limit": 4,\n'
             '         "filter": { "type": 2, "X": 1, "N": 1, "O": 0}\n'
             '      },\n\n      ')
    t, n = re.subn(r'("packet": \{\s*"name": "TEST_APP_HK_TLM_MID")',
                   lambda m: entry + m.group(1), t, count=1)
    if n != 1: die("TEST_APP_HK_TLM_MID not found in the KIT_TO table")
    text["cpu1_osk_to_pkt_tbl.json"] = t

# 4. KIT_SCH: the spare message 100 becomes our 4 s tick
#    8177 = original, 6662 = example (old guide), 6673 = coolearth
t, n = re.subn(r'("id":\s*100,\s*"stream-id":\s*)(8177|6662|6673),',
               r"\g<1>6673,", text["cpu1_osk_sch_msgtbl.json"])
if n != 1: die("message 100 not found in the KIT_SCH message table")
text["cpu1_osk_sch_msgtbl.json"] = t
t, n = re.subn(r'("name":\s*"TEST",[^}]*?"enabled":\s*)"(?:true|false)"',
               r'\g<1>"true"', text["cpu1_osk_sch_schtbl.json"])
if n != 1: die("TEST activity not found in the KIT_SCH schedule table")
text["cpu1_osk_sch_schtbl.json"] = t

# write only after every edit worked; keep the first backup
for name in NAMES:
    path = os.path.join(DEFS, name)
    if not os.path.exists(path + ".pre_coolearth"):
        shutil.copy(path, path + ".pre_coolearth")
    with open(path, "w", newline="") as f:
        f.write(text[name])
    print("OK", name)
print("coolearth registered. Now build.")
