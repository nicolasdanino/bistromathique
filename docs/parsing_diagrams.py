import sys, matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import FancyBboxPatch, Circle
out=sys.argv[1]
THEMES={"light":dict(bg="#ffffff",ink="#1f2328",muted="#59636e",line="#d1d9e0",accent="#0969da",fill="#ddf4ff",box="#f6f8fa",other="#818b98"),
        "dark":dict(bg="#0d1117",ink="#f0f6fc",muted="#9198a1",line="#3d444d",accent="#4493f8",fill="#0c2d6b",box="#151b23",other="#7d8590")}
def rbox(ax,x,y,w,h,fc,ec,lw=1.2):
    ax.add_patch(FancyBboxPatch((x,y),w,h,boxstyle="round,pad=0,rounding_size=0.05",fc=fc,ec=ec,lw=lw))
def cell(ax,c,x,y,t,w=0.5,hi=False):
    rbox(ax,x,y,w,0.42,c["fill"] if hi else c["box"],c["accent"] if hi else c["line"],1.5 if hi else 1.2)
    ax.text(x+w/2,y+0.21,t,color=c["ink"],fontsize=10.5,ha="center",va="center",family="monospace")
def node(ax,c,x,y,t,op=False):
    ax.add_patch(Circle((x,y),0.23,fc=c["fill"] if op else c["box"],ec=c["accent"] if op else c["line"],lw=1.5 if op else 1.2,zorder=3))
    ax.text(x,y,t,color=c["ink"],fontsize=11,ha="center",va="center",family="monospace",zorder=4)
def three(th,c):
    fig=plt.figure(figsize=(8.6,4.6),dpi=100); fig.patch.set_facecolor(c["bg"])
    ax=fig.add_axes([0,0,1,1]); ax.set_xlim(0,8.6); ax.set_ylim(0,4.6); ax.axis("off")
    ax.text(0.3,4.25,"Three ways to evaluate  2+3*4",color=c["ink"],fontsize=13,fontweight="bold",va="center")
    ax.text(0.3,3.92,"The same parser feeds all three; only what is kept in memory changes.",color=c["muted"],fontsize=10,va="center")
    cols=[0.3,3.15,6.0]
    heads=[("Tree","EVAL=tree"),("Reverse Polish Notation","EVAL=rpn"),("Stream","EVAL=stream, the default")]
    for x,(h,s) in zip(cols,heads):
        ax.text(x,3.42,h,color=c["accent"] if h=="Stream" else c["ink"],fontsize=11,fontweight="bold",va="center")
        ax.text(x,3.15,s,color=c["muted"],fontsize=9,va="center")
    for x in (2.95,5.8): ax.plot([x,x],[0.35,3.55],color=c["line"],lw=1)
    # tree
    tx=1.35
    for (a,b),(d,e) in [((tx,2.55),(tx-0.6,1.85)),((tx,2.55),(tx+0.6,1.85)),((tx+0.6,1.85),(tx+0.15,1.15)),((tx+0.6,1.85),(tx+1.05,1.15))]:
        ax.plot([a,d],[b,e],color=c["other"],lw=1.5,zorder=1)
    node(ax,c,tx,2.55,"+",True); node(ax,c,tx-0.6,1.85,"2"); node(ax,c,tx+0.6,1.85,"*",True); node(ax,c,tx+0.15,1.15,"3"); node(ax,c,tx+1.05,1.15,"4")
    ax.text(0.3,0.55,"every token and node is kept,\nthen the tree is walked",color=c["muted"],fontsize=9,va="center",linespacing=1.4)
    # rpn
    x0=3.15
    for i,t in enumerate(["2","3","4","*","+"]): cell(ax,c,x0+i*0.5,2.34,t,0.44,hi=t in "*+")
    ax.text(x0,1.95,"tokens moved into this order",color=c["muted"],fontsize=9,va="center")
    ax.text(x0,1.60,"then a stack:",color=c["muted"],fontsize=9,va="center")
    for i,t in enumerate(["2","3","4"]): cell(ax,c,x0+i*0.5,0.98,t,0.44)
    ax.text(x0+1.62,1.19,"→",color=c["other"],fontsize=12,va="center"); cell(ax,c,x0+1.9,0.98,"14",0.5,True)
    ax.text(x0,0.55,"every token is kept,\nno tree",color=c["muted"],fontsize=9,va="center",linespacing=1.4)
    # stream
    x0=6.0
    rows=[("read 2",["2"]),("read 3",["2","3"]),("read 4",["2","3","4"]),("apply *",["2","12"]),("apply +",["14"])]
    for i,(lab,st) in enumerate(rows):
        y=2.62-i*0.47
        ax.text(x0,y+0.17,lab,color=c["muted"],fontsize=9,va="center")
        for j,t in enumerate(st): cell(ax,c,x0+0.85+j*0.5,y-0.04,t,0.44,hi=(i>=3 and j==len(st)-1))
    ax.text(x0,0.42,"nothing kept but the stack",color=c["muted"],fontsize=9,va="center")
    for ext in ("svg","png"): fig.savefig(f"{out}/eval-three-ways-{th}.{ext}",facecolor=c["bg"])
    plt.close(fig)
def bars(th,c):
    fig,axs=plt.subplots(1,2,figsize=(8.6,3.3),dpi=100); fig.patch.set_facecolor(c["bg"])
    modes=["Stream","RPN","Tree"]; data=[("Time",[0.030,0.082,0.144],"{:.3f} s"),("Peak memory",[17,97,181],"{:.0f} MB")]
    for ax,(title,vals,fmt) in zip(axs,data):
        ax.set_facecolor(c["bg"])
        ys=[2,1,0]
        ax.barh(ys,vals,height=0.56,color=[c["accent"],c["other"],c["other"]])
        for y,v,m in zip(ys,vals,modes):
            ax.text(v+max(vals)*0.025,y,fmt.format(v),color=c["ink"],fontsize=10.5,va="center",fontweight="bold" if m=="Stream" else "normal")
        ax.set_yticks(ys); ax.set_yticklabels(modes,fontsize=10.5); ax.set_xlim(0,max(vals)*1.32); ax.set_xticks([])
        for s in ("top","right","bottom"): ax.spines[s].set_visible(False)
        ax.spines["left"].set_color(c["line"]); ax.tick_params(colors=c["ink"],length=0)
        ax.set_title(title,color=c["ink"],fontsize=11,fontweight="bold",loc="left",pad=8)
    fig.text(0.02,0.95,"Evaluation modes on 1,000,000 terms  123+123+...",color=c["ink"],fontsize=13,fontweight="bold",va="top")
    fig.text(0.02,0.865,"Lower is better. Best of five runs, December 2026.",color=c["muted"],fontsize=10,va="top")
    fig.subplots_adjust(left=0.10,right=0.97,top=0.66,bottom=0.06,wspace=0.32)
    for ext in ("svg","png"): fig.savefig(f"{out}/eval-modes-{th}.{ext}",facecolor=c["bg"])
    plt.close(fig)
for th,c in THEMES.items(): three(th,c); bars(th,c)
