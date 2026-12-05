#!/usr/bin/env python3
"""
Diagnostic pentru referinta Besselian: afla CARE conventie din catalog face ca
referinta sa se potriveasca cu simulatorul.

Rulare: doar Run din PyCharm, fara argumente. Editeaza caile de mai jos.

Ce face:
  1. Afiseaza randul brut din catalog pentru prima eclipsa gasita, cu indexul
     fiecarui camp (ca sa vezi daca coloanele sunt unde ne asteptam).
  2. Incearca combinatii de conventii (semnul longitudinii, unitatea lui mu,
     unitatea lui d, termenul DeltaT din unghiul orar, aranjamentul coloanelor)
     si le ordoneaza dupa cat de bine se potrivesc cu simulatorul
     (eroare mediana la MAX, in secunde, si la magnitudine).
Doar biblioteca standard.
"""
import itertools
import json
import math
import os
import statistics
from datetime import datetime, timedelta

# ===================== EDITEAZA AICI CAILE =====================
CATALOG_PATH = r"..\Content\Encoder\Eclipse_de_soare.txt"
SIM_PATH = "simulator_results.json"
# ===============================================================
HERE = os.path.dirname(os.path.abspath(__file__))
J2000 = datetime(2000, 1, 1, 12)


def resolve(p):
    return p if os.path.isabs(p) else os.path.join(HERE, p)


def poly(c, t):
    return c[0] + t * (c[1] + t * (c[2] + t * c[3]))


def jd_of(date_str, hours):
    y, m, d = map(int, date_str.split("-"))
    return datetime(y, m, d).toordinal() + 1721424.5 + hours / 24.0


# Aranjamente de coloane: start-ul fiecarui grup de 4 coeficienti
LAYOUTS = {
    "curent (x11 y15 d23 mu27 l1 31 l2 35 f1 39 f2 43)":
        dict(x=11, y=15, d=23, mu=27, l1=31, l2=35, f1=39, f2=43),
    "alternativ (x11 y15 d19 mu23 l1 27 l2 31 f1 35 f2 39)":
        dict(x=11, y=15, d=19, mu=23, l1=27, l2=31, f1=35, f2=39),
}


def load_catalog(path):
    rows = []
    with open(path, encoding="utf-8", errors="ignore") as f:
        for line in f:
            p = line.split()
            if len(line) < 100 or len(p) < 46 or "-" not in p[0]:
                continue
            try:
                rows.append(dict(raw=p, t0=float(p[10])))
            except ValueError:
                continue
    return rows


def coeffs(p, start):
    return [float(v) for v in p[start:start + 4]]


def elements(row, layout):
    p = row["raw"]
    try:
        el = {k: coeffs(p, s) for k, s in layout.items()}
    except ValueError:
        return None
    el["t0"] = row["t0"]
    return el


def pick(rows, jd_tt):
    best = min(rows, key=lambda r: abs(r["t0"] - jd_tt))
    return best if abs(best["t0"] - jd_tt) < 0.6 else None


def circ(el, t, lat, lon, h_m, dT, v):
    x, y = poly(el["x"], t), poly(el["y"], t)
    d = poly(el["d"], t)
    d = d if v["d_rad"] else math.radians(d)
    mu = poly(el["mu"], t) * v["mu_scale"]
    l1, l2 = poly(el["l1"], t), poly(el["l2"], t)
    f1, f2 = poly(el["f1"], t), poly(el["f2"], t)
    phi = math.radians(lat)
    u = math.atan(0.99664719 * math.tan(phi))
    rs = 0.99664719 * math.sin(u) + (h_m / 6378140.0) * math.sin(phi)
    rc = math.cos(u) + (h_m / 6378140.0) * math.cos(phi)
    H = math.radians(mu + v["lon_sign"] * lon - v["dt_k"] * dT)
    xi = rc * math.sin(H)
    eta = rs * math.cos(d) - rc * math.cos(H) * math.sin(d)
    zeta = rs * math.sin(d) + rc * math.cos(H) * math.cos(d)
    m = math.hypot(x - xi, y - eta)
    return m, l1 - zeta * f1, l2 - zeta * f2


def max_and_mag(el, lat, lon, h_m, dT, v):
    f = lambda t: circ(el, t, lat, lon, h_m, dT, v)
    ts = [i / 60.0 for i in range(-180, 181)]
    ms = [f(t)[0] for t in ts]
    i = min(range(len(ts)), key=lambda k: ms[k])
    a, b = ts[max(i - 1, 0)], ts[min(i + 1, len(ts) - 1)]
    for _ in range(50):
        m1, m2 = a + (b - a) / 3, b - (b - a) / 3
        if f(m1)[0] < f(m2)[0]:
            b = m2
        else:
            a = m1
    tm = (a + b) / 2
    m, L1, L2 = f(tm)
    return tm, (L1 - m) / (L1 + L2), (a <= -2.99 or b >= 2.99)


