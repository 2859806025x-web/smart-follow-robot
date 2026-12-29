# -*- coding: utf-8 -*-
"""Assemble a complete STM32CubeIDE (Eclipse CDT managed build) project for
SmartFollow_H743 from the ported Boring H743 sources + reference CubeIDE files.
"""
import os, shutil, re
import xml.etree.ElementTree as ET

DST = r"C:\Users\wzx\Desktop\zzz\SmartFollow_H743"
SRC = r"C:\Users\wzx\Documents\deepseek\output\pdoa_car\h743_boring_follow"
REF = r"C:\Users\wzx\Desktop\zzz\_ref_h743\Firmware"
IOC_SRC = r"C:\Users\wzx\Desktop\zzz\_h743_test\SmartFollow_H743.ioc"
PROJ = "SmartFollow_H743"

# 1. copy Core / Drivers / Components
for d in ["Core/Src", "Core/Inc", "Drivers", "Components"]:
    s = os.path.join(SRC, d)
    t = os.path.join(DST, d)
    if os.path.isdir(s):
        shutil.copytree(s, t, dirs_exist_ok=True)
        print("copied", d)

# 2. startup + linker script
startup_dir = os.path.join(DST, "Core", "Startup")
os.makedirs(startup_dir, exist_ok=True)
shutil.copyfile(os.path.join(REF, "Core", "Startup", "startup_stm32h743igtx.s"),
                os.path.join(startup_dir, "startup_stm32h743xx.s"))
# Boring's system_stm32h7xx.c has no ExitRun0Mode(); remove the reference call.
_sp = os.path.join(startup_dir, "startup_stm32h743xx.s")
_s = open(_sp, "r", encoding="utf-8").read()
_s = _s.replace("/* Call the ExitRun0Mode function to configure the power supply */\n", "")
_s = _s.replace("  bl  ExitRun0Mode\n", "")
open(_sp, "w", encoding="utf-8").write(_s)
ld = open(os.path.join(REF, "STM32H743IGTX_FLASH.ld"), "r", encoding="utf-8").read()
ld = ld.replace("1024Kbytes FLASH and 1056Kbytes RAM", "2048Kbytes FLASH and 1056Kbytes RAM")
ld = ld.replace(
    "  FLASH (rx)     : ORIGIN = 0x08000000, LENGTH = 512K\n  FLASH2 (rx)    : ORIGIN = 0x08100000, LENGTH = 512K",
    "  FLASH (rx)     : ORIGIN = 0x08000000, LENGTH = 2048K")
open(os.path.join(DST, "STM32H743VITX_FLASH.ld"), "w", encoding="utf-8", newline="\n").write(ld)
print("linked script FLASH lines:", [l for l in ld.splitlines() if "ORIGIN" in l][:5])

# 3. ioc
if os.path.exists(IOC_SRC):
    shutil.copyfile(IOC_SRC, os.path.join(DST, PROJ + ".ioc"))
    print("copied ioc")

# 4. settings and .project
if os.path.isdir(os.path.join(REF, ".settings")):
    shutil.copytree(os.path.join(REF, ".settings"), os.path.join(DST, ".settings"), dirs_exist_ok=True)
proj_xml = open(os.path.join(REF, ".project"), "r", encoding="utf-8").read()
proj_xml = proj_xml.replace("<name>TFG</name>", "<name>%s</name>" % PROJ)
open(os.path.join(DST, ".project"), "w", encoding="utf-8", newline="\n").write(proj_xml)

# 5. .cproject
cp_xml = open(os.path.join(REF, ".cproject"), "r", encoding="utf-8").read()
# parse without processing instructions
cp_xml_body = re.sub(r'^<\?xml[^>]*\?>\s*', '', cp_xml, count=1)
cp_xml_body = re.sub(r'^<\?fileVersion[^>]*\?>\s*', '', cp_xml_body, count=1)
root = ET.fromstring(cp_xml_body)

INCS = [
    "../Core/Inc",
    "../Drivers/STM32H7xx_HAL_Driver/Inc",
    "../Drivers/STM32H7xx_HAL_Driver/Inc/Legacy",
    "../Drivers/CMSIS/Device/ST/STM32H7xx/Include",
    "../Drivers/CMSIS/Include",
    "../Components/BSP",
    "../Components/BSP/pdoa",
    "../Components/BSP/follow",
    "../Components/BSP/motor",
]
DEFS = ["DEBUG", "USE_PWR_LDO_SUPPLY", "USE_HAL_DRIVER", "STM32H743xx"]
LINKER = "${workspace_loc:/${ProjName}/STM32H743VITX_FLASH.ld}"
DEFAULTS = (
    "com.st.stm32cube.ide.common.services.build.inputs.revA.1.0.6 || Debug || true || Executable || "
    "com.st.stm32cube.ide.mcu.gnu.managedbuild.option.toolchain.value.workspace || STM32H743VITx || 0 || 0 || "
    "arm-none-eabi- || ${gnu_tools_for_stm32_compiler_path} || " + " | ".join(INCS) + " || " + " | ".join(INCS) +
    " ||  || USE_HAL_DRIVER | STM32H743xx ||  || Drivers | Core | Components ||  ||  || " + LINKER +
    " || true || NonSecure ||  || secure_nsclib.o ||  || None ||  ||  || "
)


def set_list(opt, values):
    for lv in list(opt.findall("listOptionValue")):
        opt.remove(lv)
    for v in values:
        lv = ET.SubElement(opt, "listOptionValue")
        lv.set("builtIn", "false")
        lv.set("value", v)


