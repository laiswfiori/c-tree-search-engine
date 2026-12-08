#!/usr/bin/env python3
"""Experimentos reprodutíveis do Projeto 2; requer executável `trabalho`."""
import argparse
from collections import Counter
import csv
import hashlib
import itertools
import math
import random
import os
import statistics
import subprocess
import tempfile
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

ROOT = Path(__file__).resolve().parents[1]
TREES = ("abb", "avl", "rubro_negra")
REPETITIONS = 10
SEED = 20261207


def output(cmd):
    p = subprocess.run(cmd, cwd=ROOT, text=True, capture_output=True)
    if p.returncode:
        raise RuntimeError(f"Comando falhou ({p.returncode}): {' '.join(map(str,cmd))}\n{p.stderr}\n{p.stdout}")
    return dict(line.split("=", 1) for line in p.stdout.splitlines() if "=" in line)


def rows_and_values(path, reader, limit, primary, secondary):
    delim = "," if reader == "nasa" else ";"
    values = {primary: [], secondary: []}
    with path.open(newline="", encoding="utf-8-sig", errors="replace") as f:
        records = csv.DictReader(f, delimiter=delim)
        count = 0
        for row in records:
            count += 1
            if count <= limit:
                for col in values:
                    v = row.get(col, "")
                    if v is not None and v.strip():
                        values[col].append(v.strip())
    return count, values


def sample_csv(source, target, records, seed):
    """Amostra linhas uniformemente, preservando os bytes originais e sua ordem."""
    lines=source.read_bytes().splitlines(keepends=True)
    if not lines: raise ValueError(f"CSV vazio: {source}")
    candidates=range(1,len(lines))
    count=min(records,len(lines)-1)
    selected=sorted(random.Random(seed).sample(candidates,count))
    with target.open("wb") as f:
        f.write(lines[0])
        for i in selected: f.write(lines[i])
    return target


