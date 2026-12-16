import csv
from pathlib import Path
import numpy as np
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

folder = Path("iot-results/energy-validation")

# Kuaban et al. (2025), Figure 5
# DOI: 10.3390/s25103137
# Screenshot: 767x492 px.
# Plot: x=55..717 (0..250 s), y=363..30 (0..400 mW).
# Svaki broj je dvostruka medijana y-koordinate
# crvenih piksela po koloni x=81..613.
# Red mask: R>140, R-G>50, R-B>50; rows 30..364.
# Priblizna digitalizacija, ne originalni mjerni uzorci.

y2 = np.fromstring("""
715 715 715 716 716 716 716 716 716 716 716 716 716 716 716 716 716 716 716 716
716 716 716 716 716 716 716 716 716 498 491 490 423 482 356 313 312 413 415 415
441 433 432 472 473 475 511 511 512 515 516 615 618 618 718 723 723 723 724 723
723 723 723 723 723 723 723 723 723 723 723 723 723 723 723 724 724 724 724 723
723 723 723 723 723 723 723 723 723 723 683 499 498 446 529 529 532 535 492 395
394 393 453 455 454 440 435 435 434 434 473 474 476 506 507 507 606 609 618 718
719 723 724 723 723 723 723 723 723 723 724 723 723 723 723 723 723 723 723 723
723 723 723 723 723 723 723 723 724 724 724 723 724 723 723 699 498 498 465 519
520 521 520 504 400 393 392 365 458 458 442 433 434 434 474 475 476 509 509 509
508 607 609 613 622 718 723 723 724 724 724 724 724 724 725 725 724 724 723 723
723 723 723 723 723 723 723 723 723 723 723 723 723 723 723 724 724 723 723 723
723 534 498 497 431 529 529 531 439 437 394 393 385 456 456 442 433 432 433 433
473 475 475 508 508 511 516 616 618 619 718 723 723 723 723 723 724 724 723 723
723 723 723 723 723 723 723 723 723 723 723 723 723 723 723 724 724 723 724 724
723 724 724 724 723 723 637 498 498 497 515 516 539 498 497 390 390 388 450 448
322 311 310 410 414 414 440 433 433 472 474 476 511 516 515 508 507 607 612 616
717 720 723 724 725 724 725 724 725 724 724 724 724 724 724 724 724 724 724 724
724 724 724 724 724 724 724 724 724 724 724 724 724 724 724 723 717 495 494 484
528 529 529 524 504 502 394 393 392 455 454 439 437 432 432 433 473 474 476 514
510 508 508 613 618 619 718 723 724 724 724 723 724 724 724 724 724 724 724 724
724 724 724 724 724 724 724 724 724 724 724 724 724 724 724 723 723 724 724 723
723 723 665 498 498 430 523 523 524 476 474 394 394 393 455 455 394 394 393 457
457 457 442 432 432 473 475 476 510 511 511 510 509 610 612 615 718 724 723 723
723 723 723 723 724 724 724 724 724 724 724 724 724 724 724 724 724 724 724 724
724 724 724 724 724 724 723 724 724 723 723 723 722 498 498 474 526 528 529 493
445 391 391 389 457 458 457 435 434 433 432 432 473 474 476 512 512 511 610 613
618 718 724 724 724 724 723 723 723 723 723 723 724
""", sep=" ")

x = np.arange(81, 614)
assert len(y2) == len(x)

dt = 250 / 662
t = (x - 55) * dt
p = np.maximum(0, (363 - y2 / 2) * 400 / 333)

with open(folder / "kuaban-fig5-digitized.csv", "w", newline="") as f:
    w = csv.writer(f)
    w.writerow(["Pixel_x", "Median_pixel_y", "Time_s", "Power_mW"])
    w.writerows(zip(x, y2 / 2, t, p))

with open(folder / "kuaban-fig5-simulation.csv") as f:
    sim = list(csv.DictReader(f))

ts = np.array([float(r["Time_s"]) for r in sim])
ps = np.array([float(r["Power_mW"]) for r in sim])

assert ts[0] == 0 and ts[-1] == 210
assert np.all(np.diff(ts) > 0)

sim_wake = ts[[r["State"] == "ACTIVE" for r in sim]]

# Identifikacija aktivnih ciklusa
active = p >= 40
starts = np.flatnonzero(
    np.diff(np.r_[False, active].astype(int)) == 1)
ends = np.flatnonzero(
    np.diff(np.r_[active, False].astype(int)) == -1)

ref_wake = t[starts] - dt / 2

assert len(starts) == len(ends) == len(sim_wake) == 8

