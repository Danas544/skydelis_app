# Skydelis

Savo vaizdas „Volvo Sensus“ prietaisų skydelio (12,3 colio) viduryje, kol automobilis stovi. Keturi vaizdai: laikrodis, sąnaudos, kuras, priežiūra, ir penki peizažai.

![Visi vaizdai ir peizažai](dizainai.png)

Nuotrauka iš kompiuterio, skaičiai bandomieji.

- Vaizdas rodomas **tik stovint**. Pradėjus važiuoti, grįžta automobilio žemėlapis. Jei automobilis nepraneša, ar jis stovi, programa nieko nerodo.
- Kaina ir kryptis imamos iš [Kuras LT](https://github.com/Danas544/kuras_app), tepalai, apžiūra, draudimas ir tikros sąnaudos – iš [Knygelės](https://github.com/Danas544/knygele_app). Be jų tos vietos tuščios.
- Greičio, galios ir įspėjimų programa neliečia, „Volvo“ failų nekeičia, pati nepasileidžia, interneto nenaudoja.
- Skydelyje turi būti įjungtas žemėlapio vaizdas. Kartu su Android Auto+ žemėlapiu neveikia, nes vieta ta pati.

**Automobilyje dar nebandyta.** Bandyta kompiuteryje ir ARM emuliatoriuje. Tai neoficiali programa, su „Volvo“ nesusijusi, naudoji savo rizika.

## Įdiegimas

Skirta IHU 3.0, 3.1 ir 3.2 su 12,3 colio prietaisų skydeliu (su 3.0 ir 3.1 automobilyje dar nebandyta), diegiama per [Homebrew](https://github.com/aaayd/SPAppstore): **Repositories → Add repository**, įrašyk `Danas544/volvo-apps`, sąraše pasirink **Skydelis**.

## Kodas

Viskas aplanke [`programa/`](programa), ten ir [aprašymas](programa/README.md). Surinkti reikia [OpenIHU](https://github.com/x119/OpenIHU) SDK aplanke `../dependencies/OpenIHU` ir Python aplinkos `../kuras_app/.venv`.

## Licencija

GPL-3.0 ([LICENSE](programa/LICENSE)). Sudaryta iš OpenIHU pavyzdžio `dim-custom-image` (MIT, skydelio dalis – GPL-3.0 iš [Android Auto+](https://github.com/aaayd/SensusAndroidAutoPlus)), automobilio duomenų skaitymas pagal [dim-link-app](https://github.com/RoopeKuisma/dim-link-app) (GPL-3.0), šriftas Roboto Flex (SIL OFL 1.1).
