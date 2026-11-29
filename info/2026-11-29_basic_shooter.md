# VGL BASIC: einfacher Side-Scroller-Shooter

Dieses Beispiel kann im Wemos-Webinterface in einen Slot kopiert und
gespeichert werden. Auf dem GL6000SL mit `CLOAD 0` (bzw. der gewaehlten
Slotnummer) laden und mit `RUN` starten.

Steuerung: WASD bewegt den Spieler, Enter schiesst. Es gibt ein Projektil
und drei Gegner, die dasselbe Sprite verwenden. Beim Treffer wird der Gegner
spaeter erneut eingeblendet. Beruehrt ein Gegner den Spieler, endet das Spiel
mit der Trefferzahl. Die Kollision verwendet die 8x8-Spriteflaeche.

**Noch nicht auf echter Hardware getestet:** Die Geschwindigkeit und
Tastenerkennung sowie die Wemos-Uebertragung muessen am Geraet geprueft werden.

```basic
10 CLS
20 DEFSP 0,0,10
30 DEFSP 0,1,18
40 DEFSP 0,2,FC
50 DEFSP 0,3,FF
60 DEFSP 0,4,FF
70 DEFSP 0,5,FC
80 DEFSP 0,6,18
90 DEFSP 0,7,10
100 DEFSP 1,0,18
110 DEFSP 1,1,3C
120 DEFSP 1,2,7E
130 DEFSP 1,3,DB
140 DEFSP 1,4,FF
150 DEFSP 1,5,24
160 DEFSP 1,6,5A
170 DEFSP 1,7,A5
180 X=20
190 Y=40
200 A=220
210 B=250
220 C=235
230 S=0
240 T=0
250 DRASP 0,X,Y
260 K=KEY()
270 IF K=119 THEN Y=Y-1
280 IF K=115 THEN Y=Y+1
290 IF K=97 THEN X=X-1
300 IF K=100 THEN X=X+1
310 IF X<0 THEN X=0
320 IF X>200 THEN X=200
330 IF Y<0 THEN Y=0
340 IF Y>92 THEN Y=92
350 MOVSP 0,X,Y
360 IF T=1 THEN PLOT U,V,0
370 IF K=10 THEN GOSUB 700
380 IF T=1 THEN U=U+4
390 IF U>239 THEN T=0
400 G=A
410 H=16
420 GOSUB 1000
430 A=G
440 G=B
450 H=44
460 GOSUB 1000
470 B=G
480 G=C
490 H=72
500 GOSUB 1000
510 C=G
520 IF T=1 THEN PLOT U,V
530 PAUSE 5
540 GOTO 260
700 IF T=1 THEN 760
710 U=X+8
720 V=Y+3
730 T=1
760 RETURN
1000 DRASP 1,G,H,0
1010 G=G-2
1020 IF G<-7 THEN G=250
1030 IF ABS(X-G)<8 THEN 1200
1050 IF T=0 THEN 1140
1060 IF U<G THEN 1140
1070 IF U>G+7 THEN 1140
1080 IF V<H THEN 1140
1090 IF V>H+7 THEN 1140
1110 T=0
1120 S=S+1
1130 G=250
1140 DRASP 1,G,H
1150 RETURN
1200 IF ABS(Y-H)<8 THEN 1500
1210 GOTO 1050
1500 CLS
1510 PRINT "GAME OVER"
1520 PRINT "TREFFER:"
1530 PRINT S
1540 END
```
