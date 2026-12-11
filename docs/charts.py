import sys, matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.ticker import FixedLocator, FuncFormatter, NullLocator
out = sys.argv[1]
LIMIT = 15.0
THEMES = {
 "light": dict(bg="#ffffff", ink="#1f2328", muted="#59636e", grid="#d1d9e0", accent="#0969da", other="#818b98"),
 "dark":  dict(bg="#0d1117", ink="#f0f6fc", muted="#9198a1", grid="#3d444d", accent="#4493f8", other="#7d8590"),
}
# (label, measured points [(x, seconds)], x where it hit the 15 s limit or None, label dy)
MULT = dict(
 title="Multiplication: time against operand size",
 xlabel="Digits in each operand", xt=[1e3,1e4,1e5,1e6], xl=["1,000","10,000","100,000","1 M"],
 us=[(1e3,0.002),(1e4,0.003),(1e5,0.024),(1e6,0.585)],
 others=[("A",[(1e3,0.355)],1e4,(9,-11,"left")),("C (2014 and 2017)",[(1e3,0.015),(1e4,1.73)],1e5,(10,-12,"left")),
         ("E",[(1e3,0.030),(1e4,3.472)],1e5,(-9,7,"right")),("D",[],1e3,None)],
 note="B is not drawn: its results are wrong at every size. C's two versions are within 8% of each other and share one line.")
DIV = dict(
 title="Division: time against divisor size",
 xlabel="Digits in the divisor (the dividend has twice as many)", xt=[1e3,1e4,1e6], xl=["1,000","10,000","1 M"],
 us=[(1e3,0.002),(1e4,0.004),(1e6,1.542)],
 others=[("C (2014 and 2017)",[(1e3,0.0545),(1e4,5.19)],None,(9,0,"left")),("A and D",[],1e3,None)],
 note="B and E are not drawn: their division results are wrong. C was not run at 1 M digits.")
def chart(spec, name, th):
    c = THEMES[th]
    fig, ax = plt.subplots(figsize=(8.6,4.7), dpi=100)
    fig.patch.set_facecolor(c["bg"]); ax.set_facecolor(c["bg"])
    ax.set_xscale("log"); ax.set_yscale("log")
    ax.set_xlim(spec["xt"][0]/1.7, spec["xt"][-1]*6); ax.set_ylim(0.0007, 40)
    ax.axhline(LIMIT, color=c["muted"], lw=1, ls=(0,(4,3)))
    ax.text(spec["xt"][-1]*5.6, LIMIT*1.25, "15 s time limit", color=c["muted"], fontsize=9, ha="right", va="bottom")
    for lab, pts, lim, off in spec["others"]:
        xs=[p[0] for p in pts]; ys=[p[1] for p in pts]
        if pts: ax.plot(xs, ys, color=c["other"], lw=2, marker="o", ms=6, mec=c["bg"], mew=1.5, zorder=3)
        if lim:
            if pts: ax.plot([xs[-1],lim],[ys[-1],LIMIT], color=c["other"], lw=2, ls=(0,(2,2)), zorder=2)
            ax.plot([lim],[LIMIT], marker="^", ms=9, color=c["other"], mec=c["bg"], mew=1.5, zorder=4)
        if pts:
            ax.annotate(lab, (xs[-1], ys[-1]), xytext=off[:2], textcoords="offset points", color=c["ink"], fontsize=10, ha=off[2], va="center")
        else:
            ax.annotate(lab, (lim, LIMIT), xytext=(9,-4), textcoords="offset points", color=c["ink"], fontsize=10, va="top")
    xs=[p[0] for p in spec["us"]]; ys=[p[1] for p in spec["us"]]
    ax.plot(xs, ys, color=c["accent"], lw=3, marker="o", ms=8, mec=c["bg"], mew=1.5, zorder=5)
    ax.annotate("This project", (xs[-1], ys[-1]), xytext=(10,0), textcoords="offset points", color=c["accent"], fontsize=11, fontweight="bold", va="center")
    for x,y in spec["us"]:
        ax.annotate(f"{y:g} s", (x,y), xytext=(0,-15), textcoords="offset points", color=c["muted"], fontsize=9, ha="center")
    ax.xaxis.set_major_locator(FixedLocator(spec["xt"])); ax.xaxis.set_minor_locator(NullLocator())
    ax.set_xticklabels(spec["xl"])
    yt=[0.001,0.01,0.1,1,10]
    ax.yaxis.set_major_locator(FixedLocator(yt)); ax.yaxis.set_minor_locator(NullLocator())
    ax.yaxis.set_major_formatter(FuncFormatter(lambda v,_: f"{v:g} s"))
    ax.grid(axis="y", color=c["grid"], lw=0.8); ax.set_axisbelow(True)
    for s in ("top","right","left"): ax.spines[s].set_visible(False)
    ax.spines["bottom"].set_color(c["grid"])
    ax.tick_params(colors=c["muted"], length=0, labelsize=10)
    ax.set_xlabel(spec["xlabel"], color=c["muted"], fontsize=10, labelpad=8)
    fig.text(0.02, 0.95, spec["title"], color=c["ink"], fontsize=13, fontweight="bold", va="top")
    fig.text(0.02, 0.885, "Seconds, log scale, lower is better.  ▲ stopped at the 15 s limit.", color=c["muted"], fontsize=10, va="top")
    fig.text(0.02, 0.025, spec["note"], color=c["muted"], fontsize=8.5, va="bottom")
    fig.subplots_adjust(left=0.09, right=0.97, top=0.80, bottom=0.21)
    for ext in ("svg","png"):
        fig.savefig(f"{out}/{name}-{th}.{ext}", facecolor=c["bg"])
    plt.close(fig)
for th in THEMES:
    chart(MULT, "bench-multiplication", th); chart(DIV, "bench-division", th)
