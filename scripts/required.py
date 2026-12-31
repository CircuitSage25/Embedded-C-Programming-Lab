"""Draw the required behavior from the reference contract, independent of the VCD."""
from pathlib import Path
import matplotlib
matplotlib.use('Agg')
from matplotlib import pyplot as plt

title = 'Interrupt timing on the ATmega328P'
caption = 'The LED changes only on qualified presses at ticks 12 and 33. Ideal times omit interrupt latency.'
span = 44.5
unit = 'Time (ms)'
edges = [2.2, 3.7, 6.2, 6.7, 7.2, 14.2, 15.6, 21.2, 28.2, 36.2]


def toggles(times, initial=0):
    return [(0, initial)] + [(t, initial ^ (i % 2)) for i,t in enumerate(times, 1)]


tracks = [('button_n', toggles(edges, 1)), ('INT0', toggles(edges)),
          ('Timer1', toggles(range(1,45))), ('heartbeat', toggles(range(10,45,10))),
          ('LED', toggles([12,33]))]

fig = plt.figure(figsize=(12, 1.8 + .52*len(tracks)), facecolor='#0b1627')
ax = fig.add_axes([.18,.14,.78,.63], facecolor='#0b1627')
fig.text(.035, .90, title, fontsize=17, color='white', weight='bold')
fig.text(.035, .81, caption, fontsize=11, color='#b1c9df')
pal = ['#47ddcc','#8fc9ff','#eabb66']
for i,(name, points) in enumerate(tracks):
    offset = len(tracks) - i - 1
    color = pal[i%3]
    ax.text(-.03*span,offset+.35,name,ha='right',va='center',color='#e1edf5',fontsize=11)
    ax.step([x for x,y in points]+[span],
            [offset+.14+.48*y for x,y in points]+[offset+.14+.48*points[-1][1]],
            where='post',color=color,lw=2)
    ax.axhline(offset-.08,color='#293950',lw=.7)
ax.set(xlim=(0,span),ylim=(-.1,len(tracks)),yticks=[])
ax.tick_params(colors='#a8c3df',length=0,pad=8)
ax.set_xlabel(unit,color='#a8c3df')
ax.grid(axis='x',color='#233448',lw=.7)
for s in ax.spines.values():
    s.set_visible(False)
fig.savefig('build/required.png',dpi=140)
