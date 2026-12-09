"""Paired, fresh-process Hoof save timing using one verified earned VMU."""
import argparse
import hashlib
import importlib.util
import json
from pathlib import Path
import re
import shutil
import statistics
import subprocess
import sys
import zipfile
from PIL import Image, ImageChops

ROOT = Path(__file__).resolve().parents[2]
FIXTURE_ARCHIVE_SHA = "35c6d4f62074c121d163a218ba2857dcb513cbc81455d9a75f31ae56d06a5dad"
FIXTURE_ENTRY = "build/hoof/home-day-work-day-vmu.bin"
FIXTURE_SHA = "e672941d2aee1e1a1d089ff5ca4024b00b9bb88ceaab997054f4fcba3792fa56"
BASE = "2b7485118f0186ed7d222fc8bf146f7877644dcb"
sha = lambda data: hashlib.sha256(data).hexdigest()
git = lambda folder,*args: subprocess.check_output(["git",*args],cwd=folder,text=True).strip()

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--baseline",type=Path,required=True)
    ap.add_argument("--fixture-zip",type=Path,required=True)
    ap.add_argument("--out",type=Path,required=True)
    args=ap.parse_args()
    baseline=args.baseline.resolve()
    out=args.out.resolve()
    out.mkdir(parents=True,exist_ok=True)
    assert git(baseline,"rev-parse","HEAD")==BASE
    raw=args.fixture_zip.read_bytes()
    assert sha(raw)==FIXTURE_ARCHIVE_SHA
    with zipfile.ZipFile(args.fixture_zip) as z:
        seed=z.read(FIXTURE_ENTRY)
    assert len(seed)==131072 and sha(seed)==FIXTURE_SHA
    seed_path=out/"source-vmu.bin"
    seed_path.write_bytes(seed)
    fixed_script=out/"fixed-restart.txt"
    fixed_script.write_bytes((baseline/"dc/hoof/home_work_restart.txt").read_bytes())
    spec=importlib.util.spec_from_file_location("hoof_dc_check",ROOT/"dc/hoof/check_flycast.py")
    checker=importlib.util.module_from_spec(spec)
    spec.loader.exec_module(checker)
    source=checker.vmu_records(seed_path)
    assert [g for g,_ in source]==[7,8]
    report={"baseline_commit":BASE,"candidate_commit":git(ROOT,"rev-parse","HEAD"),
            "baseline_tree":git(baseline,"rev-parse","HEAD^{tree}"),
            "candidate_tree":git(ROOT,"rev-parse","HEAD^{tree}"),
            "fixture_artifact_id":16342840243,"fixture_archive_sha256":FIXTURE_ARCHIVE_SHA,
            "fixture_entry":FIXTURE_ENTRY,"fixture_sha256":FIXTURE_SHA,
            "script_sha256":sha(fixed_script.read_bytes()),"runs":[],"paired_checks":[]}
    for label,folder in [("baseline",baseline),("candidate",ROOT)]:
        report[label+"_files"]={str(p):sha((folder/p).read_bytes()) for p in [
            Path("dc/hoof/card.c"),Path("dc/hoof/console.c"),Path("dc/build/hoof/hoof.cdi"),
            Path("dc/build/hoof/hoof.elf"),Path("dc/build/hoof/hoof.nm")]}
    report["candidate_files"]["dc/hoof/card.h"]=sha((ROOT/"dc/hoof/card.h").read_bytes())
    (out/"source.json").write_text(json.dumps(report,indent=2)+"\n")
    harness=ROOT/"dc/harness/build"
    for repeat in range(1,4):
        images={}
        for label,folder in [("baseline",baseline),("candidate",ROOT)]:
            run=out/f"{label}-{repeat}"
            card=run/"system/dc/vmu_save_A1.bin"
            card.parent.mkdir(parents=True)
            card.write_bytes(seed)
            shots=run/"shots"
            shots.mkdir()
            command=[str(harness/"dcrun"),str(harness/"flycast_libretro.so"),
                     str(folder/"dc/build/hoof/hoof.cdi"),"--nm",str(folder/"dc/build/hoof/hoof.nm"),
                     "--sync","--run-dir",str(run),"--script",str(fixed_script),
                     "--shots",str(shots),"--timeout","300"]
            with (run/"run.log").open("w") as log:
                subprocess.run(command,cwd=ROOT,stdout=log,stderr=subprocess.STDOUT,check=True,timeout=330)
            log=(run/"run.log").read_text()
            assert "0 failures" in log and log.count("Hoof: save ok")==1
            assert "Hoof: home day plan=" not in log
            assert "Hoof: state gen=8 actor=1 flags=ff" in log
            assert "Hoof: state gen=9 actor=1 flags=ff" in log
            timings=[tuple(map(int,m)) for m in re.findall(r"work: tick (\d+) took (\d+) us",log)]
            assert len(timings)==1 and timings[0][0]==95,timings
            records=checker.vmu_records(card)
            assert [g for g,_ in records]==[8,9]
            assert records[0][1]==source[1][1]
            assert records[1][1][12:432]==source[1][1][12:432]
            assert records[1][1][436:508]==source[1][1][436:508]
            state=checker.home_snapshot(records[1][1])
            assert (state["day"],state["funds"],state["food"],state["people"][1]["wage_skill"])==(1,83,8,40)
            images[label]=(card.read_bytes(),records,shots)
            report["runs"].append({"label":label,"repeat":repeat,"save_tick":timings[0][0],
                "save_work_us":timings[0][1],"vmu_sha256":sha(card.read_bytes()),"state":state,
                "payload_sha256":[sha(wire) for _,wire in records],
                "screenshots":{p.name:sha(p.read_bytes()) for p in sorted(shots.glob("*.png"))}})
            print(label,repeat,timings[0][1],"save work us",flush=True)
        assert images["baseline"][0]==images["candidate"][0],"Physical VMU bytes differ"
        assert images["baseline"][1]==images["candidate"][1],"Saved payload differs"
        names=sorted(p.name for p in images["baseline"][2].glob("*.png"))
        assert names==["home-work-restored-needs.png","home-work-restored-plan.png"]
        for name in names:
            with Image.open(images["baseline"][2]/name) as a, Image.open(images["candidate"][2]/name) as b:
                assert a.size==b.size==(640,480)
                assert not ImageChops.difference(a.convert("RGB"),b.convert("RGB")).getbbox(),name
        report["paired_checks"].append({"repeat":repeat,"full_vmu_equal":True,"payloads_equal":True,
                                         "exact_full_images":names})
    report["save_work_us"]={label:[r["save_work_us"] for r in report["runs"] if r["label"]==label]
                            for label in ("baseline","candidate")}
    report["median_save_work_us"]={label:statistics.median(values)
                                   for label,values in report["save_work_us"].items()}
    report["median_change_us"]=report["median_save_work_us"]["candidate"]-report["median_save_work_us"]["baseline"]
    report["scope"]="One existing generation-8 to 9 cold-reopen/warm-save route, three fresh paired runs; no first-save, original-game or hardware timing claim."
    (out/"comparison.json").write_text(json.dumps(report,indent=2)+"\n")
    print(json.dumps({key:report[key] for key in ("save_work_us","median_save_work_us","median_change_us","scope")},indent=2))

if __name__=="__main__":
    main()
