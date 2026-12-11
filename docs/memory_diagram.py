import sys, matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import FancyBboxPatch, FancyArrowPatch
out=sys.argv[1]
THEMES={"light":dict(bg="#ffffff",ink="#1f2328",muted="#59636e",line="#d1d9e0",accent="#0969da",fill="#ddf4ff",box="#f6f8fa"),
        "dark":dict(bg="#0d1117",ink="#f0f6fc",muted="#9198a1",line="#3d444d",accent="#4493f8",fill="#0c2d6b",box="#151b23")}
def box(ax,x,y,w,h,fc,ec,lw=1.2):
    ax.add_patch(FancyBboxPatch((x,y),w,h,boxstyle="round,pad=0,rounding_size=0.06",fc=fc,ec=ec,lw=lw))
for th,c in THEMES.items():
    fig=plt.figure(figsize=(8.6,4.5),dpi=100); fig.patch.set_facecolor(c["bg"])
    ax=fig.add_axes([0,0,1,1]); ax.set_xlim(0,8.6); ax.set_ylim(0,4.5); ax.axis("off")
    ax.text(0.3,4.15,"One number in memory",color=c["ink"],fontsize=13,fontweight="bold",va="center")
    ax.text(0.3,3.82,"123,456,789,012,345,678,901 in base 10, with 9 digits per limb",color=c["muted"],fontsize=10,va="center")
    # struct
    ax.text(0.3,3.30,"t_big_integer  (an element of Z)",color=c["ink"],fontsize=10,fontweight="bold",va="center")
    fields=[("sign","POSITIVE"),("limb_base","1,000,000,000"),("limb_capacity","3"),("abs","t_big_natural")]
    x=0.3
    for i,(k,v) in enumerate(fields):
        w=1.55 if i<3 else 1.75
        last=(i==3)
        box(ax,x,2.45,w,0.62,c["fill"] if last else c["box"],c["accent"] if last else c["line"],1.6 if last else 1.2)
        ax.text(x+w/2,2.89,k,color=c["muted"],fontsize=8.5,ha="center",va="center")
        ax.text(x+w/2,2.63,v,color=c["ink"],fontsize=9.5,ha="center",va="center",fontweight="bold" if last else "normal")
        x+=w+0.1
    # natural
    ax.text(0.3,1.98,"abs is a t_big_natural  (an element of N): an address and a length",color=c["ink"],fontsize=10,fontweight="bold",va="center")
    limbs=["123","456789012","345678901"]
    lx=[2.3,3.95,5.6]
    for xx,v in zip(lx,limbs):
        box(ax,xx,1.05,1.55,0.62,c["box"],c["line"])
        ax.text(xx+0.775,1.36,v,color=c["ink"],fontsize=11,ha="center",va="center",family="monospace")
    ax.text(lx[0]+0.775,0.88,"most significant",color=c["muted"],fontsize=8.5,ha="center",va="center")
    ax.text(lx[2]+0.775,0.88,"units",color=c["muted"],fontsize=8.5,ha="center",va="center")
    box(ax,0.3,1.05,1.75,0.62,c["fill"],c["accent"],1.6)
    ax.text(1.175,1.49,"limbs",color=c["muted"],fontsize=8.5,ha="center",va="center")
    ax.text(1.175,1.23,"limb_count = 3",color=c["ink"],fontsize=9.5,ha="center",va="center")
    ax.add_patch(FancyArrowPatch((2.05,1.36),(2.3,1.36),arrowstyle="-|>",mutation_scale=12,color=c["accent"],lw=1.6))
    # view
    ax.plot([lx[1],lx[2]+1.55],[0.62,0.62],color=c["accent"],lw=2.5,solid_capstyle="round")
    ax.plot([lx[1],lx[1]],[0.62,0.72],color=c["accent"],lw=2.5); ax.plot([lx[2]+1.55,lx[2]+1.55],[0.62,0.72],color=c["accent"],lw=2.5)
    ax.text((lx[1]+lx[2]+1.55)/2,0.36,"a view of the two low limbs: another address and length 2, no copy",color=c["accent"],fontsize=9.5,ha="center",va="center")
    for ext in ("svg","png"): fig.savefig(f"{out}/number-in-memory-{th}.{ext}",facecolor=c["bg"])
    plt.close(fig)
