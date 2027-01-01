"""Enchaine, sur le PC de Fx : attendre la fin des mesures, resumer par style, puis chercher un kick par style. A lancer dans le dossier de travail."""
import subprocess, sys, time
import psutil

PY = [sys.executable, "-X", "utf8", "-u"]
while any("mesurer_morceaux.py" in " ".join(p.info["cmdline"] or []) for p in psutil.process_iter(["cmdline"])):
    time.sleep(30)
for c in (["mesurer_espace.py", "sons/_pistes200", "sons/_top200", "espace.json"], ["lire_mesures.py", "tout_rb.json", "sons/_top200", "styles_tout.json", "resume.json"],
          ["comparer.py", "medianes", "resume.json", "espace.json", "medianes.json"],
          ["kicks_par_style.py", "sons/_pistes200", "sons/_top200", "styles_tout.json", "sons/_kicks200", "Humus_tailler_kick.exe", "14", "kicks_styles.json",
           "Full-on,Psytrance:court", "Psy groovy,Psy progressive:court", "Forest:court", "Dark psy:court", "Hitech:court", "Chillgressive,Psychill:court", "Goa:court",
           "Techno,Hard techno:long", "House,Disco,Deep house:court"]):
    print(time.strftime("%H:%M"), c[0], flush=True)
    subprocess.run(PY + c)
print(time.strftime("%H:%M"), "fini", flush=True)