def query_values(values, count, numeric):
    unique = list(dict.fromkeys(values))
    if not unique:
        raise ValueError("A coluna selecionada não contém chaves válidas")
    frequencies=Counter(values)
    hot=sorted(unique,key=lambda key:(frequencies[key],unique.index(key)))[:3]
    absent = "987654321" if numeric else "__CODIGO_AUSENTE__"
    result = []
    for i in range(count):
        if i % 17 == 16:
            result.append(absent)
        elif i % 50 == 49:
            result.append(unique[0])
        else:
            result.append(hot[(i // 5) % len(hot)])
    return result


def save_queries(path, columns, values):
    with path.open("w", encoding="utf-8", newline="\n") as f:
        for col, value in zip(columns, values):
            f.write(f"KEY|{col}|{value}\n")


def fnum(value):
    try:
        return float(value)
    except (TypeError, ValueError):
        return math.nan


def beta_fraction(a, b, x):
    qab, qap, qam = a + b, a + 1.0, a - 1.0
    c, d = 1.0, 1.0 - qab * x / qap
    tiny, eps = 1e-300, 3e-14
    if abs(d) < tiny: d = tiny
    d = 1.0 / d
    h = d
    for m in range(1, 201):
        m2 = 2 * m
        aa = m * (b - m) * x / ((qam + m2) * (a + m2))
        d = 1.0 + aa * d
        if abs(d) < tiny: d = tiny
        c = 1.0 + aa / c
        if abs(c) < tiny: c = tiny
        d = 1.0 / d
        h *= d * c
        aa = -(a + m) * (qab + m) * x / ((a + m2) * (qap + m2))
        d = 1.0 + aa * d
        if abs(d) < tiny: d = tiny
        c = 1.0 + aa / c
        if abs(c) < tiny: c = tiny
        d = 1.0 / d
        delta = d * c
        h *= delta
        if abs(delta - 1.0) < eps: break
    return h


def regularized_beta(x, a, b):
    if x <= 0: return 0.0
    if x >= 1: return 1.0
    front = math.exp(math.lgamma(a+b)-math.lgamma(a)-math.lgamma(b)+a*math.log(x)+b*math.log1p(-x))
    if x < (a+1)/(a+b+2):
        return front * beta_fraction(a,b,x) / a
    return 1.0 - front * beta_fraction(b,a,1-x) / b


def paired_t(a, b):
    diffs = [x-y for x,y in zip(a,b) if math.isfinite(x) and math.isfinite(y)]
    n = len(diffs)
    if n < 2: return (n, math.nan, math.nan, "insuficiente")
    mean = statistics.mean(diffs)
    sd = statistics.stdev(diffs)
    if sd == 0:
        return n, (math.copysign(math.inf,mean) if mean else 0.0), (0.0 if mean else 1.0), ("rejeitar H0" if mean else "não rejeitar H0")
    t = mean / (sd / math.sqrt(n))
    p = regularized_beta((n-1)/((n-1)+t*t), (n-1)/2, 0.5)
    return n, t, p, ("rejeitar H0" if p < .05 else "não rejeitar H0")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--nasa", type=Path)
    ap.add_argument("--ancine", type=Path)
    ap.add_argument("--exe", type=Path, default=ROOT / "trabalho.exe")
    args = ap.parse_args()
    exe = args.exe.resolve()
    configs = []
    if args.nasa:
        configs.append(("nasa", args.nasa.resolve(), "year", "on_sentry_list", True, False))
    if args.ancine:
        configs.append(("ancine", args.ancine.resolve(), "UF_COMPLEXO", "SITUACAO_SALA", False, False))
    if not configs:
        ap.error("informe pelo menos --nasa ou --ancine")
    raw = []
    query_keys = {}
    manifest = []
    with tempfile.TemporaryDirectory(prefix="proj2-exp-", dir=ROOT / "experimentos") as td:
        work = Path(td)
        for dataset, source, primary, secondary, pnum, snum in configs:
            full, _ = rows_and_values(source, dataset, 10**12, primary, secondary)
            sizes = list(dict.fromkeys(n for n in (1000, 5000) if n <= full))
            if not sizes: sizes=[full]
            for size in sizes:
                sample=sample_csv(source,work/f"{dataset}_{size}.csv",size,SEED+size+(0 if dataset=="nasa" else 100000))
                _, vals = rows_and_values(sample, dataset, size, primary, secondary)
                for qtype, counts in (("simples", (1,10,100,1000)), ("complexas", (10,100,1000))):
                    for count in counts:
                        if qtype == "simples":
                            cols = [primary] * count
                            keys = query_values(vals[primary], count, pnum)
                        else:
                            cols = [primary if i % 2 == 0 else secondary for i in range(count)]
                            pvals = query_values(vals[primary], (count+1)//2, pnum)
                            svals = query_values(vals[secondary], count//2, snum)
                            keys = [pvals[i//2] if i%2 == 0 else svals[i//2] for i in range(count)]
                        qpath = work / f"{dataset}_{size}_{qtype}_{count}.txt"
                        save_queries(qpath, cols, keys)
                        query_keys[(dataset,size,qtype,count)] = qpath
                        manifest.extend({"dataset":dataset,"base_records":size,"query_type":qtype,
                            "query_count":count,"ordinal":i+1,"column":col,"key":value,"seed":SEED}
                            for i,(col,value) in enumerate(zip(cols,keys)))
                indexes = {}
                # Construção: dez repetições, com alternância da ordem das árvores.
                for rep in range(REPETITIONS):
                    tree_order = list(TREES)
                    tree_order = tree_order[rep % 3:] + tree_order[:rep % 3]
                    for tree in tree_order:
                        col = primary
                        index = work / f"{dataset}_{size}_{tree}_{col}.idx"
                        result = output([str(exe), "--mode", "index", "--reader", dataset,
                            "--input", str(sample), "--tree", tree, "--key", col,
                            "--index", str(index)])
                        indexes[(tree,col)] = index
                        raw.append({"dataset":dataset,"base_records":size,"tree":tree,"phase":"construcao",
                            "query_type":"","query_count":0,"repetition":rep+1,"column":col,
                            **result})
                # Segundo índice: preparação única, fora da comparação de construção.
                for tree in TREES:
                    col = secondary
                    index = work / f"{dataset}_{size}_{tree}_{col}.idx"
                    result = output([str(exe), "--mode", "index", "--reader", dataset,
                        "--input", str(sample), "--tree", tree, "--key", col,
                        "--index", str(index)])
                    indexes[(tree,col)] = index
                    raw.append({"dataset":dataset,"base_records":size,"tree":tree,"phase":"preparacao_busca",
                        "query_type":"","query_count":0,"repetition":1,"column":col,**result})
                # Consultas: mesmos arquivos em todas as árvores; rodada final dos índices.
                for rep in range(REPETITIONS):
                    tree_order = list(TREES)
                    shift = (rep + 1) % 3
                    tree_order = tree_order[shift:] + tree_order[:shift]
                    for tree in tree_order:
                        for qtype, counts in (("simples", (1,10,100,1000)), ("complexas", (10,100,1000))):
                            for count in counts:
                                query = query_keys[(dataset,size,qtype,count)]
                                cols = (primary,) if qtype == "simples" else (primary,secondary)
                                outpath = work / "resultado.csv"
                                cmd = [str(exe), "--mode", "search", "--reader", dataset, "--input", str(sample)]
                                for col in cols: cmd += ["--index", str(indexes[(tree,col)])]
                                cmd += ["--query", str(query), "--output", str(outpath)]
                                result = output(cmd)
                                signature = (hashlib.sha256(outpath.read_bytes()).digest(), outpath.stat().st_size)
                                outpath.unlink()
                                baseline_key = (dataset,size,qtype,count,rep)
                                if baseline_key not in baseline: baseline[baseline_key] = signature
                                elif baseline[baseline_key] != signature:
                                    raise AssertionError(f"Saída diferente entre árvores: {baseline_key}, {tree}")
                                raw.append({"dataset":dataset,"base_records":size,"tree":tree,"phase":"busca",
                                    "query_type":qtype,"query_count":count,"repetition":rep+1,"column":"|".join(cols),
                                    **result})
                print(f"Concluído: {dataset}, {size} registros", flush=True)

    outdir = ROOT / "experimentos"
    outdir.mkdir(exist_ok=True)
    fields = sorted(set(itertools.chain.from_iterable(row.keys() for row in raw)))
    with (outdir/"dados_brutos.csv").open("w",newline="",encoding="utf-8") as f:
        w=csv.DictWriter(f,fieldnames=fields); w.writeheader(); w.writerows(raw)
    with (outdir/"consultas_experimentais.csv").open("w",newline="",encoding="utf-8") as f:
        names=["dataset","base_records","query_type","query_count","ordinal","column","key","seed"]
        w=csv.DictWriter(f,fieldnames=names); w.writeheader(); w.writerows(manifest)
    metric_names = ("BUILD_MS","SAVE_INDEX_MS","INSERT_COMPARISONS","ROTATIONS","RECOLORS","TREE_HEIGHT",
        "LOAD_INDEX_MS","QUERY_READ_MS","QUERY_PARSE_MS","SEARCH_MS","SEARCH_COMPARISONS","UNION_MS",
        "SORT_DEDUP_MS","FETCH_MS","WRITE_MS","TOTAL_MS","MATCHED_OFFSETS","OUTPUT_RECORDS")
    groups = {}
    for row in raw:
        key=(row["dataset"],row["base_records"],row["tree"],row["phase"],row["query_type"],row["query_count"],row["column"])
        groups.setdefault(key,[]).append(row)
    with (outdir/"resumo.csv").open("w",newline="",encoding="utf-8") as f:
        names=["dataset","base_records","tree","phase","query_type","query_count","column","metric","mean","sample_sd","n"]
        w=csv.DictWriter(f,fieldnames=names); w.writeheader()
        for key, observations in groups.items():
            for metric in metric_names:
                xs=[fnum(r.get(metric,"")) for r in observations]
                xs=[x for x in xs if math.isfinite(x)]
                if xs:
                    w.writerow(dict(zip(names[:7],key),metric=metric,mean=statistics.mean(xs),
                        sample_sd=statistics.stdev(xs) if len(xs)>1 else 0,n=len(xs)))
    comparisons=[]
    for dataset,source,*_ in configs:
        full,_=rows_and_values(source,dataset,10**12,configs[0][2] if dataset=="nasa" else configs[1][2],configs[0][3] if dataset=="nasa" else configs[1][3])
        total=max(int(r["base_records"]) for r in raw if r["dataset"]==dataset and r["phase"]=="busca")
        for qtype,count,metric in (("simples",1000,"SEARCH_MS"),("complexas",1000,"SEARCH_MS"),("simples",1000,"TOTAL_MS"),("complexas",1000,"TOTAL_MS")):
            for a,b in (("abb","avl"),("avl","rubro_negra")):
                ra=[r for r in raw if r["dataset"]==dataset and int(r["base_records"])==total and r["phase"]=="busca" and r["query_type"]==qtype and int(r["query_count"])==count and r["tree"]==a]
                rb=[r for r in raw if r["dataset"]==dataset and int(r["base_records"])==total and r["phase"]=="busca" and r["query_type"]==qtype and int(r["query_count"])==count and r["tree"]==b]
                n,t,p,decision=paired_t([fnum(x[metric]) for x in ra],[fnum(x[metric]) for x in rb])
                comparisons.append(dict(dataset=dataset,base_records=total,query_type=qtype,query_count=count,metric=metric,
                    method_a=a,method_b=b,n=n,mean_difference=statistics.mean([fnum(x[metric])-fnum(y[metric]) for x,y in zip(ra,rb)]),
                    mean_difference_percent=(100*statistics.mean([fnum(x[metric])-fnum(y[metric]) for x,y in zip(ra,rb)])/statistics.mean([fnum(y[metric]) for y in rb]) if statistics.mean([fnum(y[metric]) for y in rb]) else math.nan),
                    t_statistic=t,p_value=p,alpha=0.05,decision=decision))
    with (outdir/"testes_t_pareados.csv").open("w",newline="",encoding="utf-8") as f:
        names=list(comparisons[0]); w=csv.DictWriter(f,fieldnames=names);w.writeheader();w.writerows(comparisons)
    plot_results(raw, outdir)
    print(f"Experimentos concluídos: {len(raw)} observações; saídas em {outdir}")


def plot_results(raw, outdir):
    datasets=sorted({r["dataset"] for r in raw})
    for dataset in datasets:
        ds=[r for r in raw if r["dataset"]==dataset]
        fig,axes=plt.subplots(1,3,figsize=(15,4.2))
        for tree in TREES:
            xs=[]; ys=[]
            for size in sorted({int(r["base_records"]) for r in ds}):
                primary = "year" if dataset == "nasa" else "UF_COMPLEXO"
                v=[fnum(r.get("BUILD_MS","")) for r in ds if r["tree"]==tree and r["phase"]=="construcao" and int(r["base_records"])==size and r["column"]==primary]
                v=[x for x in v if math.isfinite(x)]
                if v: xs.append(size);ys.append(statistics.mean(v))
            axes[0].plot(xs,ys,marker="o",label=tree)
        axes[0].set(title="Construção",xlabel="Registros indexados",ylabel="BUILD_MS")
        for ax,typ,title in ((axes[1],"simples","Busca simples"),(axes[2],"complexas","Busca complexa")):
            for tree in TREES:
                xs=[];ys=[]
                for count in sorted({int(r["query_count"]) for r in ds if r["phase"]=="busca" and r["query_type"]==typ}):
                    full=max(int(r["base_records"]) for r in ds)
                    v=[fnum(r["SEARCH_MS"]) for r in ds if r["tree"]==tree and r["phase"]=="busca" and r["query_type"]==typ and int(r["query_count"])==count and int(r["base_records"])==full]
                    if v: xs.append(count);ys.append(statistics.mean(v))
                ax.plot(xs,ys,marker="o",label=tree)
            ax.set(title=title,xlabel="Chaves consultadas",ylabel="SEARCH_MS")
        for ax in axes: ax.grid(True,alpha=.25);ax.legend()
        fig.suptitle(f"{dataset.upper()} — médias de 10 repetições")
        fig.tight_layout()
        fig.savefig(outdir/f"{dataset}_tempos.png",dpi=160)
        plt.close(fig)


if __name__ == "__main__":
    baseline = {}
    main()
