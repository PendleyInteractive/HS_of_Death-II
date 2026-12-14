"""Install the vendor upscaler plugins into Unreal/Plugins for this engine build.

AMD FSR 4.1.2 (MIT, https://gpuopen.com/learn/ue-fsr/) ships builds up to UE 5.8, and NVIDIA's DLSS 4.5
package (NVIDIA RTX SDK EULA, https://developer.nvidia.com/rtx/dlss/get-started) ships a beta for UE 5.9
Preview 2 only. Both include source, so the prebuilt module binaries are removed and Unreal Build Tool
recompiles the modules against the installed engine. The vendor runtime libraries (amd_fidelityfx_*.dll,
nvngx_*.dll, sl.*.dll) are kept as shipped.

The plugins are not committed: they are large and the NVIDIA EULA restricts redistribution of the package.
Run with the engine Python and -I:
  python -I Tools/install_upscalers.py --fsr <UE-FSR-4_1_2/FSR-580> --dlss <DLSS package>/Plugins
"""
import argparse, json, pathlib, re, shutil, sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
DEST = ROOT / "Unreal" / "Plugins"
DLSS = ["DLSS", "StreamlineCore", "StreamlineDLSSG", "StreamlineReflex", "StreamlineNGXCommon"]
ENGINE = "5.9.0"
# Module binaries built for another engine build; UBT rebuilds them. Everything else in Binaries stays.
MODULE = re.compile(r"^(UnrealEditor|UnrealGame|HSII)[-.].*|.*\.modules$|.*\.target$", re.I)


def install(src: pathlib.Path, name: str) -> None:
    if not (src / f"{name}.uplugin").is_file():
        sys.exit(f"missing {src / (name + '.uplugin')}")
    out = DEST / name
    if out.exists():
        shutil.rmtree(out)
    shutil.copytree(src, out, ignore=shutil.ignore_patterns("Intermediate"))
    dropped = 0
    for f in list((out / "Binaries").rglob("*")) if (out / "Binaries").exists() else []:
        if f.is_file() and MODULE.match(f.name):
            f.unlink()
            dropped += 1
    plugin = out / f"{name}.uplugin"
    data = json.loads(plugin.read_text(encoding="utf-8-sig"))
    data["Installed"] = False
    data["EngineVersion"] = ENGINE
    plugin.write_text(json.dumps(data, indent="\t") + "\n", encoding="utf-8")
    print(f"installed {name}: removed {dropped} prebuilt module files")


ENGINE_SRC = ROOT.parent / "UE_5.9" / "Engine" / "Source" / "Runtime"
# FSR replicates two private engine classes per engine version (FFXShared/Public/*Versions/*_5_8_0.h are
# the 5.8 class bodies with includes stripped). For 5.9 the same extraction is made from this engine's headers.
FSR_MIRRORS = [("SlateApplication", "FSlateApplication", "Slate/Public/Framework/Application/SlateApplication.h"),
               ("RDGBuilder", "FRDGBuilder", "RenderCore/Public/RenderGraphBuilder.h")]


def class_body(text: str, name: str) -> str:
    start = re.search(rf"^class {name}\b[^;]*?\{{", text, re.M | re.S)
    if not start:
        sys.exit(f"class {name} not found")
    depth, i = 0, start.end() - 1
    while True:
        depth += {"{": 1, "}": -1}.get(text[i], 0)
        if depth == 0:
            break
        i += 1
    return text[start.start():text.index(";", i) + 1]


# Inline bodies in the 5.9 FRDGBuilder that read FRDGPass/FRDGBuffer members granted only to the real class by
# friendship. FSR never calls them; as declarations they leave the replica's layout unchanged.
FSR_FRIEND_ONLY = {"RDGBuilder": ["GetEpilogueBarrierPassHandle", "GetPrologueBarrierPassHandle",
                                  "AddToPrologueBarriersToEnd", "AddToEpilogueBarriersToEnd",
                                  "GetPassPipeline", "AcquireReservedCommitHandle"]}


def drop_bodies(text: str, names: list) -> str:
    for name in names:
        m = re.search(rf"\b{name}\([^;{{]*\)\s*(const\s*)?\{{", text)
        if not m:
            sys.exit(f"inline {name} not found")
        depth, i = 0, m.end() - 1
        while True:
            depth += {"{": 1, "}": -1}.get(text[i], 0)
            if depth == 0:
                break
            i += 1
        text = text[:m.end() - 1].rstrip() + ";" + text[i + 1:]
    return text


def port_fsr() -> None:
    # FSR Frame Generation (FFXFrameInterpolation) replaces the Slate renderer at start-up and crashes UE 5.9 in
    # D3D12 viewport creation (Evidence/House14/Upscalers.md). Upscaling is unaffected; the module is left out.
    plugin = DEST / "FSR" / "FSR.uplugin"
    data = json.loads(plugin.read_text(encoding="utf-8-sig"))
    data["Modules"] = [m for m in data["Modules"] if m["Name"] != "FFXFrameInterpolation"]
    plugin.write_text(json.dumps(data, indent="\t") + "\n", encoding="utf-8")
    public = DEST / "FSR" / "Source" / "FFXShared" / "Public"
    for key, cls, header in FSR_MIRRORS:
        old = public / f"F{key}Versions" / f"F{key}_5_8_0.h"
        licence = old.read_text(encoding="utf-8-sig").split("\nclass ", 1)[0]
        body = class_body((ENGINE_SRC / header).read_text(encoding="utf-8-sig"), cls)
        body = drop_bodies(body, FSR_FRIEND_ONLY.get(key, []))
        (public / f"F{key}Versions" / f"F{key}_5_9_0.h").write_text(licence + "\n" + body + "\n", encoding="utf-8")
        base = public / f"FFX{key}Base.h"
        base.write_text(base.read_text(encoding="utf-8").replace("UE_VERSION_AT_LEAST(5, 9, 0)", "UE_VERSION_AT_LEAST(5, 10, 0)"), encoding="utf-8")
        print(f"ported FSR mirror of {cls} to 5.9")


def main() -> None:
    a = argparse.ArgumentParser()
    a.add_argument("--fsr", type=pathlib.Path, required=True, help="the FSR-580 folder of UE-FSR-4_1_2.zip")
    a.add_argument("--dlss", type=pathlib.Path, required=True, help="the Plugins folder of the DLSS package")
    args = a.parse_args()
    DEST.mkdir(parents=True, exist_ok=True)
    install(args.fsr / "FSR", "FSR")
    port_fsr()
    for name in DLSS:
        install(args.dlss / name, name)


if __name__ == "__main__":
    main()
