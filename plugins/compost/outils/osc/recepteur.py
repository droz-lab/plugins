#!/usr/bin/env python3
"""Recepteur OSC de test pour Compost (etape BG). Sans dependance : Python 3 seul.

Usage : python3 recepteur.py [port]      (9000 par defaut, ecoute sur toutes les interfaces)
Dans Compost : Preferences > OSC (VJ, lumiere) = Allume, adresse 127.0.0.1:9000, puis Essai ou lecture.
Chaque message recu s'affiche sur une ligne : adresse, puis ses arguments.
"""
import socket
import struct
import sys


def chaine(d, i):
    fin = d.index(b"\0", i)
    s = d[i:fin].decode("utf-8", "replace")
    return s, (fin + 4) & ~3


def lire(d):
    adresse, i = chaine(d, 0)
    types, i = chaine(d, i)
    args = []
    for t in types[1:]:
        if t == "i":
            args.append(struct.unpack(">i", d[i:i + 4])[0]); i += 4
        elif t == "f":
            args.append(round(struct.unpack(">f", d[i:i + 4])[0], 3)); i += 4
        elif t == "s":
            s, i = chaine(d, i); args.append(s)
    return adresse, args


def main():
    port = int(sys.argv[1]) if len(sys.argv) > 1 else 9000
    prise = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    prise.bind(("0.0.0.0", port))
    print(f"Ecoute OSC sur le port {port} (Ctrl+C pour finir)")
    while True:
        d, _ = prise.recvfrom(2048)
        try:
            adresse, args = lire(d)
            print(adresse, *args)
        except (ValueError, struct.error):
            print("paquet illisible", d[:32])


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        pass