def hms_to_s(s):
    h, m, sec = s.split(":")
    return int(h) * 3600 + int(m) * 60 + float(sec)


def to_utc_sod(t0, t, dT):
    u = J2000 + timedelta(days=t0 + t / 24.0 - dT / 86400.0 - 2451545.0)
    return u.hour * 3600 + u.minute * 60 + u.second + u.microsecond / 1e6


def main():
    cat_path, sim_path = CATALOG_PATH, resolve(SIM_PATH)
    for p in (cat_path, sim_path):
        if not os.path.exists(p):
            raise SystemExit(f"Nu gasesc fisierul: {p}\nEditeaza CATALOG_PATH / SIM_PATH.")
    rows = load_catalog(cat_path)
    sim = json.load(open(sim_path, encoding="utf-8"))
    cases = [c for c in sim["cases"] if c.get("ok") and "MAX" in c["events"]]
    print(f"Catalog: {len(rows)} randuri | cazuri simulator: {len(cases)}\n")

    # 1) randul brut pentru primul caz
    c0 = cases[0]
    hh = int(c0["utc_hint"][:2]) + int(c0["utc_hint"][3:5]) / 60.0
    r0 = pick(rows, jd_of(c0["date"], hh) + c0["delta_t_s"] / 86400.0)
    if r0:
        print(f"Randul brut din catalog pentru {c0['case']} (index: valoare):")
        for i, tok in enumerate(r0["raw"]):
            print(f"  [{i:2d}] {tok}")
        print()
    else:
        print(f"Nu gasesc in catalog eclipsa {c0['case']} (t0 la <0.6 zile).\n")

    # 2) variante
    grid = itertools.product(LAYOUTS.items(), (1, -1), (1.0, 15.0), (False, True), (0.00417807, 0.0))
    results = []
    for (lname, layout), lon_sign, mu_scale, d_rad, dt_k in grid:
        v = dict(lon_sign=lon_sign, mu_scale=mu_scale, d_rad=d_rad, dt_k=dt_k)
        t_err, m_err, edge = [], [], 0
        for c in cases:
            hh = int(c["utc_hint"][:2]) + int(c["utc_hint"][3:5]) / 60.0
            dT = c["delta_t_s"]
            row = pick(rows, jd_of(c["date"], hh) + dT / 86400.0)
            if row is None:
                continue
            el = elements(row, layout)
            if el is None:
                continue
            try:
                tm, mag, at_edge = max_and_mag(el, c["lat"], c["lon"], c["alt_m"], dT, v)
            except (ValueError, ZeroDivisionError):
                continue
            edge += at_edge
            d = (hms_to_s(c["events"]["MAX"]["utc"]) - to_utc_sod(el["t0"], tm, dT) + 43200) % 86400 - 43200
            t_err.append(abs(d))
            m_err.append(abs(c["meta"]["magnitude"] - mag))
        if not t_err:
            continue
        results.append((statistics.median(t_err), statistics.median(m_err), edge, len(t_err), lname, v))

    results.sort(key=lambda r: (r[0], r[1]))
    print("Variante ordonate dupa eroarea mediana la MAX (cele mai bune primele):")
    print(f"{'MAX s':>9s} {'mag':>8s} {'margine':>8s} {'n':>3s}  variante")
    for tmed, mmed, edge, n, lname, v in results[:10]:
        desc = (f"lon{'+' if v['lon_sign'] > 0 else '-'} mu*{v['mu_scale']:g} "
                f"d={'rad' if v['d_rad'] else 'grade'} "
                f"dT_k={'0.00417807' if v['dt_k'] else '0'} | {lname}")
        print(f"{tmed:9.1f} {mmed:8.5f} {edge:8d} {n:3d}  {desc}")
    if results:
        best = results[0]
        print("\nInterpretare:")
        if best[0] < 5:
            print("  Prima varianta se potriveste (sub 5 s). Aplic exact aceste conventii in scriptul de referinta.")
        else:
            print("  Nicio varianta nu coboara sub 5 s. Trimite-mi randul brut afisat mai sus "
                  "(si cateva randuri vecine din catalog) ca sa vad formatul coloanelor.")
        print("  'margine' = cazuri la care minimul cade la marginea ferestrei de +-3 h (semn de geometrie gresita).")


if __name__ == "__main__":
    main()