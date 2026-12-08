#!/usr/bin/env python3
"""Teste integrado pequeno para persistência e busca com as três árvores."""
import csv
import subprocess
import sys
import tempfile
from pathlib import Path


def run(cmd, expect_ok=True):
    p = subprocess.run(cmd, text=True, capture_output=True)
    if expect_ok and p.returncode:
        raise AssertionError(p.stderr + p.stdout)
    if not expect_ok and p.returncode == 0:
        raise AssertionError("A operação deveria ter sido rejeitada")
    return p.stdout


def main():
    exe = Path(sys.argv[1] if len(sys.argv) > 1 else "trabalho").resolve()
    header = ["asteroid_designation","asteroid_fullname","close_approach_date","year","month",
        "distance_au","velocity_km_s","absolute_magnitude","days_until_approach","is_past_event",
        "is_future_event","risk_score","panic_level","threat_category","panic_verdict","on_sentry_list",
        "sentry_impact_prob","sentry_torino_scale","sentry_palermo_scale","sentry_diameter_km"]
    with tempfile.TemporaryDirectory(prefix="proj2-test-") as tmp:
        d=Path(tmp); data=d/"nasa.csv"
        with data.open("w",newline="",encoding="utf-8") as f:
            w=csv.writer(f); w.writerow(header)
            for i in range(120):
                w.writerow([f"A{i:04}",f"Asteroid {i}","01/01/2025",2020+i%5,1+i%3,
                    0.1,12,20,5,"true","false",0.5,1,"low","ok","true" if i%2 else "false",0,0,0,0.1])
        queries={
            "simple": (d/"simple.txt", "KEY|year|2020\nKEY|year|2020\nKEY|year|9999\n", ["year"]),
            "complex": (d/"complex.txt", "KEY|year|2020\nKEY|month|1\nKEY|month|1\n", ["year","month"]),
        }
        expected={"simple":(48,24),"complex":(104,56)}
        for name,(qpath,contents,_) in queries.items(): qpath.write_text(contents,encoding="utf-8")
        outputs={name:[] for name in queries}
        for tree in ("abb","avl","rubro_negra"):
            indexes={}
            for column in ("year","month"):
                idx=d/f"{tree}_{column}.idx"; indexes[column]=idx
                run([str(exe),"--mode","index","--reader","nasa","--input",str(data),"--tree",tree,"--key",column,"--index",str(idx)])
            for name,(qpath,_,cols) in queries.items():
                out=d/f"{tree}_{name}.csv"
                cmd=[str(exe),"--mode","search","--reader","nasa","--input",str(data)]
                for col in cols: cmd += ["--index",str(indexes[col])]
                cmd += ["--query",str(qpath),"--output",str(out)]
                metrics=run(cmd)
                for field in ("SEARCH_MS=","UNION_MS=","SORT_DEDUP_MS=","FETCH_MS=","WRITE_MS=","TOTAL_MS="):
                    assert field in metrics, f"Métrica ausente: {field}"
                assert int(metrics.split("MATCHED_OFFSETS=")[1].splitlines()[0]) == expected[name][0]
                assert int(metrics.split("OUTPUT_RECORDS=")[1].splitlines()[0]) == expected[name][1]
                contents=out.read_bytes(); outputs[name].append(contents)
                assert len(contents.splitlines()) == expected[name][1] + 1, (name,len(contents.splitlines()))
        for name,versions in outputs.items(): assert versions[0]==versions[1]==versions[2], f"Saídas divergem em {name}"
        damaged=d/"alterado.csv"; damaged.write_bytes(data.read_bytes()+b"\n")
        run([str(exe),"--mode","search","--reader","nasa","--input",str(damaged),"--index",str(d/"avl_year.idx"),
            "--query",str(queries["simple"][0]),"--output",str(d/"rejected.csv")],expect_ok=False)
    print("OK: persistência, ABB/AVL/rubro-negra, busca simples/complexa, união, deduplicação, métricas e validação do CSV")


if __name__ == "__main__": main()