# Kalibracija: samo prva cetiri ciklusa
fit_active = np.concatenate([
    p[s:e+1] for s, e in zip(starts[:4], ends[:4])
])

fit_sleep = p[ends[0]+1:starts[3]][
    ~active[ends[0]+1:starts[3]]
]

print("Calibration (cycles 1-4):")
print("Active power:", np.mean(fit_active))
print("Sleep power:", np.median(fit_sleep))
print("Active duration:", np.mean(ends[:4]-starts[:4]+1)*dt)
print("Period:", np.mean(np.diff(ref_wake[:4])))
print("First wake:", ref_wake[0])

# Integracija snage u jednakim vremenskim intervalima
def energy(left, right, power, a, b):
    widths = np.maximum(
        0, np.minimum(right, b) - np.maximum(left, a))
    return float(np.dot(widths, power) / 1000)

sim_at_ref = ps[np.clip(
    np.searchsorted(ts, t, side="right")-1,
    0, len(ps)-1)]

rows = []

# Validacija: ciklusi 5-8, interval 110-210 s
for i in range(4):
    a, b = 110 + 25*i, 135 + 25*i
    sel = (t >= a) & (t < b)

    er = energy(t-dt/2, t+dt/2, p, a, b)
    es = energy(ts[:-1], ts[1:], ps[:-1], a, b)

    rows.append([
        i+5, a, b, ref_wake[i+4], sim_wake[i+4],
        sim_wake[i+4]-ref_wake[i+4],
        er, es, abs(es-er), 100*(es-er)/er,
        np.mean(np.abs(sim_at_ref[sel]-p[sel]))
    ])

with open(folder / "validation-cycle-comparison.csv",
          "w", newline="") as f:
    w = csv.writer(f)
    w.writerow([
        "Cycle", "Window_start_s", "Window_end_s",
        "Ref_wake_s", "Sim_wake_s", "Wake_error_s",
        "Ref_energy_J", "Sim_energy_J",
        "Abs_energy_error_J", "Signed_energy_error_pct",
        "Power_MAE_mW"
    ])
    w.writerows(rows)

r = np.array(rows)
sel = (t >= 110) & (t < 210)

mae = np.mean(np.abs(sim_at_ref[sel]-p[sel]))
er, es = r[:,6].sum(), r[:,7].sum()

print("\nValidation (cycles 5-8):")

for row in rows:
    print(f"Cycle {int(row[0])}: Ref={row[6]:.4f} J, "
          f"Sim={row[7]:.4f} J, "
          f"energy error={row[9]:+.2f}%, "
          f"wake error={row[5]:+.3f} s")

print(f"Power MAE: {mae:.6f} mW")
print(f"Reference energy: {er:.6f} J")
print(f"Simulation energy: {es:.6f} J")
print(f"Total relative energy error: {100*(es-er)/er:+.3f}%")
print(f"Mean absolute cycle energy error: {r[:,8].mean():.6f} J")
print(f"Mean absolute wake error: {np.abs(r[:,5]).mean():.6f} s")

# Grafikon 1: profil snage
fig, ax = plt.subplots(figsize=(10, 3.6))

ax.step(t, p, where="mid", color="#C83D43",
        linewidth=1.3, label="Referentno mjerenje (digitalizirano)")

ax.step(ts, ps, where="post", color="#2357A0",
        linestyle="--", linewidth=1.7, label="ns-3 simulacija")

ax.set(xlim=(110, 210), ylim=(0, 400),
       xlabel="Vrijeme [s]", ylabel="Snaga [mW]")

ax.legend(loc="upper right", fontsize=9)
ax.grid(alpha=0.22)

fig.tight_layout()
fig.savefig(folder / "slika_validacija_profil.png", dpi=300)
plt.close(fig)

# Grafikon 2: energija po ciklusu
fig, ax = plt.subplots(figsize=(7.2, 3.5))

cycles = r[:,0]

ax.bar(cycles-0.19, r[:,6], width=0.38,
       color="#C83D43", label="Referentno mjerenje (digitalizirano)")

ax.bar(cycles+0.19, r[:,7], width=0.38,
       color="#2357A0", label="ns-3 simulacija")

ax.set(xticks=cycles, xlabel="Vremenski interval [s]", ylabel="Energija [J]",
       ylim=(0, 1.25*max(r[:,6].max(), r[:,7].max())))

ax.set_xticklabels(["110–135", "135–160", "160–185", "185–210"])

ax.legend(fontsize=9, loc="upper right")
ax.grid(axis="y", alpha=0.22)
ax.set_axisbelow(True)

fig.tight_layout()
fig.savefig(folder / "slika_validacija_baterija.png", dpi=300)
plt.close(fig)

print("\nCSV files and figures created.")
