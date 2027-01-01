# Skydelis

Savo vaizdas Volvo Sensus prietaisų skydelio (DIM, 12,3 colio) viduryje, kol automobilis stovi. Keturi vaizdai ir penki peizažai.

- **Laikrodis**: laikas, saulės eiga tarp saulėtekio ir saulėlydžio (Lietuvos vidurys), likusi rida, km iki tepalų.
- **Sąnaudos**: automobilio vidurkis ir tikros sąnaudos nuo bako iki bako iš „Knygelės“.
- **Kuras**: pigiausia degalinė iš „Kuras LT“, jos kryptis pagal šiaurę ir atstumas nuo tos vietos, kur kaina gauta.
- **Priežiūra**: tepalai, techninė apžiūra ir draudimas iš „Knygelės“.

## Kaip veikia
- `src/display.c` (GPL-3.0, iš OpenIHU pavyzdžio `dim-custom-image`, kilęs iš Android Auto+) laikinai nukreipia žemėlapio sluoksnį į mūsų atmintį ir grąžina atgal. Failų Volvo sistemoje programa nekeičia.
- `src/show.c`: viena gija skaito failus ir piešia, kita tik rodo ir grąžina automobilio žemėlapį. Ar automobilis stovi, sprendžiama iš dviejų dalykų: ekrano ribojimo važiuojant ir greičio (nuo 3 km/h). Be jų nerodoma nieko.
- Automobilio vaizdas grąžinamas pradėjus važiuoti, palietus dar kartą, uždarius programą ir jai sugedus. Jei grąžinti nespėta, tai padaroma kitą kartą ją atidarius.
- `src/facts.c` tik skaito: laiką, automobilio ridą ir vidurkį, `share.json` iš „Kuras LT“ (0xC7) ir „Knygelės“ (0xC8).
- `src/draw.c` piešia tą patį vaizdą automobilyje ir kompiuteryje. Peizažus piešia `tools/make-scenes.py`, raides – `tools/make-glyphs.py`.

## Ribos
- Skydelyje turi būti įjungtas žemėlapio vaizdas. Kartu su Android Auto+ žemėlapiu neveikia: vieta ta pati.
- Nebandyta automobilyje. Likusios ridos vieta duomenyse paimta iš projekto dim-link-app, ją reikia patikrinti tikrame automobilyje.

## Komandos
Reikia `ziglang`, `unicorn`, `PySide6-Essentials` (yra `kuras_app/.venv`), o piešimo įrankiams – `numpy` ir `pillow`.

    python build.py package          programa automobiliui, build/pkg
    python tests/emulate.py          visi atvejai IHU 3.0 ir 3.2 procesoriaus emuliatoriuje
    python tests/screen.py           pasirinkimo ekranas
    python tools/preview.py          langas kompiuteryje

Licencija: GPL-3.0 (`LICENSE`), nes `src/display.c` ir greičio skaitymas kilę iš GPL projektų. Iš OpenIHU pavyzdžio paimtos dalys – MIT (`licenses/`), šriftas Roboto Flex – SIL OFL 1.1.
