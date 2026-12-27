# Draw the same waveform glyph as the Android vector drawable in ICNS sizes.
from PIL import Image, ImageDraw
from pathlib import Path
im=Image.new("RGBA",(2048,2048))
d=ImageDraw.Draw(im)
d.rounded_rectangle((196,196,1851,1851),radius=370,fill="#10384a")
pts=[(16,50),(25,50),(33,28),(43,70),(54,18),(64,59),(71,42),(80,42)]
pts=[(196+round(x*17.25),196+round(y*17.25)) for x,y in pts]
d.line(pts,fill="#69e2c4",width=104,joint='curve')
for x,y in pts:d.ellipse((x-52,y-52,x+52,y+52),fill="#69e2c4")
im.resize((1024,1024),Image.Resampling.LANCZOS).save(Path(__file__).with_name("SweepLab.icns"))
