# SPDX-License-Identifier: GPL-3.0-only
"""Hand-voiced Atlas bank. No random generation. All synth controls are percentages
except the existing signed motion routes, expressed as raw 0..255 bytes."""
from pathlib import Path as P
from collections import Counter
import csv,re
m=P('modules/geno1')
old=['Glass Wake','Velvet Orbit','Vesper Reed','Oort Larva','Solar Thread','Honeywire','Veil Choir','Ice Bell','Pale Vapor','Arc Molt','Silk Halo','Wire Moss','Vowel Mist','Quasar Reed','Rust Choir','Razor Bloom','Coil Bass','Night Tide']
groups=['Bass','Pads','Keys','Leads','Plucks','Textures','FX']
cats=[2,1,3,6,3,3,1,2,1,3,1,4,5,3,5,3,0,1]
# Amp ADSR, filter ADSR
amp={
 'sub':[2,47,77,22,2,31,11,21],'bite':[3,41,58,24,1,24,6,18],'rub':[8,53,73,35,14,45,14,34],
 'dub':[1,57,25,32,2,48,7,22],'slide':[10,38,83,28,22,39,40,23],'wire':[2,42,46,29,1,35,17,27],
 'silk':[65,74,80,72,77,70,34,72],'air':[78,63,88,81,64,75,59,79],'fog':[87,79,73,88,82,71,42,82],
 'halo':[48,65,76,75,41,67,33,72],'choir':[60,61,81,66,53,62,20,60],'bow':[36,69,80,54,42,47,69,54],
 'piano':[2,70,20,44,1,56,12,42],'tine':[1,62,35,55,2,48,8,50],'felt':[12,67,17,48,6,57,8,48],
 'organ':[6,42,82,28,5,61,51,32],'reed':[21,55,75,47,23,53,24,45],'celesta':[1,69,9,70,2,58,10,64],
 'acid':[4,37,61,23,3,36,7,28],'sing':[21,48,73,42,19,53,32,37],'saw':[5,54,71,35,12,46,28,31],
 'cut':[1,41,60,21,1,32,21,22],'flute':[32,56,80,51,25,42,50,42],
 'drop':[1,43,3,47,1,33,2,35],'pluck':[2,53,6,51,1,39,0,39],'pin':[1,32,0,36,1,20,1,27],
 'bell':[1,77,3,82,2,68,5,75],'glass':[1,57,79,71,2,48,19,59],'wood':[1,51,76,41,3,32,14,33],
 'bloom':[39,74,40,79,70,52,16,69],'swell':[81,69,11,72,83,67,6,63],'fall':[1,81,5,83,2,80,4,68]}
# Movement mode, delay, rise, settle, drift, mixer/FM/cutoff/wave targets, fade delay and duration.
moves={
 'down':[1,0,14,15,11,70,24,48,65,18,40],
 'melt':[1,11,85,65,25,222,25,170,47,34,133],
 'glass':[1,2,22,20,9,55,44,86,99,34,82],
 'vow':[2,6,58,99,89,195,161,241,41,19,104],
 'tide':[2,30,156,178,97,235,157,177,222,38,144],
 'dusk':[2,19,116,114,62,61,72,57,210,75,96],
 'shard':[3,0,7,37,21,205,236,195,93,34,63],
 'gnaw':[2,0,20,24,24,55,231,191,51,5,17],
 'pulse':[2,1,10,15,12,213,99,197,199,1,2],
 'brass':[3,3,17,48,21,161,76,202,230,32,56],
 'breathe':[1,27,112,70,49,70,208,185,195,64,103],
 'sigh':[3,10,75,94,74,65,199,234,76,13,135],
 'flip':[1,0,7,32,7,196,17,58,203,12,26],
 'spark':[3,0,2,15,7,182,248,214,189,29,56],
 'rise':[1,7,85,10,22,183,242,224,236,9,71],
 'shift':[2,7,40,76,109,211,235,67,49,3,60],
 'still':[0]*11}
# LFO rate, square blend, cutoff, vibrato, tremolo, wave A and B.
lfo={'flat':[32,0,1,0,0,50,50],'soft':[41,2,18,5,9,39,58],'quiver':[79,7,31,12,9,62,45],
 'walk':[55,12,73,6,23,32,80],'bend':[73,1,42,29,12,72,60],'shut':[67,91,59,1,88,80,24],
 'haze':[30,1,85,11,44,20,76],'pan':[48,5,32,5,35,17,83],'growl':[71,22,88,4,29,69,11],
 'warp':[63,43,59,66,44,89,6],'spin':[88,30,77,25,75,16,94],'drift':[22,1,67,16,23,96,39]}