for cc in root.iter("cconfiguration"):
    cfg_name = cc.attrib.get("name", "")
    for tc in cc.iter("toolChain"):
        for opt in tc.findall("option"):
            sup = opt.attrib.get("superClass", "")
            if sup.endswith("option.target_mcu"):
                opt.set("value", "STM32H743VITx")
            elif sup.endswith("debug.option.cpuclock"):
                opt.set("value", "480")
            elif sup.endswith("option.defaults"):
                opt.set("value", DEFAULTS)
        for tool in list(tc.findall("tool")):
            sup = tool.attrib.get("superClass", "")
            if sup.endswith("tool.c.compiler") or sup.endswith("tool.cpp.compiler"):
                for opt in tool.findall("option"):
                    osup = opt.attrib.get("superClass", "")
                    if osup.endswith("option.definedsymbols"):
                        set_list(opt, DEFS)
                    elif osup.endswith("option.includepaths"):
                        set_list(opt, INCS)
                # make sure required options exist even if reference lacked them
                have_defs = any(o.attrib.get("superClass", "").endswith("option.definedsymbols") for o in tool.findall("option"))
                have_inc = any(o.attrib.get("superClass", "").endswith("option.includepaths") for o in tool.findall("option"))
                if not have_defs:
                    o = ET.SubElement(tool, "option", {"id": tool.attrib.get("id", "") + ".definedsymbols", "name": "Define symbols (-D)", "superClass": "com.st.stm32cube.ide.mcu.gnu.managedbuild.tool.c.compiler.option.definedsymbols", "valueType": "definedSymbols"})
                    set_list(o, DEFS)
                if not have_inc:
                    o = ET.SubElement(tool, "option", {"id": tool.attrib.get("id", "") + ".includepaths", "name": "Include paths (-I)", "superClass": "com.st.stm32cube.ide.mcu.gnu.managedbuild.tool.c.compiler.option.includepaths", "valueType": "includePath"})
                    set_list(o, INCS)
            elif sup.endswith("tool.assembler"):
                for opt in tool.findall("option"):
                    osup = opt.attrib.get("superClass", "")
                    if osup.endswith("option.includepaths"):
                        set_list(opt, INCS)
                    elif osup.endswith("option.definedsymbols"):
                        set_list(opt, ["DEBUG"])
            elif sup.endswith("tool.c.linker"):
                # clear children and add script option + inputType
                for ch in list(tool):
                    tool.remove(ch)
                opt = ET.SubElement(tool, "option")
                opt.attrib.update({
                    "id": "com.st.stm32cube.ide.mcu.gnu.managedbuild.tool.c.linker.option.script.1001",
                    "name": "Linker Script (-T)",
                    "superClass": "com.st.stm32cube.ide.mcu.gnu.managedbuild.tool.c.linker.option.script",
                    "value": LINKER,
                    "valueType": "string",
                })
                inp = ET.SubElement(tool, "inputType")
                inp.attrib.update({
                    "id": "com.st.stm32cube.ide.mcu.gnu.managedbuild.tool.c.linker.input.1001",
                    "superClass": "com.st.stm32cube.ide.mcu.gnu.managedbuild.tool.c.linker.input",
                })
                a1 = ET.SubElement(inp, "additionalInput")
                a1.attrib.update({"kind": "additionalinputdependency", "paths": "$(USER_OBJS)"})
                a2 = ET.SubElement(inp, "additionalInput")
                a2.attrib.update({"kind": "additionalinput", "paths": "$(LIBS)"})
            elif sup.endswith("tool.cpp.linker"):
                for ch in list(tool):
                    tool.remove(ch)
                opt = ET.SubElement(tool, "option")
                opt.attrib.update({
                    "id": "com.st.stm32cube.ide.mcu.gnu.managedbuild.tool.cpp.linker.option.script.1002",
                    "name": "Linker Script (-T)",
                    "superClass": "com.st.stm32cube.ide.mcu.gnu.managedbuild.tool.cpp.linker.option.script",
                    "value": LINKER,
                    "valueType": "string",
                })
                inp = ET.SubElement(tool, "inputType")
                inp.attrib.update({
                    "id": "com.st.stm32cube.ide.mcu.gnu.managedbuild.tool.cpp.linker.input.1002",
                    "superClass": "com.st.stm32cube.ide.mcu.gnu.managedbuild.tool.cpp.linker.input",
                })
                a1 = ET.SubElement(inp, "additionalInput")
                a1.attrib.update({"kind": "additionalinputdependency", "paths": "$(USER_OBJS)"})
                a2 = ET.SubElement(inp, "additionalInput")
                a2.attrib.update({"kind": "additionalinput", "paths": "$(LIBS)"})
    for se in cc.iter("sourceEntries"):
        for e in list(se.findall("entry")):
            se.remove(e)
        for name in ["Core", "Drivers", "Components"]:
            e = ET.SubElement(se, "entry")
            e.attrib.update({
                "flags": "VALUE_WORKSPACE_PATH|RESOLVED",
                "kind": "sourcePath",
                "name": name,
            })

# rebuild xml
body = ET.tostring(root, encoding="unicode")
body = body.replace("TFG", PROJ)
body = body.replace("STM32H743IGTx", "STM32H743VITx")
body = body.replace("STM32H743IGTX_FLASH.ld", "STM32H743VITX_FLASH.ld")
out = '<?xml version="1.0" encoding="UTF-8" standalone="no"?>\n<?fileVersion 4.0.0?>\n' + body + "\n"
open(os.path.join(DST, ".cproject"), "w", encoding="utf-8", newline="\n").write(out)
print("wrote .cproject len", len(out))

# 6. show settings files
for f in os.listdir(os.path.join(DST, ".settings")) if os.path.isdir(os.path.join(DST, ".settings")) else []:
    print("settings:", f)
    if f.endswith(".prefs"):
        print(open(os.path.join(DST, ".settings", f), "r", encoding="utf-8", errors="replace").read()[:1000])
print("done")
