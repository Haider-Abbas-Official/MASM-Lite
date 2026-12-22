from PIL import Image,ImageDraw
im=Image.new("RGBA",(256,256))
d=ImageDraw.Draw(im)
d.rounded_rectangle((4,4,252,252),57,fill='#131e30',outline='#5ce4c0',width=9)
d.line([(56,75),(109,126),(56,177)],fill='#5ce4c0',width=23,joint='curve')
d.rounded_rectangle((125,162,202,184),7,fill='#c59dff')
im.save('app.ico',sizes=[(n,n) for n in [16,24,32,48,64,128,256]])