# Stereo chorus, reverb, width, master Space. No samples or alternative engine.
room={'box':[9,24,8,7,12,20,40,0,50,8],'dry':[1,21,0,3,5,21,22,0,50,3],
 'cab':[24,38,17,18,21,28,45,4,58,19],'wide':[53,26,49,23,33,45,42,9,78,32],
 'cloud':[63,22,62,66,47,63,52,24,84,48],'dark':[31,19,31,48,56,67,20,5,70,53],
 'stage':[31,44,25,15,41,52,43,13,64,37],'tape':[68,51,48,21,36,48,24,3,73,30],
 'spire':[27,27,34,38,73,69,71,69,81,58],'hall':[39,33,31,43,66,69,55,18,79,50],
 'vapor':[73,14,70,84,58,73,46,51,90,57],'echo':[21,28,14,14,54,77,53,25,68,48]}
# Every line sets its own two waves, balance, FM index, interval, detune,
# cutoff / filter mode / resonance / contour, drive / fold, envelope,
# motion, LFO, stereo field, transient noise, glide and mutation radius.
rows="""
[Bass]
Cellar|03 39 46 17 00 50 34 02 18 42 17 02 sub glass flat dry 0 7 20
Hollow Zinc|31 78 31 41 00 51 42 19 47 71 23 18 wire flip soft cab 2 4 24
Tar Circuit|67 14 48 70 00 47 31 06 64 65 34 46 bite gnaw growl box 1 17 32
Orchid Sub|13 00 60 28 00 50 32 00 09 33 09 01 slide dusk soft wide 0 22 16
Koi Pulse|96 35 33 16 50 55 29 08 56 78 22 07 dub pulse shut cab 3 0 24
Acid Teeth|66 98 20 14 75 49 32 10 84 94 32 11 acid brass walk box 1 9 21
Latex Wire|42 22 31 78 75 51 43 13 35 71 21 33 rub down quiver dry 0 19 28
Steel Lung|30 61 44 52 00 53 38 25 49 62 34 16 reed vow walk stage 7 12 34
Volt Spine|77 07 29 88 100 50 46 11 32 53 29 57 cut melt flat cab 2 14 26
Radio Dub|01 34 38 39 00 50 30 04 30 65 17 03 dub still flat echo 3 0 17
Silt|23 57 54 10 00 43 27 00 13 45 16 02 rub tide soft tape 6 0 27
Obsidian|98 62 20 61 50 46 38 09 45 64 37 54 sub shard soft cab 1 17 28
Petal Growl|53 39 29 38 25 50 31 14 61 81 26 19 slide sigh growl wide 5 12 29
Ion Rubber|16 01 19 85 87 50 44 21 56 72 18 24 bite flip flat box 0 4 21
Ash Engine|70 96 64 80 00 55 35 04 31 79 38 60 wire down shut dry 8 8 32
Bassoon 9|24 57 21 34 100 50 43 17 59 46 17 07 reed breathe quiver stage 4 11 20
VHS Floor|33 99 27 11 00 59 30 05 23 52 24 02 sub dusk pan tape 1 13 22
[Pads]
Ivory Rain|09 31 42 15 75 52 47 06 25 48 05 02 silk melt haze cloud 1 0 20
Slow Cinema|59 70 54 09 50 61 33 04 33 69 08 02 air breathe drift wide 2 0 23
Aural Bloom|26 85 17 29 75 51 29 38 63 62 12 05 choir vow haze hall 4 0 33
Mint Horizon|40 12 47 03 00 44 43 10 27 47 13 08 bow tide soft vapor 1 0 26
Velour Sea|96 27 39 16 50 43 30 12 49 52 11 01 silk dusk pan dark 3 0 23
Petri Stars|01 39 20 55 87 49 48 34 47 52 09 09 halo sigh walk spire 3 0 32
Kelp Forest|34 66 29 37 25 50 32 15 59 66 14 11 fog tide drift dark 9 0 30
Long Aurora|75 04 23 26 75 53 39 21 31 53 12 13 air melt haze vapor 1 0 29
Glass Atlas|00 01 24 69 100 52 55 05 17 42 06 01 halo down soft hall 0 0 20
Flux Choir|64 98 37 29 50 49 28 47 75 63 16 13 choir vow walk cloud 6 0 30
Violet Gate|98 79 36 10 75 46 39 08 47 54 08 02 bow pulse shut wide 0 0 23
Low Winter|16 50 49 38 00 52 31 05 36 38 17 18 fog dusk haze stage 5 0 32
Soft Alloy|44 16 23 76 75 51 42 24 52 41 09 24 silk shift pan spire 1 0 33
[Keys]
Paper Felt|24 07 32 17 75 51 39 06 28 79 13 03 felt glass flat stage 7 0 18
Blue Dyno|05 14 26 66 100 50 47 04 20 71 09 02 piano down soft wide 0 0 21
Brass Tines|19 68 21 53 75 50 46 13 36 64 17 08 tine glass quiver stage 2 0 24
Wide Wurli|35 00 27 34 75 50 43 08 37 58 23 13 piano flip soft tape 1 0 22
Lunar Organ|08 32 37 16 100 49 50 09 43 56 09 04 organ still quiver wide 0 0 21
Stone Chapel|36 56 25 12 75 54 47 23 40 51 12 01 organ brass soft hall 2 0 23
Toy Crystal|01 00 09 67 93 50 59 13 34 71 12 05 celesta glass flat spire 2 0 25
Mercury Key|28 43 32 54 50 57 52 31 69 62 15 15 tine shard soft tape 4 0 26
Bowed Air|36 87 20 19 50 49 41 26 46 75 13 02 reed sigh quiver cloud 5 0 27
Warm Ivory|11 03 29 44 50 50 41 07 19 47 17 02 felt melt soft cab 1 0 20
Pearl Case|00 00 00 00 50 50 62 07 29 62 12 02 glass g140,193,53,111 flat stage 0 0 17
Water Plate|00 00 00 00 50 50 53 26 40 63 19 03 glass p32,131,96,223 soft cloud 0 0 25
Arcade EP|81 22 32 23 75 54 42 17 57 79 15 14 piano spark pan wide 1 0 23
Cedar Grand|00 00 00 00 50 50 49 03 19 58 24 09 wood w11,183,79,52 flat cab 0 0 19
[Leads]
Rose Razor|68 83 35 23 50 58 52 04 33 66 18 24 saw brass bend wide 0 11 24
Cryo Fang|95 19 16 86 75 51 52 12 42 62 25 62 cut melt quiver cab 1 13 32
Rage Choir|66 98 48 47 00 53 45 17 58 68 31 37 saw vow walk stage 2 16 27
Flint Laser|19 02 29 92 100 50 55 13 51 73 21 36 acid down flat echo 0 6 30
Halo Saw|62 74 52 14 50 45 46 04 36 51 12 07 sing tide soft cloud 0 16 22
Glass Siren|11 54 18 57 75 52 49 30 49 64 12 16 flute sigh bend spire 2 18 27
Skinner|49 95 30 76 87 48 57 19 43 57 28 67 cut gnaw spin box 5 7 36
Foxglove|34 88 21 21 50 50 45 21 68 68 11 08 sing brass quiver tape 3 13 24
Bit Sickle|98 04 12 36 100 52 51 09 40 48 22 23 cut pulse shut cab 1 6 27
Overbite|72 33 31 79 25 50 43 14 61 71 35 48 saw shard growl wide 4 14 34
Quartz Wind|15 27 16 33 100 47 45 04 50 63 11 01 flute breathe bend hall 6 18 24
Magma Rail|66 62 38 36 50 65 39 03 34 72 28 14 saw shift flat tape 0 12 27
[Plucks]
Koto Dust|00 00 00 00 50 50 62 13 41 60 18 04 wood w168,228,124,128 flat stage 0 0 21
Dew Point|03 08 24 61 75 51 57 06 33 77 06 01 drop glass flat spire 1 0 23
Porch Harp|22 43 31 13 75 50 49 01 19 85 11 01 pluck down soft hall 6 0 19
Amber Drop|35 67 18 32 50 54 33 16 71 89 17 15 pluck flip flat echo 2 0 22
Tinsel|00 00 00 00 50 50 70 23 26 48 14 02 glass g230,245,154,232 flat vapor 0 0 24
Pin Stripe|98 36 26 14 100 50 51 07 52 88 11 00 pin spark flat box 4 0 20
Nylon VI|00 00 00 00 50 50 43 06 34 74 20 05 glass w24,92,69,19 flat wide 0 0 20
Stairwell|37 82 31 43 62 49 45 33 56 62 15 17 drop shard walk dark 5 0 29
Rain Dial|02 21 26 88 100 51 57 21 41 71 08 14 pluck down quiver tape 1 0 28
Clav Root|74 95 44 44 00 50 44 11 47 84 24 27 drop brass flat cab 3 0 25
Mica|00 00 00 00 50 50 62 33 43 50 24 08 wood p198,201,164,94 flat hall 0 0 23
[Textures]
Cicada Line|89 31 26 71 91 61 43 51 72 45 19 37 bloom shift spin stage 14 0 38
Distant FM|09 27 30 67 37 52 49 29 54 48 11 13 fog dusk drift dark 3 0 33
Salt Bloom|51 75 22 51 56 43 36 42 77 60 11 22 swell sigh walk spire 18 0 41
Hollow Wire|00 00 00 00 50 50 54 28 55 57 21 16 glass p233,240,6,242 flat vapor 0 0 32
Iris Scanner|15 97 59 88 75 50 31 45 84 85 19 43 choir vow warp echo 8 0 39
Radio Fog|33 56 21 32 00 37 32 43 53 71 17 09 air breathe haze tape 35 0 35
Ash Sonata|02 11 37 77 100 58 49 12 26 58 10 16 bell tide drift cloud 2 0 24
Soft Static|69 04 19 34 50 58 54 65 38 71 12 07 bloom melt shut vapor 43 0 41
[FX]
Fold Alarm|91 24 30 79 88 59 46 19 56 67 26 68 cut gnaw warp echo 13 21 42
Phase Jelly|11 44 49 43 21 37 33 38 77 89 17 21 rub shift bend dark 3 36 39
Glass Storm|04 98 12 91 96 55 60 61 49 64 13 42 fall shard spin spire 32 0 43
Beam Rise|10 62 22 21 67 60 22 08 68 85 16 14 swell rise walk hall 12 17 37
Antenna|36 78 34 88 74 42 43 44 69 73 17 38 reed pulse shut tape 8 0 39
Metal Comet|71 07 37 94 25 51 60 14 47 42 29 58 fall down warp wide 9 25 42
Escape Pod|04 22 22 49 100 52 29 23 82 85 19 31 bloom sigh spin vapor 6 24 40
"""
names=old.copy()
data=[]
desc=['Original']*18
for row in rows.strip().splitlines():
 if row.startswith('['):cat=groups.index(row[1:-1]);continue
 name,params=row.split('|');p=params.split();assert len(p)==19,row
 w,b,blend,fm,ratio,detune,cut,mode,res,env,drive,fold=map(int,p[:12])
 a,mv,l,r=p[12:16];noise,glide,mut=map(int,p[16:]);mood=lfo[l];space=room[r]
 # Timbre-linked macros. Lower bass widens less, velocity opens the spectrum on keys and plucks.
 bias=[18,7,11,15,9,13,20][cat]
 g=[w,b,blend,fm,ratio,detune,noise,64 if cat<5 else 92,cut,mode,res,env,drive,fold,bias]+amp[a]+mood[:5]+space[:8]+[50]+mood[5:]+[84 if cat in [2,4] else 68,48 if fm<70 else 63,78 if cat>=5 else 31,68 if cat!=0 else 58,79 if cat in [2,4] else 62,space[-2],50,[62,50,52,46,49,51,48][cat],[55,58,63,58,64,60,56][cat]]
 if mv in moves:v=moves[mv]+[int(l in ('shut','spin')),0,0,0,0]
 else:
  t,hit,damp,colour=map(int,mv[1:].split(','))
  v=[0,0,t]+[0]*9+[' gwp'.index(mv[0]),hit,damp,colour]
 assert len(g)==48 and len(v)==16 and max(g)<=100 and min(g)>=0 and 0<=min(v)<=max(v)<=255
 names.append(name);cats.append(cat);desc.append(' / '.join([a,mv,l,r]))
 data.append(g+v+[mut,glide,space[-1]])
