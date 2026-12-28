#!/usr/bin/env python3
"""Lets menus use Wood Loader. Put this file in the root of the memory card and start it: it changes all menus which it finds there.
Or: use_woodloader.py memory_card_or_menu [more]    -r in front: back to Pico Loader

The menus look for /_pico/picoLoader7.bin and picoLoader9.bin. The names of our files have the same length, only they are changed."""
import os,sys
TWILIGHT='_nds/TWiLightMenu/'
MENUS={'Pico Launcher':['LAUNCHER.nds','_picoboot.nds'],'AKMenu-Next':['boot.nds','_nds/akmenunext/launcher.nds'],
       'TWiLight Menu++':[TWILIGHT+n+'.srldr' for n in ('main','mainmenu','dsimenu','r4menu','akmenu')]}

def change(path,back):
    """returns text for the user, or None if it is not a menu with Pico Loader"""
    d=open(path,'rb').read()
    old,new=[b'/_pico/picoLoader%c.bin\0',b'/__rpg/woodloader%c.bin\0'][::-1 if back else 1]
    if any(d.count(old%n)!=1 for n in b'79'):
        return 'is changed already' if all(d.count(new%n)==1 for n in b'79') else None
    for n in b'79': d=d.replace(old%n,new%n)
    with open(path+'.new','wb') as f: f.write(d)
    os.replace(path+'.new',path) # the old file stays whole if the card is full
    return 'changed back' if back else 'changed'

def main(args):
    back=args[:1]==['-r'];found=bad=0
    for a in args[back:] or [os.path.dirname(os.path.abspath(__file__))]:
        if not os.path.isdir(a):
            text=change(a,back) if os.path.isfile(a) else None
            print('%s: %s'%(a,text or 'not a menu which can use Wood Loader'));found+=bool(text);bad|=not text
            continue
        for menu,files in MENUS.items():
            for name in files:
                path=os.path.join(a,*name.split('/'))
                text=change(path,back) if os.path.isfile(path) else None
                if text: print('%s, %s: %s'%(menu,name,text));found+=1
    if not found: print('No menu found. It has to be on the memory card already, and this file next to it.\n\n'+__doc__)
    return bad or not found

if __name__=='__main__':
    result=main(sys.argv[1:])
    if len(sys.argv)<2 and sys.stdin and sys.stdin.isatty(): input('\nPress Enter')
    sys.exit(int(result))
