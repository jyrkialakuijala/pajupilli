"""Scorings of Bach's cantatas and Vivaldi's concertos from Wikipedia's lists -> scorings.json rows: {src, id, key, genre, parts:{instrument:count}}"""
import re, json, html, sys
from collections import Counter
rows=[]
flat=lambda s: re.sub(r'\{\{\s*(?:music\|)?\s*flat\s*\}\}','b',re.sub(r'\{\{\s*(?:music\|)?\s*sharp\s*\}\}','#',s))
strip=lambda s: re.sub(r'\s+',' ',html.unescape(re.sub(r'<[^>]*>','',re.sub(r"'{2,}",'',re.sub(r'\{\{[^{}]*\}\}','',re.sub(r'\[\[(?:[^\]|]*\|)?([^\]]*)\]\]',r'\1',s)))))).strip()
CODE={'Tr':'trumpet','Tt':'slide trumpet','Cl':'trumpet','Tb':'trombone','Co':'horn','Cc':'horn','Ct':'slide horn','Li':'horn','Cn':'cornett','Ti':'timpani','Fl':'recorder','Fp':'recorder','Ft':'traverso','Ob':'oboe','Oa':"oboe d'amore",'Ot':'taille','Oc':'oboe da caccia','Fg':'bassoon','Vl':'violin','Vs':'solo violin','Va':'viola','Vc':'solo cello','Vp':'violoncello piccolo','Vm':"viola d'amore",'Vg':'viola da gamba','Vt':'viola','Vn':'violone','Org':'obbligato organ','Cemb':'obbligato harpsichord','Lt':'lute'}
t=open('cantatas.txt').read(); t=t[t.find('! rowspan="2" |BWV'):]; left=Counter(); skip=0
for r in re.split(r'\n\|-',t):
    r=re.sub(r'\n\|(?!\|)','||',r)
    colour=re.match(r'[^\n|]*background: ?(#\w+)',r)
    r=flat(r)
    c=[re.sub(r'^\s*(?:style|align|data|scope)[^|]*\|','',x) for x in r.split('||')]
    c=[x for x in c]
    if len(c)<13: continue
    if c[0].strip()=='' : c=c[1:]
    num=strip(c[0]).strip('| ')
    m=re.search(r'\d+\w?',num)
    if not m: continue
    if colour and colour.group(1).upper() in('#D8D8D8','#F5F6CE'): skip+=1; continue
    ins=' '.join(strip(x) for x in c[7:11]); key=next((strip(x).strip('| ') for x in c[11:15] if re.search('major|minor',x)),'')
    parts=Counter()
    for k,a in re.findall(r'(\d*)\s*([A-Z][a-z]+)',ins):
        if a in('Bc',):parts['continuo']+=1;continue
        if a in CODE: parts[CODE[a]]+=int(k or 1)
        else:left[a]+=1
    if sum(parts.values())<2: skip+=1; continue
    rows.append(dict(src='Bach cantata',id='BWV '+m.group(0),year=strip(c[3]),key=key,parts=dict(parts),genre='secular' if colour and colour.group(1).upper()=='#E0ECF8' else 'sacred'))
print(len(rows),'cantatas, skipped',skip,'unread',left)
t=open('vivaldi.txt').read(); t=t[t.find('===Concertos, sinfonias'):t.find('===Operas===')]; n=len(rows); fail=Counter()
for r in re.split(r'\n\|-',t):
    r=flat(r)
    c=[re.sub(r'^\s*(?:style|align)[^|]*\|','',x) for x in re.sub(r'\n\|(?!\|)','||',r).split('||')]; c=c[1:] if c and not c[0].strip() else c
    if len(c)<4: continue
    g,sc,key,rv=[strip(x).strip('| ') for x in c[:4]]
    rows.append(dict(src='Vivaldi',id='RV '+rv,genre=g,key=key,text=sc,parts={}))
print(len(rows)-n,'vivaldi'); print(Counter(r['genre'] for r in rows[n:])); print(Counter(r['text'] for r in rows[n:]).most_common(90))
json.dump(rows,open('scorings_raw.json','w'),indent=0)
for r in rows[:4]+rows[60:63]:print(r)