assert len(set(names))==100 and len(set(map(tuple,data)))==82
assert [cats.count(i) for i in range(7)]==[18,18,16,18,12,10,8]
def nums(x):return ','.join(map(str,x))
(m/'atlas.h').write_text('// SPDX-License-Identifier: GPL-3.0-only\n// Generated by catalogue.py. Values 0..47 normalized from hundredths.\nstatic const uint8_t atlas[82][67]={\n'+''.join(' /* F%02d %s */ {%s},\n'%(i+19,names[i+18],nums(d)) for i,d in enumerate(data))+'};\n')
(m/'names.h').write_text('// SPDX-License-Identifier: GPL-3.0-only\nstatic const char names[100][14]={\n'+''.join(' "'+x+'",\n' for x in names)+'};\n')
order=[i for j in range(7) for i in range(100) if cats[i]==j]
(m/'sections.h').write_text('// SPDX-License-Identifier: GPL-3.0-only\n#pragma once\nstatic const uint8_t sections[100]={'+nums(cats)+'};\nstatic const uint8_t by_group[100]={'+nums(order)+'};\nstatic const uint8_t offsets13[8]={0,18,36,52,70,82,92,100};\n')
with open('Atlas.csv','w') as f:
 c=csv.writer(f);c.writerow(['ID','Section','Sound','Contour / movement / modulation / space'])
 for i,x in enumerate(names):c.writerow(['F%02d'%(i+1),groups[cats[i]],x,desc[i]])
print(len(names),Counter(groups[i] for i in cats))
