import os,subprocess,sys
H=sys.argv[1]
W,Hh=1500,820
o=[]
def box(x,y,w,h,t,fill="#eef2f7",stroke="#334155",bold=False,size=19,dash=False):
    o.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="8" fill="{fill}" stroke="{stroke}" stroke-width="2"{" stroke-dasharray=\"8 6\"" if dash else ""}/>')
    ls=t.split("|"); y0=y+h/2-(len(ls)-1)*size*0.62
    for i,l in enumerate(ls):
        o.append(f'<text x="{x+w/2}" y="{y0+i*size*1.25+size*0.35}" font-size="{size if i==0 else size-3}" text-anchor="middle" font-weight="{"700" if (i==0 and bold) else "400"}" fill="#0f172a">{l}</text>')
def arr(x1,y1,x2,y2,t="",both=False,dy=-8,dx=0):
    o.append(f'<line x1="{x1}" y1="{y1}" x2="{x2}" y2="{y2}" stroke="#334155" stroke-width="2.5" marker-end="url(#a)"{" marker-start=\"url(#b)\"" if both else ""}/>')
    if t: o.append(f'<text x="{(x1+x2)/2+dx}" y="{(y1+y2)/2+dy}" font-size="16" text-anchor="middle" fill="#1e3a8a">{t}</text>')
o.append('<defs><marker id="a" markerWidth="10" markerHeight="10" refX="9" refY="5" orient="auto"><path d="M0,0 L10,5 L0,10 z" fill="#334155"/></marker><marker id="b" markerWidth="10" markerHeight="10" refX="1" refY="5" orient="auto"><path d="M10,0 L0,5 L10,10 z" fill="#334155"/></marker></defs>')
# placa
W,Hh=1500,880
o.append('<rect x="250" y="20" width="930" height="600" rx="14" fill="none" stroke="#64748b" stroke-width="2" stroke-dasharray="10 6"/>')
o.append('<text x="270" y="50" font-size="18" fill="#475569" font-weight="700">TCU (placa de produção), lado GLV</text>')
box(20,95,190,110,"Bateria 12 V|baixa tensão (GLV)",fill="#fef3c7",bold=True)
box(280,80,230,140,"Alimentação|F1, D4, D1 (proteção)|TSR 1-2450SM: 5 V|AP2112K: 3,3 V",fill="#fef9c3",bold=True,size=18)
arr(210,150,280,150)
box(600,70,240,450,"STM32G431KB|Cortex-M4|16 MHz (cristal)|FDCAN1|SPI1, SPI3|USART1, USART2|SWD",fill="#dbeafe",bold=True,size=21)
arr(510,150,600,150,"3,3 V",dy=-10)
rows=[(75,"microSD|FAT32, CSV","SPI1",True),(165,"IMU LSM6DSV16X","SPI3",True),(345,"Serial de|depuração (J3)","USART2",False),(435,"LED de estado","GPIO",False)]
for y,tx,lb,bo in rows:
    box(930,y,220,72,tx,bold=True,size=18); arr(840,y+36,930,y+36,lb,both=bo,dy=-10)
box(1240,240,240,90,"GPS NEO-M8N|módulo externo",fill="#e0f2fe",bold=True)
arr(840,285,1240,285,"USART1 + PPS (cabo J1, 100 Ω)",both=True,dy=-10)
box(280,420,230,80,"ST-Link (J2)|gravar e depurar (SWD)",bold=True,size=18)
arr(510,460,600,460,"SWD",both=True,dy=-10)
box(600,545,240,62,"ISO1050 + UCC12051|CAN isolado",fill="#dcfce7",bold=True,size=18)
arr(720,520,720,545)
o.append('<line x1="200" y1="650" x2="1300" y2="650" stroke="#dc2626" stroke-width="3" stroke-dasharray="14 8"/>')
o.append('<text x="1310" y="656" font-size="17" fill="#dc2626" font-weight="700">barreira de isolação</text>')
o.append('<text x="210" y="680" font-size="16" fill="#dc2626">abaixo: referenciado ao B− do pack (alta tensão)</text>')
arr(720,607,720,750,"CANH/CANL, 500 kbit/s",dx=105,dy=30)
o.append('<line x1="240" y1="760" x2="1260" y2="760" stroke="#0f172a" stroke-width="5"/>')
o.append('<text x="245" y="750" font-size="16" fill="#0f172a">120 Ω</text><text x="1205" y="750" font-size="16" fill="#0f172a">120 Ω</text>')
for x,tx in ((300,"Inversor Sevcon Gen4|CANopen, nó 1"),(620,"BMS EMUS G1|IDs de 29 bits"),(940,"Painel Waveshare 7\"|ESP32-S3 (só escuta)")):
    o.append(f'<line x1="{x+120}" y1="760" x2="{x+120}" y2="780" stroke="#0f172a" stroke-width="3"/>')
    box(x,780,240,80,tx,fill="#fee2e2",bold=True)
svg=f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {W} {Hh}" font-family="Segoe UI, Arial, sans-serif"><rect width="100%" height="100%" fill="white"/>'+"".join(o)+'</svg>'
open(os.path.join(H,"diagrama.html"),"w",encoding="utf-8").write(f'<meta charset="utf-8"><style>body{{margin:0}}svg{{display:block;width:{W}px;height:{Hh}px}}</style>'+svg)
edge=next(p for p in (r'C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe', r'C:\Program Files\Microsoft\Edge\Application\msedge.exe') if os.path.exists(p))
r=subprocess.run([edge,'--headless=new','--disable-gpu','--user-data-dir='+os.path.join(H,'edge'),'--hide-scrollbars','--force-device-scale-factor=2',f'--window-size={W},{Hh}','--screenshot='+os.path.join(H,'fig_diagrama.png'),'file:///'+os.path.join(H,'diagrama.html').replace('\\','/')],timeout=90,capture_output=True)
print(r.returncode, os.path.getsize(os.path.join(H,'fig_diagrama.png')))